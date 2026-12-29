#include "rf_tracker.h"
#include "ble_usb_bridge.h"
#include "board_pins.h"
#include "esp_wifi.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <stdio.h>

static const char* TAG = "rf_tracker";

#define TRK_IDLE            0xFF
#define REPORT_INTERVAL_MS  300
#define STA_TABLE_SIZE      32
#define NO_SIGNAL_RSSI      (-128)
#define FIND_REFRESH_MS     3000

static rf_tracker_update_cb_t s_update_cb = NULL;
static rf_tracker_found_cb_t  s_found_cb  = NULL;
static rf_tracker_line_cb_t   s_line_cb   = NULL;

static volatile uint8_t  s_mode = TRK_IDLE;
static volatile bool     s_coord_pause = false;
static volatile bool     s_promisc_on = false;
static volatile bool     s_ble_on = false;

/* Target */
static volatile uint8_t  s_tgt_kind = TRACK_KIND_WIFI_AP;
static volatile uint8_t  s_tgt_chan = 1;
static uint8_t           s_tgt_mac[6] = {0};

/* Locate accumulators (written from promiscuous/BLE callbacks) */
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static volatile int32_t  s_sum_rssi = 0;
static volatile int32_t  s_cnt = 0;
static volatile int8_t   s_peak = NO_SIGNAL_RSSI;
static volatile int64_t  s_last_seen_us = 0;

/* Station discovery table */
typedef struct {
    uint8_t mac[6];
    uint8_t bssid[6];
    int8_t  rssi;
    uint8_t chan;
    bool    used;
    bool    dirty;
    int64_t last_emit_us;
} sta_entry_t;
static sta_entry_t s_sta[STA_TABLE_SIZE];

/* Channel activity counters, indexed 1..14 */
static volatile uint32_t s_chan_pkts[15];

static inline bool mac_eq(const uint8_t* a, const uint8_t* b) {
    return memcmp(a, b, 6) == 0;
}
static inline bool mac_is_group(const uint8_t* a) { return (a[0] & 0x01) != 0; }

static void reset_locate(void) {
    portENTER_CRITICAL(&s_mux);
    s_sum_rssi = 0;
    s_cnt = 0;
    s_peak = NO_SIGNAL_RSSI;
    s_last_seen_us = 0;
    portEXIT_CRITICAL(&s_mux);
}

static void note_locate_rssi(int8_t rssi) {
    portENTER_CRITICAL_ISR(&s_mux);
    s_sum_rssi += rssi;
    s_cnt++;
    if (rssi > s_peak) s_peak = rssi;
    s_last_seen_us = esp_timer_get_time();
    portEXIT_CRITICAL_ISR(&s_mux);
}

/* ---- Promiscuous passive sniffer (receive-only) ---- */

