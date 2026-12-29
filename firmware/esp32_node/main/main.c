#include "protocol.h"
#include "board_pins.h"
#include "proto_uart.h"
#include "lora_bridge.h"
#include "ble_usb_bridge.h"
#include "rf_survey.h"
#include "uart_ota.h"
#include "radio_coord.h"
#include "rf_tracker.h"
#ifdef CONFIG_ENABLE_WIFI_ATTACK
#include "wifi_attack.h"
#endif
#include "nvs_flash.h"
#include "esp_timer.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static const char* TAG = "main";

static void on_lora_rx_text(const char* text) {
    /* Serial delivery is after the LoRa radio event. A reply transmit may follow. */
    radio_coord_note_lora_serial();
    char tagged[280];
    snprintf(tagged, sizeof(tagged), "[LoRa] %s", text);
    /* Forward to Flipper Zero and to connected BLE/USB phone or computer */
    /* A forwards received LoRa text to the Flipper. B hears the same text on its
     * own LoRa UART, so B must not send it to the Flipper again. */
#ifdef CONFIG_NODE_ROLE_A
    proto_uart_send_simple(NODE_FLIPPER, CMD_LORA_RECV_TEXT, 0, tagged, (uint16_t)strlen(tagged));
#endif
    ble_usb_bridge_send_text(tagged);
}

static void on_survey_line(const char* line) {
    if (uart_ota_in_progress()) return;
    proto_uart_send_simple(NODE_FLIPPER, CMD_SCAN_RESULT, 0, line, (uint16_t)strlen(line));
    ble_usb_bridge_send_text(line);
}

/* Passive tracker: periodic RSSI reading for the locked target (this board). */
static void on_track_update(int8_t rssi, int8_t peak, uint8_t pps, uint16_t age_ms) {
    uint8_t p[6];
    p[0] = THIS_NODE_ID;
    p[1] = (uint8_t)rssi;
    p[2] = (uint8_t)peak;
    p[3] = pps;
    p[4] = (uint8_t)(age_ms & 0xFF);
    p[5] = (uint8_t)((age_ms >> 8) & 0xFF);
    proto_uart_send_simple(NODE_FLIPPER, CMD_TRACK_UPDATE, 0, p, sizeof(p));
}

/* Passive tracker: a discovered candidate during a FIND_* sweep. */
static void on_track_found(uint8_t kind, uint8_t channel, int8_t rssi,
                           const uint8_t mac[6], const char* name) {
    uint8_t p[9 + TRACK_NAME_MAX];
    p[0] = kind;
    p[1] = channel;
    p[2] = (uint8_t)rssi;
    memcpy(&p[3], mac, 6);
    size_t nlen = name ? strlen(name) : 0;
    if (nlen > TRACK_NAME_MAX) nlen = TRACK_NAME_MAX;
    memcpy(&p[9], name, nlen);
    proto_uart_send_simple(NODE_FLIPPER, CMD_TRACK_FOUND, 0, p, (uint16_t)(9 + nlen));

    char ln[96];
    snprintf(ln, sizeof(ln), "[%s][FOUND] k%u ch%u %ddBm %02X:%02X:%02X:%02X:%02X:%02X %s",
             NODE_NAME_STR, kind, channel, (int)rssi,
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], name ? name : "");
    ble_usb_bridge_send_text(ln);
}

static void on_track_line(const char* line) {
    proto_uart_send_simple(NODE_FLIPPER, CMD_SCAN_RESULT, 0, line, (uint16_t)strlen(line));
    ble_usb_bridge_send_text(line);
}

#ifdef CONFIG_ENABLE_WIFI_ATTACK
static void on_attack_event(const char* line) {
    proto_uart_send_simple(NODE_FLIPPER, CMD_ATK_EVENT, 0, line, (uint16_t)strlen(line));
    ble_usb_bridge_send_text(line);
}
#endif

