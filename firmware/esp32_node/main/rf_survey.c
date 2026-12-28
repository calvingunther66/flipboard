#include "rf_survey.h"
#include "ble_usb_bridge.h"
#include "board_pins.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <stdio.h>

static const char* TAG = "rf_survey";
static rf_survey_line_cb_t s_cb = NULL;
static volatile rf_scan_mode_t s_mode = SCAN_MODE_STOP;
static volatile rf_scan_mode_t s_wanted = SCAN_MODE_STOP;
static volatile bool s_coord_pause = false;
static bool s_wifi_inited = false;
static uint32_t s_ble_report_count = 0;

static const char* auth_to_str(wifi_auth_mode_t m) {
    switch (m) {
    case WIFI_AUTH_OPEN:         return "OPEN";
    case WIFI_AUTH_WEP:          return "WEP";
    case WIFI_AUTH_WPA_PSK:      return "WPA";
    case WIFI_AUTH_WPA2_PSK:     return "WPA2";
    case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/2";
    case WIFI_AUTH_WPA3_PSK:     return "WPA3";
    case WIFI_AUTH_WPA2_WPA3_PSK:return "WPA2/3";
    default:                     return "AUTH";
    }
}

static void on_ble_adv(const uint8_t addr[6], int8_t rssi, const char* name) {
    if (s_coord_pause) return;
    if (s_mode != SCAN_MODE_BLE && s_mode != SCAN_MODE_DUAL) return;
    if (++s_ble_report_count > 30) return; /* Rate-limit per cycle */
    char line[140];
    snprintf(line, sizeof(line), "[%c][BLE] %ddBm %02X:%02X:%02X:%02X:%02X:%02X %s",
#ifdef CONFIG_NODE_ROLE_A
             'A',
#else
             'B',
#endif
             (int)rssi, addr[5], addr[4], addr[3], addr[2], addr[1], addr[0],
             (name && name[0]) ? name : "<unnamed>");
    if (s_cb) s_cb(line);
}

static void wifi_survey_task(void* arg) {
    (void)arg;
    wifi_ap_record_t aps[24];

    while (1) {
        rf_scan_mode_t m = s_mode;
        if (s_coord_pause) {
            s_ble_report_count = 0;
            vTaskDelay(pdMS_TO_TICKS(40));
        } else if (m == SCAN_MODE_WIFI || m == SCAN_MODE_DUAL) {
            /* Split 2.4 GHz channels across A (1-6) and B (7-13) for faster dual-antenna survey */
#ifdef CONFIG_NODE_ROLE_A
            uint8_t ch_start = 1, ch_end = 6;
#else
            uint8_t ch_start = 7, ch_end = 13;
#endif
            for (uint8_t ch = ch_start; ch <= ch_end && !s_coord_pause && (s_mode == SCAN_MODE_WIFI || s_mode == SCAN_MODE_DUAL); ch++) {
                wifi_scan_config_t cfg;
                memset(&cfg, 0, sizeof(cfg));
                cfg.channel = ch;
                cfg.show_hidden = true;
                cfg.scan_type = WIFI_SCAN_TYPE_PASSIVE; /* Strictly passive listening */
                cfg.scan_time.passive = 180;

                if (esp_wifi_scan_start(&cfg, true) == ESP_OK) {
                    uint16_t count = 24;
                    if (esp_wifi_scan_get_ap_records(&count, aps) == ESP_OK) {
                        for (uint16_t i = 0; i < count && i < 12; i++) {
                            char line[160];
                            snprintf(line, sizeof(line), "[%c][WiFi] ch%u %ddBm %s %02X:%02X:%02X:%02X:%02X:%02X \"%s\"",
#ifdef CONFIG_NODE_ROLE_A
                                     'A',
#else
                                     'B',
#endif
                                     (unsigned)aps[i].primary,
                                     (int)aps[i].rssi,
                                     auth_to_str(aps[i].authmode),
                                     aps[i].bssid[0], aps[i].bssid[1], aps[i].bssid[2],
                                     aps[i].bssid[3], aps[i].bssid[4], aps[i].bssid[5],
                                     aps[i].ssid[0] ? (const char*)aps[i].ssid : "<hidden>");
                            if (s_cb) s_cb(line);
                        }
                    }
                }
                vTaskDelay(pdMS_TO_TICKS(50));
            }
            s_ble_report_count = 0;
            vTaskDelay(pdMS_TO_TICKS(1000));
        } else {
            s_ble_report_count = 0;
            vTaskDelay(pdMS_TO_TICKS(250));
        }
    }
}

esp_err_t rf_survey_init(rf_survey_line_cb_t on_result_line) {
    s_cb = on_result_line;
    if (!s_wifi_inited) {
        ESP_ERROR_CHECK(esp_netif_init());
        ESP_ERROR_CHECK(esp_event_loop_create_default());
        esp_netif_create_default_wifi_sta();
        wifi_init_config_t wcfg = WIFI_INIT_CONFIG_DEFAULT();
        ESP_ERROR_CHECK(esp_wifi_init(&wcfg));
        ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
        ESP_ERROR_CHECK(esp_wifi_start());
        s_wifi_inited = true;
    }
    xTaskCreate(wifi_survey_task, "wifi_survey", 6144, NULL, 3, NULL);
    ESP_LOGI(TAG, "Passive 2.4 GHz RF survey ready");
    return ESP_OK;
}

static void apply_wanted_scan(void) {
    rf_scan_mode_t mode = s_wanted;
    if (s_coord_pause) {
        s_mode = SCAN_MODE_STOP;
        ble_usb_bridge_stop_passive_scan();
        if (s_wifi_inited) {
            esp_wifi_scan_stop();
        }
        return;
    }
    s_mode = mode;
    s_ble_report_count = 0;
    if (mode == SCAN_MODE_BLE || mode == SCAN_MODE_DUAL) {
        ble_usb_bridge_start_passive_scan(on_ble_adv);
    } else {
        ble_usb_bridge_stop_passive_scan();
    }
}

esp_err_t rf_survey_start(rf_scan_mode_t mode) {
    s_wanted = mode;
    apply_wanted_scan();
    return ESP_OK;
}

void rf_survey_stop(void) {
    s_wanted = SCAN_MODE_STOP;
    s_mode = SCAN_MODE_STOP;
    ble_usb_bridge_stop_passive_scan();
}

rf_scan_mode_t rf_survey_get_mode(void) {
    return s_wanted;
}

void rf_survey_set_coord_pause(bool paused) {
    if (s_coord_pause == paused) return;
    s_coord_pause = paused;
    apply_wanted_scan();
}

bool rf_survey_coord_paused(void) {
    return s_coord_pause;
}
