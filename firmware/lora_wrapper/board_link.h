#pragma once
#include <Arduino.h>
#include <helpers/BaseSerialInterface.h>

/*
 * Board link for the MeshCore wrapper on the Heltec LoRa32 V3.
 *
 * UART to ESP32-S3 A: LoRa GPIO5 RX, LoRa GPIO4 TX. Same wires as before.
 * UART to ESP32-S3 B: LoRa GPIO7 RX, LoRa GPIO6 TX.
 *
 * Both links use the board framing: 0xAA 0x55, CRC16.
 * This interface translates that framing to MeshCore companion commands,
 * and translates received MeshCore channel text back to CMD_LORA_RECV_TEXT.
 */

class BoardLinkInterface : public BaseSerialInterface {
public:
  void beginLinks();
  void enable() override;
  void disable() override;
  bool isEnabled() const override;
  bool isConnected() const override;
  size_t writeFrame(const uint8_t src[], size_t len) override;
  size_t checkRecvFrame(uint8_t dest[]) override;
  bool isWriteBusy() const override { return false; }

  void announceTransmit(uint16_t hold_ms);
  void announceTransmitDone();
};

extern BoardLinkInterface board_link;