static void on_client_line(const char* line) {
    if (!line || line[0] == '\0') return;

    /* Slash commands over BLE NUS or USB-C CLI; bare text sends via active LoRa */
    if (strncmp(line, "/help", 5) == 0) {
        ble_usb_bridge_send_text("Commands: /send <txt>, /mode meshcore, /scan wifi|ble|dual|stop, /find ap|sta|ble|chan, /track(stop), /status");
    } else if (strncmp(line, "/status", 7) == 0) {
        char st[160];
        snprintf(st, sizeof(st), "%s fw=%s lora=%s(%lu) target=%s scan=%d ble=%d",
                 NODE_NAME_STR, FW_VERSION_STR,
                 lora_bridge_mode_name(lora_bridge_get_mode()),
                 (unsigned long)lora_bridge_get_baud(),
                 "one",
                 (int)rf_survey_get_mode(),
                 ble_usb_bridge_ble_connected() ? 1 : 0);
        ble_usb_bridge_send_text(st);
    } else if (strncmp(line, "/lora", 5) == 0) {
        ble_usb_bridge_send_text("This board has one LoRa node, with a direct link from both ESP32-S3 A and ESP32-S3 B");
    } else if (strncmp(line, "/mode ", 6) == 0) {
        const char* m = line + 6;
        lora_mode_t lm = LORA_MODE_MESHTASTIC_TEXT;
        if (strncmp(m, "proto", 5) == 0) lm = LORA_MODE_MESHTASTIC_PROTO;
        else if (strncmp(m, "meshcore", 8) == 0) lm = LORA_MODE_MESHCORE;
        else if (strncmp(m, "lorawan", 7) == 0) lm = LORA_MODE_LORAWAN_AT;
        (void)lm;
        ble_usb_bridge_send_text("LoRa board runs the MeshCore wrapper");
    } else if (strncmp(line, "/scan ", 6) == 0) {
        const char* s = line + 6;
        if (strncmp(s, "stop", 4) == 0) {
            rf_survey_stop();
            proto_uart_send_simple(PEER_NODE_ID, CMD_SCAN_STOP, 0, NULL, 0);
            ble_usb_bridge_send_text("Scan stopped");
        } else {
            uint8_t mode = SCAN_MODE_WIFI;
            if (strncmp(s, "ble", 3) == 0) mode = SCAN_MODE_BLE;
            else if (strncmp(s, "dual", 4) == 0) mode = SCAN_MODE_DUAL;
            rf_survey_start((rf_scan_mode_t)mode);
            proto_uart_send_simple(PEER_NODE_ID, CMD_SCAN_START, 0, &mode, 1);
            ble_usb_bridge_send_text("Passive scan started");
        }
    } else if (strncmp(line, "/find ", 6) == 0) {
        const char* w = line + 6;
        uint8_t m = TRACK_MODE_FIND_AP;
        if (strncmp(w, "sta", 3) == 0) m = TRACK_MODE_FIND_STA;
        else if (strncmp(w, "ble", 3) == 0) m = TRACK_MODE_FIND_BLE;
        else if (strncmp(w, "chan", 4) == 0) m = TRACK_MODE_CHAN_ACT;
        rf_survey_stop();
        rf_tracker_start(m);
        ble_usb_bridge_send_text("Tracker find started (passive)");
    } else if (strncmp(line, "/track", 6) == 0) {
        rf_tracker_stop();
        ble_usb_bridge_send_text("Tracker stopped");
    } else {
        const char* msg = (strncmp(line, "/send ", 6) == 0) ? (line + 6) : line;
        radio_coord_before_lora_tx();
        lora_bridge_send_text(msg);
        char echo[260];
        snprintf(echo, sizeof(echo), "[TX LoRa] %s", msg);
        ble_usb_bridge_send_text(echo);
        proto_uart_send_log(echo);
    }
}

