#include "lora_bridge.h"
#include "protocol.h"
#include "radio_coord.h"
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
    /* The wrapper link is fixed at 115200. A mode command must not change that baud. */
    (void)baud;
    xSemaphoreTake(s_tx_mutex, portMAX_DELAY);
    s_mode = LORA_MODE_MESHCORE;
    s_baud = 115200;
    uart_set_baudrate(LORA_UART_NUM, 115200);
    xSemaphoreGive(s_tx_mutex);
    return ESP_OK;
}

static uint8_t s_lora_seq = 1;

static esp_err_t lora_send_frame(uint8_t cmd, const uint8_t* payload, uint16_t len) {
    proto_frame_t f;
    memset(&f, 0, sizeof(f));
    f.dst = NODE_LORA_A;
    f.src = THIS_NODE_ID;
    f.cmd = cmd;
    f.seq = s_lora_seq++;
    f.len = len;
    if (payload && len) memcpy(f.payload, payload, len);
    uint8_t out[PROTO_MAX_FRAME];
    size_t n = proto_encode(&f, out, sizeof(out));
    if (n == 0) return ESP_ERR_INVALID_ARG;
    xSemaphoreTake(s_tx_mutex, portMAX_DELAY);
    int w = uart_write_bytes(LORA_UART_NUM, out, n);
    xSemaphoreGive(s_tx_mutex);
    return (w == (int)n) ? ESP_OK : ESP_FAIL;
}

esp_err_t lora_bridge_send_raw(const uint8_t* data, size_t len) {
    if (!data || len == 0) return ESP_ERR_INVALID_ARG;
    if (len > PROTO_MAX_PAYLOAD) len = PROTO_MAX_PAYLOAD;
    /* The MeshCore wrapper ignores CMD_LORA_RAW. Stock serial bytes are not spoken. */
    return lora_send_frame(CMD_LORA_RAW, data, (uint16_t)len);
}

esp_err_t lora_bridge_send_text(const char* text) {
    if (!text || text[0] == '\0') return ESP_ERR_INVALID_ARG;
    size_t tlen = strlen(text);
    if (tlen > 160) tlen = 160;
    /* MeshCore wrapper speaks the board framing, not stock serial. */
    return lora_send_frame(CMD_LORA_SEND_TEXT, (const uint8_t*)text, (uint16_t)tlen);
}

static void emit_rx_line(const char* line) {
    if (!line || line[0] == '\0' || !s_rx_cb) return;
    s_rx_cb(line);
}

static void lora_rx_task(void* arg) {
    (void)arg;
    uint8_t rx_buf[128];
    proto_parser_t parser;
    proto_parser_init(&parser);
    proto_frame_t frame;

    while (1) {
        int n = uart_read_bytes(LORA_UART_NUM, rx_buf, sizeof(rx_buf), pdMS_TO_TICKS(30));
        if (n <= 0) continue;
        for (int i = 0; i < n; i++) {
            if (!proto_parser_feed(&parser, rx_buf[i], &frame)) continue;
            if (frame.dst != THIS_NODE_ID && frame.dst != NODE_ALL) continue;
            if (radio_coord_on_frame(&frame)) continue;
            if (frame.cmd == CMD_LORA_RECV_TEXT && frame.len > 0) {
                char text[PROTO_MAX_PAYLOAD + 1];
                memcpy(text, frame.payload, frame.len);
                text[frame.len] = '\0';
                emit_rx_line(text);
            }
        }
    }
}

esp_err_t lora_bridge_init(lora_rx_text_cb_t on_rx_text) {
    s_rx_cb = on_rx_text;
    s_tx_mutex = xSemaphoreCreateMutex();
    if (!s_tx_mutex) return ESP_ERR_NO_MEM;

    s_baud = 115200;
    s_mode = LORA_MODE_MESHCORE;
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
