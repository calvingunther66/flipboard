#pragma once
#include <stddef.h>
#include <stdint.h>

/*
 * Flipper/ESP32 tap for the MeshCore companion on the Heltec LoRa32 V3.
 *
 * UART to ESP32-S3 A: LoRa GPIO5 RX, LoRa GPIO4 TX.
 * UART to ESP32-S3 B: LoRa GPIO7 RX, LoRa GPIO6 TX.
 * Both links use the board framing in protocol.h: 0xAA 0x55, CRC16, 115200.
 *
 * This is deliberately NOT a MeshCore BaseSerialInterface. The companion session
 * (SYNC_NEXT queue, config, contacts) belongs to the phone app over BLE alone. The
 * tap exchanges public channel text with the mesh directly. See MESHCORE-BLE.md.
 *
 * Everything here runs on the Arduino loop task, between mesh loop passes.
 */

/* Originates text on the public channel. Returns NULL once the packet is queued on
 * the mesh, or a short human-readable reason if it was refused. */
typedef const char* (*board_link_send_fn)(const char* text, size_t len);

class BoardLink {
public:
  void begin(board_link_send_fn on_send_text);
  void poll();

  /* RX mirror: a copy of received public channel text, "sender: message". */
  void mirrorText(const char* text);

  /* Radio coordination, called by CoordSX1262Wrapper around each transmit. */
  void announceTransmit(uint16_t hold_ms);
  void announceTransmitDone();
};

extern BoardLink board_link;
