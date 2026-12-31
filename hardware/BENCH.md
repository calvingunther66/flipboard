# Bench bring-up with DuPont jumpers (no perfboard, no LoRa board)

A temporary rig to run the test firmware on the **Flipper + the two ESP32-S3
boards** using only jumper wires, before the perfboard / LoRa32 board / soldering
gear arrive. Pins match the firmware (`firmware/esp32_node/main/board_pins.h`)
exactly, so nothing you test here changes when you solder the real board.

## 0. Flash first (over USB-C)

The Flipper cannot flash a blank ESP32-S3 over these jumpers (EN / GPIO0-BOOT /
ROM-serial are not wired to it), so flash each board once from a PC over its own
USB-C:

- Node A: `firmware/artifacts/esp32_a_merged.bin` at offset `0x0`
- Node B: `firmware/artifacts/esp32_b_merged.bin` at offset `0x0`

Copy `firmware/artifacts/lora_rf_suite.fap` to `SD:/apps/GPIO/` on the Flipper.

Logic levels are 3.3 V on both the Flipper GPIO header and the ESP32-S3 — wire
them directly, no level shifter.

## 1. Minimal rig: Flipper + Node A (3 wires)

Covers Ping/Status, passive Wi-Fi/BLE survey (channels 1-6), Tracker/Locator
(Node A only), and the BLE/USB CLI.

| From | To | Note |
|---|---|---|
| Flipper pin 13 (TX) | A GPIO16 (RX) | cross TX -> RX |
| Flipper pin 14 (RX) | A GPIO15 (TX) | cross TX -> RX |
| Flipper pin 11 or 18 (GND) | A GND | common ground (required) |

Power Node A from its own USB-C cable.

```
 Flipper GPIO            ESP32-S3 A
 pin 13 TX  ───────────▶ GPIO16 RX
 pin 14 RX  ◀─────────── GPIO15 TX
 pin 11 GND ──────────── GND
                         (USB-C powers A)
```

## 2. Full rig: add Node B (3 more wires)

Adds dual-band survey (A ch 1-6 + B ch 7-13), the A-vs-B antenna "lean" hint in
Locate, and the inter-node link.

| From | To | Note |
|---|---|---|
| A GPIO1 (TX) | B GPIO18 (RX) | inter-ESP link, 230400 baud |
| B GPIO17 (TX) | A GPIO2 (RX) | inter-ESP link |
| A GND | B GND | common ground (required) |

Power Node B from its own USB-C (simplest), or mirror the final board by
jumpering A 5V -> B 5V instead. The A<->B ground wire is required either way.

```
 ESP32-S3 A              ESP32-S3 B
 GPIO1  TX ────────────▶ GPIO18 RX
 GPIO2  RX ◀──────────── GPIO17 TX
 GND    ──────────────── GND
 (own USB-C)             (own USB-C, or A 5V -> B 5V)
```

## Baud rates (already in firmware, no change)

- Flipper <-> A: 115200 8N1
- A <-> B: 230400 8N1

## What works on the bench vs. what needs the LoRa board

Works now: Ping / Node Status, Survey (Wi-Fi / BLE / Dual), Tracker / Locator
(Find AP / STA / BLE, locate meter, channel activity), BLE pairing
(`FlipperLoRa-A` / `-B`) and the USB-C CLI.

Needs the LoRa32 V3 board (still in transit): "Text via LoRa", LoRa firmware
modes, and receiving LoRa text. Add it later per `hardware/plan-lora-single/`:
A GPIO6/7 <-> LoRa GPIO5/4, B GPIO6/7 <-> LoRa GPIO7/6, LoRa 5V from Flipper pin 1.
The perfboard powers A and B from Flipper pin 1 too, so this rig's USB power does not
carry over to it.

## Gotchas

- Always cross TX <-> RX. TX of one board goes to RX of the other.
- Common ground between every board is mandatory or the UARTs stay silent.
- Keep the A<->B jumpers short; the 230400 link is the first suspect if Node B
  is flaky or drops frames.
- Do not power an ESP32-S3 from USB-C and the Flipper 3V3 pin at the same time.
