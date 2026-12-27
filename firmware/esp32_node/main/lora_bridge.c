#include "lora_bridge.h"
#include "board_pins.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>

static const char* TAG = "lora_bridge";
static lora_rx_text_cb_t s_rx_cb = NULL;
static SemaphoreHandle_t s_tx_mutex = NULL;
static lora_mode_t s_mode = (lora_mode_t)CONFIG_DEFAULT_LORA_MODE;
static uint32_t s_baud = CONFIG_DEFAULT_LORA_BAUD;

/* MeshCore Companion Radio Serial framing constants */
#define MESHCORE_START_APP_TO_RADIO 0x3C /* '<' */
#define MESHCORE_START_RADIO_TO_APP 0x3E /* '>' */
#define MESHCORE_CMD_SEND_CHAN_MSG  0x03 /* CMD_SEND_CHANNEL_TXT_MSG */
#define MESHCORE_RESP_CONTACT_MSG   0x07
#define MESHCORE_RESP_CHAN_MSG      0x08

const char* lora_bridge_mode_name(lora_mode_t mode) {
    switch (mode) {
    case LORA_MODE_MESHTASTIC_TEXT:  return "Meshtastic-Text";
    case LORA_MODE_MESHTASTIC_PROTO: return "Meshtastic-Proto";
    case LORA_MODE_MESHCORE:         return "MeshCore";
    case LORA_MODE_LORAWAN_AT:       return "LoRaWAN-AT";
    default:                         return "Unknown";
    }
}

lora_mode_t lora_bridge_get_mode(void) { return s_mode; }
uint32_t lora_bridge_get_baud(void) { return s_baud; }

esp_err_t lora_bridge_set_mode(lora_mode_t mode, uint32_t baud) {
    if (mode < LORA_MODE_MESHTASTIC_TEXT || mode > LORA_MODE_LORAWAN_AT) {
        return ESP_ERR_INVALID_ARG;
    }
    if (baud == 0) {
        switch (mode) {
        case LORA_MODE_MESHTASTIC_TEXT:  baud = 38400;  break;
        case LORA_MODE_MESHTASTIC_PROTO: baud = 115200; break;
        case LORA_MODE_MESHCORE:         baud = 115200; break;
        case LORA_MODE_LORAWAN_AT:       baud = 9600;   break;
        default:                         baud = 38400;  break;
        }
    }
    xSemaphoreTake(s_tx_mutex, portMAX_DELAY);
    s_mode = mode;
    s_baud = baud;
    uart_set_baudrate(LORA_UART_NUM, baud);
    xSemaphoreGive(s_tx_mutex);
    return ESP_OK;
}

esp_err_t lora_bridge_send_raw(const uint8_t* data, size_t len) {
    if (!data || len == 0) return ESP_ERR_INVALID_ARG;
    xSemaphoreTake(s_tx_mutex, portMAX_DELAY);
    int w = uart_write_bytes(LORA_UART_NUM, data, len);
    xSemaphoreGive(s_tx_mutex);
    return (w == (int)len) ? ESP_OK : ESP_FAIL;
}

esp_err_t lora_bridge_send_text(const char* text) {
    if (!text || text[0] == '\0') return ESP_ERR_INVALID_ARG;
    size_t tlen = strlen(text);
    if (tlen > 220) tlen = 220;

    if (s_mode == LORA_MODE_MESHTASTIC_TEXT) {
        /* Stock Meshtastic Serial Module in TEXTMSG mode: newline-terminated UTF-8 */
        char line[230];
        memcpy(line, text, tlen);
        line[tlen] = '\n';
        return lora_bridge_send_raw((const uint8_t*)line, tlen + 1);
    } else if (s_mode == LORA_MODE_MESHCORE) {
        /*
         * Stock MeshCore Companion Radio Serial Protocol:
         *   [0x3C] [len_lo] [len_hi] [cmd=0x03] [txt_type=0x00] [channel_idx=0x00] [ts:4 LE] [utf8...]
         */
        uint8_t pkt[256];
        uint16_t plen = (uint16_t)(1 + 1 + 1 + 4 + tlen);
        pkt[0] = MESHCORE_START_APP_TO_RADIO;
        pkt[1] = (uint8_t)(plen & 0xFF);
        pkt[2] = (uint8_t)((plen >> 8) & 0xFF);
        pkt[3] = MESHCORE_CMD_SEND_CHAN_MSG;
        pkt[4] = 0x00; /* TXT_TYPE_PLAIN */
        pkt[5] = 0x00; /* default public/primary channel 0 */
        uint32_t ts = (uint32_t)(xTaskGetTickCount() / configTICK_RATE_HZ);
        pkt[6] = (uint8_t)(ts & 0xFF);
        pkt[7] = (uint8_t)((ts >> 8) & 0xFF);
        pkt[8] = (uint8_t)((ts >> 16) & 0xFF);
        pkt[9] = (uint8_t)((ts >> 24) & 0xFF);
        memcpy(&pkt[10], text, tlen);
        return lora_bridge_send_raw(pkt, 3 + plen);
    } else if (s_mode == LORA_MODE_LORAWAN_AT) {
        /*
         * Stock LoRaWAN AT-command modem:
         *   If input already starts with "AT", pass it straight through;
         *   otherwise hex-encode text as an unconfirmed uplink on port 2: AT+SEND=2:<HEX>\r\n
         */
        if (tlen >= 2 && (text[0] == 'A' || text[0] == 'a') && (text[1] == 'T' || text[1] == 't')) {
            char cmd[240];
            int n = snprintf(cmd, sizeof(cmd), "%.*s\r\n", (int)tlen, text);
            return lora_bridge_send_raw((const uint8_t*)cmd, (size_t)n);
        }
        char cmd[512];
        int pos = snprintf(cmd, sizeof(cmd), "AT+SEND=2:");
        size_t max_bytes = tlen > 100 ? 100 : tlen;
        for (size_t i = 0; i < max_bytes && pos < (int)sizeof(cmd) - 4; i++) {
            pos += snprintf(cmd + pos, sizeof(cmd) - pos, "%02X", (unsigned char)text[i]);
        }
        cmd[pos++] = '\r';
        cmd[pos++] = '\n';
        return lora_bridge_send_raw((const uint8_t*)cmd, (size_t)pos);
    } else {
        /* LORA_MODE_MESHTASTIC_PROTO: raw line fallback if text sent directly */
        char line[230];
        memcpy(line, text, tlen);
        line[tlen] = '\n';
        return lora_bridge_send_raw((const uint8_t*)line, tlen + 1);
    }
}