static void promisc_rx(void* buf, wifi_promiscuous_pkt_type_t type) {
    if (s_coord_pause) return;
    const wifi_promiscuous_pkt_t* p = (const wifi_promiscuous_pkt_t*)buf;
    int8_t rssi = p->rx_ctrl.rssi;
    uint8_t ch = p->rx_ctrl.channel;
    if (ch >= 1 && ch <= 14) s_chan_pkts[ch]++;

    if (type != WIFI_PKT_MGMT && type != WIFI_PKT_DATA) return;
    if (p->rx_ctrl.sig_len < 24) return;
    const uint8_t* h = p->payload;
    const uint8_t* addr1 = h + 4;   /* RA / dest */
    const uint8_t* addr2 = h + 10;  /* TA / transmitter */
    const uint8_t* addr3 = h + 16;  /* BSSID (usual) */

    uint8_t mode = s_mode;
    if (mode == TRACK_MODE_LOCATE) {
        bool hit = false;
        if (s_tgt_kind == TRACK_KIND_WIFI_AP) {
            hit = mac_eq(addr3, s_tgt_mac) || mac_eq(addr2, s_tgt_mac);
        } else if (s_tgt_kind == TRACK_KIND_WIFI_STA) {
            hit = mac_eq(addr2, s_tgt_mac) || mac_eq(addr1, s_tgt_mac);
        }
        if (hit) note_locate_rssi(rssi);
    } else if (mode == TRACK_MODE_FIND_STA) {
        /* A station is a transmitter that is not the BSSID and not a group addr. */
        if (mac_is_group(addr2) || mac_eq(addr2, addr3)) return;
        /* If a target AP is set, only collect its clients. */
        if (s_tgt_kind == TRACK_KIND_WIFI_AP) {
            bool zero = true;
            for (int i = 0; i < 6; i++) if (s_tgt_mac[i]) { zero = false; break; }
            if (!zero && !mac_eq(addr3, s_tgt_mac)) return;
        }
        portENTER_CRITICAL_ISR(&s_mux);
        int free_slot = -1, found = -1;
        for (int i = 0; i < STA_TABLE_SIZE; i++) {
            if (!s_sta[i].used) { if (free_slot < 0) free_slot = i; continue; }
            if (mac_eq(s_sta[i].mac, addr2)) { found = i; break; }
        }
        int slot = (found >= 0) ? found : free_slot;
        if (slot >= 0) {
            sta_entry_t* e = &s_sta[slot];
            if (found < 0) {
                memcpy(e->mac, addr2, 6);
                e->used = true;
                e->last_emit_us = 0;
            }
            memcpy(e->bssid, addr3, 6);
            e->rssi = rssi;
            e->chan = ch;
            e->dirty = true;
        }
        portEXIT_CRITICAL_ISR(&s_mux);
    }
    /* CHAN_ACT only needs the per-channel counter above. */
}

/* ---- BLE passive adverts (receive-only) ---- */

static void on_ble_adv(const uint8_t addr[6], int8_t rssi, const char* name) {
    if (s_coord_pause) return;
    uint8_t mode = s_mode;
    if (mode == TRACK_MODE_LOCATE && s_tgt_kind == TRACK_KIND_BLE) {
        if (mac_eq(addr, s_tgt_mac)) note_locate_rssi(rssi);
    } else if (mode == TRACK_MODE_FIND_BLE) {
        if (s_found_cb) s_found_cb(TRACK_KIND_BLE, 0, rssi, addr, name ? name : "");
    }
}

/* ---- Radio control helpers ---- */

static void promisc_enable(uint8_t channel) {
    if (!s_promisc_on) {
        wifi_promiscuous_filter_t filt = {
            .filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT | WIFI_PROMIS_FILTER_MASK_DATA,
        };
        esp_wifi_set_promiscuous_filter(&filt);
        esp_wifi_set_promiscuous_rx_cb(&promisc_rx);
        esp_wifi_set_promiscuous(true);
        s_promisc_on = true;
    }
    if (channel >= 1 && channel <= 14) {
        esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
    }
}

static void promisc_disable(void) {
    if (s_promisc_on) {
        esp_wifi_set_promiscuous(false);
        s_promisc_on = false;
    }
}

static void ble_enable(void) {
    if (!s_ble_on) { ble_usb_bridge_start_passive_scan(on_ble_adv); s_ble_on = true; }
}
static void ble_disable(void) {
    if (s_ble_on) { ble_usb_bridge_stop_passive_scan(); s_ble_on = false; }
}

/* ---- AP discovery via the normal passive scan (no promiscuous) ---- */

