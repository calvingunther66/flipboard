#pragma once
#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

typedef void (*client_line_cb_t)(const char* line);
typedef void (*ble_passive_adv_cb_t)(const uint8_t addr[6], int8_t rssi, const char* name);

esp_err_t ble_usb_bridge_init(client_line_cb_t on_line);
void ble_usb_bridge_send_text(const char* text);
bool ble_usb_bridge_ble_connected(void);

/* Passive BLE observation hook sharing the NimBLE host */
esp_err_t ble_usb_bridge_start_passive_scan(ble_passive_adv_cb_t cb);
void ble_usb_bridge_stop_passive_scan(void);
