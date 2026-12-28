#include "protocol.h"
#include "board_pins.h"
#include "proto_uart.h"
#include "lora_bridge.h"
#include "ble_usb_bridge.h"
#include "rf_survey.h"
#include "uart_ota.h"
#include "wifi_attack.h"
#include "nvs_flash.h"
#include "esp_timer.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static const char* TAG = "main";

static void on_lora_rx_text(const char* text) {
    char tagged[280];
    snprintf(tagged, sizeof(tagged), "[LoRa] %s", text);
    /* Forward to Flipper Zero and to connected BLE/USB phone or computer */
    proto_uart_send_simple(NODE_FLIPPER, CMD_LORA_RECV_TEXT, 0, tagged, (uint16_t)strlen(tagged));
    /* Also show received LoRa text on a phone or computer connected to ESP32-S3 B */
    proto_uart_send_simple(NODE_ESP32_B, CMD_LORA_RECV_TEXT, 0, tagged, (uint16_t)strlen(tagged));
    ble_usb_bridge_send_text(tagged);
}

static void on_survey_line(const char* line) {
    if (uart_ota_in_progress()) return;
    proto_uart_send_simple(NODE_FLIPPER, CMD_SCAN_RESULT, 0, line, (uint16_t)strlen(line));
    ble_usb_bridge_send_text(line);
}

static void on_attack_event(const char* line) {
    proto_uart_send_simple(NODE_FLIPPER, CMD_ATK_EVENT, 0, line, (uint16_t)strlen(line));
    ble_usb_bridge_send_text(line);
}

static void on_client_line(const char* line) {
    if (!line || line[0] == '\0') return;

    /* Slash commands over BLE NUS or USB-C CLI; bare text sends via active LoRa */
    if (strncmp(line, "/help", 5) == 0) {
        ble_usb_bridge_send_text("Commands: /send <txt>, /mode meshtastic|proto|meshcore|lorawan, /scan wifi|ble|dual|stop, /status");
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
        ble_usb_bridge_send_text("This board has one LoRa node, wired to ESP32-S3 A");
    } else if (strncmp(line, "/mode ", 6) == 0) {
        const char* m = line + 6;
        lora_mode_t lm = LORA_MODE_MESHTASTIC_TEXT;
        if (strncmp(m, "proto", 5) == 0) lm = LORA_MODE_MESHTASTIC_PROTO;
        else if (strncmp(m, "meshcore", 8) == 0) lm = LORA_MODE_MESHCORE;
        else if (strncmp(m, "lorawan", 7) == 0) lm = LORA_MODE_LORAWAN_AT;
#ifdef CONFIG_NODE_ROLE_A
        lora_bridge_set_mode(lm, 0);
#else
        uint8_t p[5] = { (uint8_t)lm, 0, 0, 0, 0 };
        proto_uart_send_simple(NODE_LORA_A, CMD_LORA_SET_MODE, 0, p, sizeof(p));
#endif
        ble_usb_bridge_send_text("LoRa mode updated");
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
    } else {
        const char* msg = (strncmp(line, "/send ", 6) == 0) ? (line + 6) : line;
#ifdef CONFIG_NODE_ROLE_A
        lora_bridge_send_text(msg);
#else
        proto_uart_send_simple(NODE_LORA_A, CMD_LORA_SEND_TEXT, 0, msg, (uint16_t)strlen(msg));
#endif
        char echo[260];
        snprintf(echo, sizeof(echo), "[TX LoRa] %s", msg);
        ble_usb_bridge_send_text(echo);
        proto_uart_send_log(echo);
    }
}

static void on_proto_frame(const proto_frame_t* f) {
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
#ifndef CONFIG_NODE_ROLE_A
        break;
#endif
        char txt[PROTO_MAX_PAYLOAD + 1];
        memcpy(txt, f->payload, f->len);
        txt[f->len] = '\0';
        lora_bridge_send_text(txt);
        break;
    }
    case CMD_LORA_RAW: {
#ifndef CONFIG_NODE_ROLE_A
        break;
#endif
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
    case CMD_OTA_BEGIN:
    case CMD_OTA_CHUNK:
    case CMD_OTA_END: {
        rf_survey_stop();
        uart_ota_handle_frame(f);
        break;
    }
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
#ifdef CONFIG_NODE_ROLE_A
    ESP_ERROR_CHECK(lora_bridge_init(on_lora_rx_text));
#endif
    ESP_ERROR_CHECK(ble_usb_bridge_init(on_client_line));
    ESP_ERROR_CHECK(rf_survey_init(on_survey_line));
    ESP_ERROR_CHECK(wifi_attack_init(on_attack_event));

    ESP_LOGW(TAG, "%s v%s booted", NODE_NAME_STR, FW_VERSION_STR);
    proto_uart_send_log(NODE_NAME_STR " v" FW_VERSION_STR " ready");
}
