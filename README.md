# flipboard

Flipper Zero perfboard with two Lonely Binary ESP32-S3 boards and one LoRa32 V3 board.

## Hardware

The current wiring plan is `hardware/plan-lora-single/`. The long edge of the 9 × 15 cm perfboard plugs into the Flipper. It keeps the ESP32-S3 boards turned so their USB-C ends face the Flipper, and has a removable power jumper, JP1. With JP1 on, Flipper pin 1 (5 V) powers all three boards with no USB cable. With JP1 off, a USB-C cable into ESP32-S3 A powers A and B, and Flipper pin 1 powers only the LoRa board. Take JP1 off before plugging USB into any board on the perfboard. The LoRa board is laid horizontally, USB-C on the left, so its OLED reads left to right, and it is wired to both ESP32-S3 boards: A GPIO6/GPIO7 to LoRa GPIO5/GPIO4, and B GPIO6/GPIO7 to LoRa GPIO7/GPIO6. One 915 MHz antenna is mounted.

Earlier revisions are kept for reference:

- `hardware/BENCH.md`: temporary DuPont-jumper rig to run test firmware (Flipper + two ESP32-S3, no LoRa/perfboard) before soldering
- `hardware/plan/`: original two ESP32-S3 plan
- `hardware/plan-lora/`: both LoRa32 V3 boards added
- `hardware/plan-lora-inverted/`: ESP32-S3 boards turned 180 degrees
- `hardware/plan-lora-power/`: one USB-C power cable on ESP32-S3 A, two LoRa32 V3 boards

`hardware/amazon-shopping-list.md` is the parts list.

## Firmware

`firmware/` holds the Flipper app and the ESP32-S3 firmware. See `firmware/DESIGN.md`.

Pin map used by the firmware, matching `hardware/plan-lora-single/`:

- Flipper TX pin 13 to ESP32-S3 A GPIO16, and A GPIO15 to Flipper RX pin 14
- A GPIO1 TX to B GPIO18, and B GPIO17 TX to A GPIO2
- ESP32-S3 A GPIO6 TX to the one LoRa board GPIO5, and LoRa GPIO4 to A GPIO7. ESP32-S3 B GPIO6 TX to LoRa GPIO7, and LoRa GPIO6 to B GPIO7.

There is one LoRa node, running the MeshCore wrapper. The official MeshCore phone app connects to it over Bluetooth, while the Flipper and ESP32 boards share its public channel over the wired links; see `firmware/lora_wrapper/MESHCORE-BLE.md`. That build compiles but has not been run on a board yet. Both ESP32-S3 boards start a LoRa UART. Text from B, over Bluetooth or USB, goes to the LoRa board on B's own link. Received LoRa text is sent by the wrapper to both ESP32 boards. A forwards it to the Flipper. B shows it locally and does not send a second copy to the Flipper. The `/lora a|b` selector is removed. The Flipper app has one "Text via LoRa" item and one set of LoRa modes.

The base 2.4 GHz firmware is passive Wi-Fi and Bluetooth scanning only. On top of the
survey it adds a **passive tracker / locator**: discover nearby APs, client stations or
BLE devices, pick one, and let both ESP32 boards guide you toward it with a live RSSI
meter, peak-hold, warmer/colder and an A-vs-B antenna "lean" hint — all receive-only, no
transmitting. See `TRACKER.md`.

An optional **active suite** (deauth / beacon / probe / PMKID), adapted from ESP32
Marauder (MIT), can be built in and driven by a separate Flipper app — it is compiled out
by default (`CONFIG_ENABLE_WIFI_ATTACK`); see `MARAUDER.md`. Use the active features only
on networks you own or are authorized to test.

Built images are in `firmware/artifacts/`:

- `lora_rf_suite.fap`: copy to `SD:/apps/GPIO/lora_rf_suite.fap` (passive survey + tracker/locator + LoRa)
- `marauder_rf.fap`: copy to `SD:/apps/GPIO/marauder_rf.fap` (active 2.4 GHz suite; see `MARAUDER.md`)
- `esp32_a_merged.bin` and `esp32_b_merged.bin`: first flash over USB-C at offset `0x0`
- `lora_wrapper_meshcore_merged.bin`: flash the LoRa32 V3 over its USB-C at offset `0x0`; follow `firmware/lora_wrapper/BRINGUP.md`. Contains MeshCore (MIT, `lora_wrapper_meshcore.LICENSE`)
- `esp32_a.bin` and `esp32_b.bin`: later updates from the Flipper app over UART, after that first USB flash

The Flipper cannot flash a blank ESP32-S3, and it cannot flash the LoRa boards, because reset, boot, and the ROM serial pins are not wired to it.
