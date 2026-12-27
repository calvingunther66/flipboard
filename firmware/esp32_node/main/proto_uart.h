#pragma once
#include "protocol.h"
#include "esp_err.h"

typedef void (*proto_frame_cb_t)(const proto_frame_t* frame);

esp_err_t proto_uart_init(proto_frame_cb_t on_local_frame);
esp_err_t proto_uart_send(const proto_frame_t* frame);
esp_err_t proto_uart_send_simple(uint8_t dst, uint8_t cmd, uint8_t seq, const void* payload, uint16_t len);
esp_err_t proto_uart_send_log(const char* text);