static void find_aps_once(void) {
#ifdef CONFIG_NODE_ROLE_A
    uint8_t ch_start = 1, ch_end = 6;
#else
    uint8_t ch_start = 7, ch_end = 13;
#endif
    wifi_ap_record_t aps[24];
    for (uint8_t ch = ch_start; ch <= ch_end && s_mode == TRACK_MODE_FIND_AP && !s_coord_pause; ch++) {
        wifi_scan_config_t cfg;
        memset(&cfg, 0, sizeof(cfg));
        cfg.channel = ch;
        cfg.show_hidden = true;
        cfg.scan_type = WIFI_SCAN_TYPE_PASSIVE;
        cfg.scan_time.passive = 150;
        if (esp_wifi_scan_start(&cfg, true) != ESP_OK) continue;
        uint16_t count = 24;
        if (esp_wifi_scan_get_ap_records(&count, aps) != ESP_OK) continue;
        for (uint16_t i = 0; i < count && i < 16; i++) {
            if (!s_found_cb) break;
            s_found_cb(TRACK_KIND_WIFI_AP, aps[i].primary, aps[i].rssi, aps[i].bssid,
                       aps[i].ssid[0] ? (const char*)aps[i].ssid : "");
        }
    }
}

/* ---- Tracker task: channel hopping, reporting ---- */

static void emit_locate_update(void) {
    int32_t sum, cnt; int8_t peak; int64_t last;
    portENTER_CRITICAL(&s_mux);
    sum = s_sum_rssi; cnt = s_cnt; peak = s_peak; last = s_last_seen_us;
    s_sum_rssi = 0; s_cnt = 0;
    portEXIT_CRITICAL(&s_mux);

    int8_t rssi = (cnt > 0) ? (int8_t)(sum / cnt) : (int8_t)NO_SIGNAL_RSSI;
    uint8_t pps = (uint8_t)((cnt * 1000 / REPORT_INTERVAL_MS) > 255 ? 255 : (cnt * 1000 / REPORT_INTERVAL_MS));
    uint32_t age_ms = last ? (uint32_t)((esp_timer_get_time() - last) / 1000) : 65535;
    if (age_ms > 65535) age_ms = 65535;
    if (s_update_cb) s_update_cb(rssi, peak, pps, (uint16_t)age_ms);
}

static void emit_dirty_stations(void) {
    int64_t now = esp_timer_get_time();
    for (int i = 0; i < STA_TABLE_SIZE; i++) {
        uint8_t mac[6], bssid[6]; int8_t rssi; uint8_t chan; bool go = false;
        portENTER_CRITICAL(&s_mux);
        if (s_sta[i].used && s_sta[i].dirty &&
            (now - s_sta[i].last_emit_us) > (int64_t)FIND_REFRESH_MS * 1000) {
            memcpy(mac, s_sta[i].mac, 6);
            memcpy(bssid, s_sta[i].bssid, 6);
            rssi = s_sta[i].rssi; chan = s_sta[i].chan;
            s_sta[i].dirty = false;
            s_sta[i].last_emit_us = now;
            go = true;
        }
        portEXIT_CRITICAL(&s_mux);
        if (go && s_found_cb) s_found_cb(TRACK_KIND_WIFI_STA, chan, rssi, mac, "");
    }
}

static void emit_chan_activity(void) {
    char line[160];
    int n = snprintf(line, sizeof(line), "[%c][CHAN]",
#ifdef CONFIG_NODE_ROLE_A
        'A'
#else
        'B'
#endif
    );
    for (int ch = 1; ch <= 14 && n < (int)sizeof(line) - 10; ch++) {
        uint32_t c = s_chan_pkts[ch];
        if (c) n += snprintf(line + n, sizeof(line) - n, " %d:%lu", ch, (unsigned long)c);
    }
    if (s_line_cb) s_line_cb(line);
}

