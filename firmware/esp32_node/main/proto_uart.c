#include "proto_uart.h"
#include "board_pins.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include <string.h>

static const char* TAG = "proto_uart";
static proto_frame_cb_t s_local_cb = NULL;
static SemaphoreHandle_t s_tx_mutex = NULL;
static uint8_t s_seq = 0;

static void init_one_uart(uart_port_t port, int tx_pin, int rx_pin, int baud) {
    uart_config_t cfg = {
        .baud_rate = baud,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_driver_install(port, 4096, 2048, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(port, &cfg));
    ESP_ERROR_CHECK(uart_set_pin(port, tx_pin, rx_pin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
}

static esp_err_t write_frame_to_port(uart_port_t port, const proto_frame_t* frame) {
    uint8_t buf[PROTO_MAX_FRAME];
    size_t n = proto_encode(frame, buf, sizeof(buf));
    if (n == 0) return ESP_ERR_INVALID_ARG;
    xSemaphoreTake(s_tx_mutex, portMAX_DELAY);
    int written = uart_write_bytes(port, buf, n);
    xSemaphoreGive(s_tx_mutex);
    return (written == (int)n) ? ESP_OK : ESP_FAIL;
}

esp_err_t proto_uart_send(const proto_frame_t* frame) {
    if (!frame) return ESP_ERR_INVALID_ARG;
#ifdef CONFIG_NODE_ROLE_A
    if (frame->dst == NODE_FLIPPER) {
        return write_frame_to_port(FLIPPER_UART_NUM, frame);
    } else if (frame->dst == NODE_ESP32_B) {
        return write_frame_to_port(PEER_UART_NUM, frame);
    } else if (frame->dst == NODE_ALL) {
        write_frame_to_port(FLIPPER_UART_NUM, frame);
        return write_frame_to_port(PEER_UART_NUM, frame);
    }
    return ESP_OK;
#else
    /* On ESP32-S3 B, frames for the Flipper or A go to A over the peer UART.
     * B reaches the LoRa board on its own direct UART via lora_bridge, not through
     * A, so LoRa-bound frames are not tunnelled here. */
    if (frame->dst == NODE_FLIPPER || frame->dst == NODE_ESP32_A || frame->dst == NODE_ALL) {
        return write_frame_to_port(PEER_UART_NUM, frame);
    }
    return ESP_OK;
#endif
}

esp_err_t proto_uart_send_simple(uint8_t dst, uint8_t cmd, uint8_t seq, const void* payload, uint16_t len) {
    proto_frame_t f;
    memset(&f, 0, sizeof(f));
    f.dst = dst;
    f.src = THIS_NODE_ID;
    f.cmd = cmd;
    f.seq = seq ? seq : ++s_seq;
    if (payload && len > 0) {
        if (len > PROTO_MAX_PAYLOAD) len = PROTO_MAX_PAYLOAD;
        memcpy(f.payload, payload, len);
        f.len = len;
    }
    return proto_uart_send(&f);
}

esp_err_t proto_uart_send_log(const char* text) {
    if (!text) return ESP_OK;
    size_t len = strlen(text);
    if (len > PROTO_MAX_PAYLOAD) len = PROTO_MAX_PAYLOAD;
    return proto_uart_send_simple(NODE_FLIPPER, CMD_LOG_TEXT, 0, text, (uint16_t)len);
}

static void dispatch_rx_frame(uart_port_t rx_port, const proto_frame_t* f) {
    bool for_me = (f->dst == THIS_NODE_ID || f->dst == NODE_ALL);
#ifdef CONFIG_NODE_ROLE_A
    /* The only LoRa board is wired to A. Old NODE_LORA_B frames are delivered here too. */
    if (f->dst == NODE_LORA_A || f->dst == NODE_LORA_B) for_me = true;
#endif
#ifdef CONFIG_NODE_ROLE_A
    /* Forward between Flipper and B as needed */
    if (rx_port == FLIPPER_UART_NUM && (f->dst == NODE_ESP32_B || f->dst == NODE_ALL)) {
        write_frame_to_port(PEER_UART_NUM, f);
    } else if (rx_port == PEER_UART_NUM && (f->dst == NODE_FLIPPER || f->dst == NODE_ALL)) {
        write_frame_to_port(FLIPPER_UART_NUM, f);
    }
#else
    (void)rx_port;
#endif
    if (for_me && s_local_cb) {
        s_local_cb(f);
    }
}

static void uart_rx_task(void* arg) {
    uart_port_t port = (uart_port_t)(intptr_t)arg;
    proto_parser_t parser;
    proto_parser_init(&parser);
    proto_frame_t frame;
    uint8_t rx_buf[256];

    while (1) {
        int n = uart_read_bytes(port, rx_buf, sizeof(rx_buf), pdMS_TO_TICKS(20));
        if (n > 0) {
            for (int i = 0; i < n; i++) {
                if (proto_parser_feed(&parser, rx_buf[i], &frame)) {
                    dispatch_rx_frame(port, &frame);
                }
            }
        }
    }
}

esp_err_t proto_uart_init(proto_frame_cb_t on_local_frame) {
    s_local_cb = on_local_frame;
    s_tx_mutex = xSemaphoreCreateMutex();
    if (!s_tx_mutex) return ESP_ERR_NO_MEM;

#ifdef CONFIG_NODE_ROLE_A
    init_one_uart(FLIPPER_UART_NUM, FLIPPER_TX_PIN, FLIPPER_RX_PIN, UART_BAUD_FLIPPER);
    init_one_uart(PEER_UART_NUM, PEER_TX_PIN, PEER_RX_PIN, UART_BAUD_INTER_ESP);
    xTaskCreate(uart_rx_task, "flipper_rx", 6144, (void*)(intptr_t)FLIPPER_UART_NUM, 6, NULL);
    xTaskCreate(uart_rx_task, "peer_rx", 6144, (void*)(intptr_t)PEER_UART_NUM, 6, NULL);
    ESP_LOGI(TAG, "Node A UARTs ready: Flipper(TX=%d,RX=%d), Peer(TX=%d,RX=%d)",
             FLIPPER_TX_PIN, FLIPPER_RX_PIN, PEER_TX_PIN, PEER_RX_PIN);
#else
    init_one_uart(PEER_UART_NUM, PEER_TX_PIN, PEER_RX_PIN, UART_BAUD_INTER_ESP);
    xTaskCreate(uart_rx_task, "peer_rx", 6144, (void*)(intptr_t)PEER_UART_NUM, 6, NULL);
    ESP_LOGI(TAG, "Node B UART ready: Peer(TX=%d,RX=%d)", PEER_TX_PIN, PEER_RX_PIN);
#endif
    return ESP_OK;
}
