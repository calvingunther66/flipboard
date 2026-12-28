# flipboard

Flipper Zero perfboard with two Lonely Binary ESP32-S3 boards and one LoRa32 V3 board.

## Hardware

The current wiring plan is `hardware/plan-lora-single/`. It keeps the ESP32-S3 boards turned so their USB-C ends face the Flipper, uses one USB-C power cable on ESP32-S3 A, powers ESP32-S3 B from A's 5V pin, and powers the one LoRa board from Flipper pin 1 (5 V). The LoRa board is laid horizontally, USB-C on the left, so its OLED reads left to right, and it is wired only to ESP32-S3 A (A GPIO6/GPIO7). ESP32-S3 B GPIO6 and GPIO7 are not wired. One 915 MHz antenna is mounted.

Earlier revisions are kept for reference:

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
- ESP32-S3 A GPIO6 TX to the one LoRa board GPIO5, and LoRa GPIO4 to A GPIO7. B GPIO6 and GPIO7 are unused.

There is one LoRa node. ESP32-S3 B does not start a LoRa UART. Text or a mode change from B, over Bluetooth or USB, is forwarded to A, and A sends it to the LoRa board. Frames addressed to the old `NODE_LORA_B` ID are delivered to the LoRa board on A. Received LoRa text goes to the Flipper and to a phone or computer connected to A or to B. The `/lora a|b` selector is removed. The Flipper app has one "Text via LoRa" item and one set of LoRa modes.

The base 2.4 GHz firmware is passive Wi-Fi and Bluetooth scanning only. An optional
**active suite** (deauth / beacon / probe / PMKID), adapted from ESP32 Marauder (MIT),
can be built in and driven by a separate Flipper app — see `MARAUDER.md`. Use the active
features only on networks you own or are authorized to test.

Built images are in `firmware/artifacts/`:

- `lora_rf_suite.fap`: copy to `SD:/apps/GPIO/lora_rf_suite.fap` (passive survey + LoRa)
- `marauder_rf.fap`: copy to `SD:/apps/GPIO/marauder_rf.fap` (active 2.4 GHz suite; see `MARAUDER.md`)
- `esp32_a_merged.bin` and `esp32_b_merged.bin`: first flash over USB-C at offset `0x0`
- `esp32_a.bin` and `esp32_b.bin`: later updates from the Flipper app over UART, after that first USB flash

The Flipper cannot flash a blank ESP32-S3, and it cannot flash the LoRa boards, because reset, boot, and the ROM serial pins are not wired to it.
