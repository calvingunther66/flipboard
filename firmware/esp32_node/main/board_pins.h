#pragma once
#include "driver/uart.h"

/*
 * Exact pin mapping from flipper-esp32-lora-perfboard-plan.md wiring table:
 *
 * Flipper Zero <-> ESP32-S3 A:
 *   Flipper TX (pin 13) -> ESP32-S3 A GPIO16 (RX)
 *   Flipper RX (pin 14) <- ESP32-S3 A GPIO15 (TX)
 *   (Note: an earlier prose paragraph in the plan inverted 15/16, but the
 *    wiring table and physical Flipper pinout require A TX=15, A RX=16.)
 *
 * ESP32-S3 A <-> ESP32-S3 B (power-revision wiring):
 *   A GPIO1 (TX) -> B GPIO18 (RX)
 *   B GPIO17 (TX) -> A GPIO2 (RX)
 *
 * The one LoRa32 V3 <-> ESP32-S3 A:
 *   A GPIO6 (TX) -> LoRa GPIO5 (RX)
 *   LoRa GPIO4 (TX) -> A GPIO7 (RX)
 * ESP32-S3 B <-> the same LoRa32 V3:
 *   B GPIO6 (TX) -> LoRa GPIO7 (RX)
 *   LoRa GPIO6 (TX) -> B GPIO7 (RX)
 * LoRa GPIO43/44 stay unused. They are the CP2102 USB serial pins.
 */

#define UART_BAUD_FLIPPER   115200
#define UART_BAUD_INTER_ESP 230400

#ifdef CONFIG_NODE_ROLE_A
#define THIS_NODE_ID        NODE_ESP32_A
#define PEER_NODE_ID        NODE_ESP32_B
#define LOCAL_LORA_NODE_ID  NODE_LORA_A
#define HAS_LOCAL_LORA      1
#define NODE_NAME_STR       "ESP32-S3-A"
#define BLE_DEVICE_NAME     "FlipperLoRa-A"

#define FLIPPER_UART_NUM    UART_NUM_1
#define FLIPPER_TX_PIN      15
#define FLIPPER_RX_PIN      16

#define PEER_UART_NUM       UART_NUM_2
#define PEER_TX_PIN         1
#define PEER_RX_PIN         2

/* UART0 is remapped from default GPIO43/44 to GPIO6/7; console uses USB-Serial-JTAG */
#define LORA_UART_NUM       UART_NUM_0
#define LORA_TX_PIN         6
#define LORA_RX_PIN         7
#else
#define THIS_NODE_ID        NODE_ESP32_B
#define PEER_NODE_ID        NODE_ESP32_A
#define LOCAL_LORA_NODE_ID  NODE_LORA_B
#define HAS_LOCAL_LORA      0
#define NODE_NAME_STR       "ESP32-S3-B"
#define BLE_DEVICE_NAME     "FlipperLoRa-B"

#define PEER_UART_NUM       UART_NUM_1
#define PEER_TX_PIN         17
#define PEER_RX_PIN         18

#define LORA_UART_NUM       UART_NUM_2
#define LORA_TX_PIN         6
#define LORA_RX_PIN         7
#endif
