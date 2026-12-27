#pragma once
#include "protocol.h"
#include "esp_err.h"
#include <stddef.h>
#include <stdint.h>

typedef void (*lora_rx_text_cb_t)(const char* text);

esp_err_t lora_bridge_init(lora_rx_text_cb_t on_rx_text);
esp_err_t lora_bridge_set_mode(lora_mode_t mode, uint32_t baud);
lora_mode_t lora_bridge_get_mode(void);
uint32_t lora_bridge_get_baud(void);
const char* lora_bridge_mode_name(lora_mode_t mode);

esp_err_t lora_bridge_send_text(const char* text);
esp_err_t lora_bridge_send_raw(const uint8_t* data, size_t len);