static void emit_rx_line(const char* line) {
    if (!line || line[0] == '\0' || !s_rx_cb) return;
    s_rx_cb(line);
}

static void lora_rx_task(void* arg) {
    (void)arg;
    uint8_t rx_buf[128];
    char line_buf[256];
    size_t line_len = 0;

    /* MeshCore binary parser state */
    uint8_t mc_state = 0;
    uint16_t mc_len = 0;
    uint16_t mc_idx = 0;
    uint8_t mc_pkt[260];

    while (1) {
        int n = uart_read_bytes(LORA_UART_NUM, rx_buf, sizeof(rx_buf), pdMS_TO_TICKS(30));
        if (n <= 0) continue;

        if (s_mode == LORA_MODE_MESHCORE) {
            for (int i = 0; i < n; i++) {
                uint8_t b = rx_buf[i];
                if (mc_state == 0) {
                    if (b == MESHCORE_START_RADIO_TO_APP) {
                        mc_state = 1;
                    }
                } else if (mc_state == 1) {
                    mc_len = b;
                    mc_state = 2;
                } else if (mc_state == 2) {
                    mc_len |= ((uint16_t)b << 8);
                    mc_idx = 0;
                    mc_state = (mc_len > 0 && mc_len <= sizeof(mc_pkt)) ? 3 : 0;
                } else if (mc_state == 3) {
                    mc_pkt[mc_idx++] = b;
                    if (mc_idx == mc_len) {
                        mc_state = 0;
                        uint8_t code = mc_pkt[0];
                        if ((code == MESHCORE_RESP_CHAN_MSG || code == MESHCORE_RESP_CONTACT_MSG) && mc_len > 8) {
                            /* Extract printable UTF-8 tail from MeshCore message payload */
                            size_t off = (code == MESHCORE_RESP_CHAN_MSG) ? 8 : 12;
                            if (off < mc_len) {
                                size_t mlen = mc_len - off;
                                if (mlen > sizeof(line_buf) - 16) mlen = sizeof(line_buf) - 16;
                                char out[256];
                                snprintf(out, sizeof(out), "[MC] %.*s", (int)mlen, (const char*)&mc_pkt[off]);
                                emit_rx_line(out);
                            }
                        } else {
                            char out[64];
                            snprintf(out, sizeof(out), "[MC frame 0x%02X len=%u]", code, (unsigned)mc_len);
                            emit_rx_line(out);
                        }
                    }
                }
            }
        } else {
            /* Line-oriented parsing for Meshtastic TEXTMSG, LoRaWAN AT, and Proto logs */
            for (int i = 0; i < n; i++) {
                char c = (char)rx_buf[i];
                if (c == '\r' || c == '\n') {
                    if (line_len > 0) {
                        line_buf[line_len] = '\0';
                        emit_rx_line(line_buf);
                        line_len = 0;
                    }
                } else if (c >= 0x20 && c < 0x7F) {
                    if (line_len < sizeof(line_buf) - 1) {
                        line_buf[line_len++] = c;
                    }
                }
            }
        }
    }
}

esp_err_t lora_bridge_init(lora_rx_text_cb_t on_rx_text) {
    s_rx_cb = on_rx_text;
    s_tx_mutex = xSemaphoreCreateMutex();
    if (!s_tx_mutex) return ESP_ERR_NO_MEM;

    uart_config_t cfg = {
        .baud_rate = (int)s_baud,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_driver_install(LORA_UART_NUM, 2048, 1024, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(LORA_UART_NUM, &cfg));
    ESP_ERROR_CHECK(uart_set_pin(LORA_UART_NUM, LORA_TX_PIN, LORA_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    xTaskCreate(lora_rx_task, "lora_rx", 4096, NULL, 5, NULL);
    ESP_LOGI(TAG, "LoRa UART ready (port=%d TX=%d RX=%d mode=%s baud=%lu)",
             LORA_UART_NUM, LORA_TX_PIN, LORA_RX_PIN, lora_bridge_mode_name(s_mode), (unsigned long)s_baud);
    return ESP_OK;
}