static void on_proto_frame(const proto_frame_t* f) {
    if (radio_coord_on_frame(f)) return;
    switch (f->cmd) {
    case CMD_PING: {
        char pong[160];
        uint32_t up = (uint32_t)(esp_timer_get_time() / 1000000ULL);
        snprintf(pong, sizeof(pong), "%s v%s up=%lus lora=%s(%lu) scan=%d ble=%d",
                 NODE_NAME_STR, FW_VERSION_STR, (unsigned long)up,
                 lora_bridge_mode_name(lora_bridge_get_mode()),
                 (unsigned long)lora_bridge_get_baud(),
                 (int)rf_survey_get_mode(),
                 ble_usb_bridge_ble_connected() ? 1 : 0);
        proto_uart_send_simple(f->src, CMD_PONG, f->seq, pong, (uint16_t)strlen(pong));
        break;
    }
    case CMD_LORA_SEND_TEXT: {
        char txt[PROTO_MAX_PAYLOAD + 1];
        memcpy(txt, f->payload, f->len);
        txt[f->len] = '\0';
        radio_coord_before_lora_tx();
        lora_bridge_send_text(txt);
        break;
    }
    case CMD_LORA_RAW: {
        radio_coord_before_lora_tx();
        lora_bridge_send_raw(f->payload, f->len);
        break;
    }
    case CMD_LORA_SET_MODE: {
#ifndef CONFIG_NODE_ROLE_A
        break;
#endif
        if (f->len >= 1) {
            lora_mode_t m = (lora_mode_t)f->payload[0];
            uint32_t baud = 0;
            if (f->len >= 5) {
                baud = (uint32_t)f->payload[1] | ((uint32_t)f->payload[2] << 8) |
                       ((uint32_t)f->payload[3] << 16) | ((uint32_t)f->payload[4] << 24);
            }
            lora_bridge_set_mode(m, baud);
            char msg[96];
            snprintf(msg, sizeof(msg), "%s LoRa -> %s (%lu)", NODE_NAME_STR,
                     lora_bridge_mode_name(lora_bridge_get_mode()),
                     (unsigned long)lora_bridge_get_baud());
            proto_uart_send_log(msg);
        }
        break;
    }
    case CMD_LORA_RECV_TEXT: {
#ifndef CONFIG_NODE_ROLE_A
        /* Received LoRa text relayed by A, for a phone or computer connected to B */
        char txt[PROTO_MAX_PAYLOAD + 1];
        memcpy(txt, f->payload, f->len);
        txt[f->len] = '\0';
        ble_usb_bridge_send_text(txt);
#endif
        break;
    }
    case CMD_SCAN_START: {
        rf_scan_mode_t m = (f->len >= 1) ? (rf_scan_mode_t)f->payload[0] : SCAN_MODE_WIFI;
        rf_survey_start(m);
        break;
    }
    case CMD_SCAN_STOP: {
        rf_survey_stop();
        break;
    }
    case CMD_TRACK_SET_TARGET: {
        if (f->len >= 8) {
            rf_tracker_set_target(f->payload[0], f->payload[1], &f->payload[2]);
        }
        break;
    }
    case CMD_TRACK_START: {
        rf_survey_stop(); /* tracker and survey share the Wi-Fi radio */
        uint8_t m = (f->len >= 1) ? f->payload[0] : TRACK_MODE_FIND_AP;
        rf_tracker_start(m);
        break;
    }
    case CMD_TRACK_STOP: {
        rf_tracker_stop();
        break;
    }
    case CMD_OTA_BEGIN:
    case CMD_OTA_CHUNK:
    case CMD_OTA_END: {
        rf_survey_stop();
        uart_ota_handle_frame(f);
        break;
    }
#ifdef CONFIG_ENABLE_WIFI_ATTACK
    case CMD_ATK_ADD_TARGET: {
        if (f->len >= 7) {
            wifi_attack_add_target(f->payload[0], &f->payload[1]);
        }
        break;
    }
    case CMD_ATK_CLEAR_TGTS: {
        wifi_attack_clear_targets();
        break;
    }
    case CMD_ATK_START: {
        rf_survey_stop();
        rf_attack_type_t t = (f->len >= 1) ? (rf_attack_type_t)f->payload[0] : ATK_DEAUTH;
        uint8_t param = (f->len >= 2) ? f->payload[1] : 0;
        esp_err_t e = wifi_attack_start(t, param);
        char m[80];
        snprintf(m, sizeof(m), "%s attack t=%d tgts=%u %s", NODE_NAME_STR, (int)t,
                 (unsigned)wifi_attack_target_count(), (e == ESP_OK) ? "started" : "FAILED");
        proto_uart_send_simple(NODE_FLIPPER, CMD_ATK_EVENT, 0, m, (uint16_t)strlen(m));
        break;
    }
    case CMD_ATK_STOP: {
        wifi_attack_stop();
        proto_uart_send_simple(NODE_FLIPPER, CMD_ATK_EVENT, 0,
                               NODE_NAME_STR " attack stopped",
                               (uint16_t)strlen(NODE_NAME_STR " attack stopped"));
        break;
    }
#endif
    default:
        break;
    }
}

void app_main(void) {
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    /* Confirm running OTA image is healthy to cancel automatic rollback */
    uart_ota_mark_valid();

    ESP_ERROR_CHECK(proto_uart_init(on_proto_frame));
    ESP_ERROR_CHECK(lora_bridge_init(on_lora_rx_text));
    ESP_ERROR_CHECK(ble_usb_bridge_init(on_client_line));
    ESP_ERROR_CHECK(rf_survey_init(on_survey_line));
    ESP_ERROR_CHECK(radio_coord_init());
    ESP_ERROR_CHECK(rf_tracker_init(on_track_update, on_track_found, on_track_line));
#ifdef CONFIG_ENABLE_WIFI_ATTACK
    ESP_ERROR_CHECK(wifi_attack_init(on_attack_event));
#endif

    ESP_LOGW(TAG, "%s v%s booted", NODE_NAME_STR, FW_VERSION_STR);
    proto_uart_send_log(NODE_NAME_STR " v" FW_VERSION_STR " ready");
}