static void tracker_task(void* arg) {
    (void)arg;
#ifdef CONFIG_NODE_ROLE_A
    uint8_t hop_start = 1, hop_end = 6;
#else
    uint8_t hop_start = 7, hop_end = 13;
#endif
    uint8_t hop = hop_start;
    int64_t last_report = 0;

    while (1) {
        uint8_t mode = s_mode;
        if (mode == TRK_IDLE || s_coord_pause) {
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }

        if (mode == TRACK_MODE_LOCATE) {
            if (s_tgt_kind != TRACK_KIND_BLE) promisc_enable(s_tgt_chan);
            vTaskDelay(pdMS_TO_TICKS(REPORT_INTERVAL_MS));
            emit_locate_update();
        } else if (mode == TRACK_MODE_FIND_AP) {
            find_aps_once();
            vTaskDelay(pdMS_TO_TICKS(400));
        } else if (mode == TRACK_MODE_FIND_STA || mode == TRACK_MODE_CHAN_ACT) {
            promisc_enable(hop);
            vTaskDelay(pdMS_TO_TICKS(120));
            hop = (hop >= hop_end) ? hop_start : (uint8_t)(hop + 1);
            int64_t now = esp_timer_get_time();
            if ((now - last_report) > (int64_t)REPORT_INTERVAL_MS * 1000) {
                last_report = now;
                if (mode == TRACK_MODE_FIND_STA) emit_dirty_stations();
                else emit_chan_activity();
            }
        } else if (mode == TRACK_MODE_FIND_BLE) {
            vTaskDelay(pdMS_TO_TICKS(REPORT_INTERVAL_MS));
        } else {
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
}

/* ---- Public API ---- */

esp_err_t rf_tracker_init(rf_tracker_update_cb_t on_update,
                          rf_tracker_found_cb_t on_found,
                          rf_tracker_line_cb_t on_line) {
    s_update_cb = on_update;
    s_found_cb = on_found;
    s_line_cb = on_line;
    xTaskCreate(tracker_task, "rf_tracker", 4096, NULL, 3, NULL);
    ESP_LOGI(TAG, "Passive tracker/locator ready");
    return ESP_OK;
}

esp_err_t rf_tracker_set_target(uint8_t kind, uint8_t channel, const uint8_t mac[6]) {
    if (kind > TRACK_KIND_BLE) return ESP_ERR_INVALID_ARG;
    portENTER_CRITICAL(&s_mux);
    s_tgt_kind = kind;
    s_tgt_chan = channel;
    memcpy(s_tgt_mac, mac, 6);
    portEXIT_CRITICAL(&s_mux);
    reset_locate();
    return ESP_OK;
}

static void clear_tables(void) {
    portENTER_CRITICAL(&s_mux);
    memset(s_sta, 0, sizeof(s_sta));
    for (int i = 0; i < 15; i++) s_chan_pkts[i] = 0;
    portEXIT_CRITICAL(&s_mux);
}

esp_err_t rf_tracker_start(uint8_t mode) {
    if (mode > TRACK_MODE_CHAN_ACT) return ESP_ERR_INVALID_ARG;
    rf_tracker_stop();
    clear_tables();
    reset_locate();
    s_mode = mode;
    if (mode == TRACK_MODE_FIND_BLE || (mode == TRACK_MODE_LOCATE && s_tgt_kind == TRACK_KIND_BLE)) {
        ble_enable();
    }
    ESP_LOGI(TAG, "tracker start mode=%u", mode);
    return ESP_OK;
}

void rf_tracker_stop(void) {
    s_mode = TRK_IDLE;
    promisc_disable();
    ble_disable();
}

bool rf_tracker_active(void) { return s_mode != TRK_IDLE; }

void rf_tracker_set_coord_pause(bool paused) {
    if (s_coord_pause == paused) return;
    s_coord_pause = paused;
    if (paused) {
        /* Drop the radio to idle-ish while a LoRa transmit settles. */
        promisc_disable();
        ble_disable();
    } else if (s_mode != TRK_IDLE) {
        if (s_mode == TRACK_MODE_FIND_BLE ||
            (s_mode == TRACK_MODE_LOCATE && s_tgt_kind == TRACK_KIND_BLE)) {
            ble_enable();
        }
        /* promiscuous re-enables on the next tracker_task tick. */
    }
}
