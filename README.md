# flipboard

Flipper Zero perfboard with two Lonely Binary ESP32-S3 boards and two LoRa32 V3 boards.

## Hardware

The current wiring plan is `hardware/plan-lora-power/`. It keeps the ESP32-S3 boards turned so their USB-C ends face the Flipper, uses one USB-C power cable on ESP32-S3 A, powers ESP32-S3 B from A's 5V pin, and powers both LoRa boards from Flipper pin 1 (5 V).

Earlier revisions are kept for reference:

- `hardware/plan/`: original two ESP32-S3 plan
- `hardware/plan-lora/`: both LoRa32 V3 boards added
- `hardware/plan-lora-inverted/`: ESP32-S3 boards turned 180 degrees

`hardware/amazon-shopping-list.md` is the parts list.

## Firmware

`firmware/` is in progress. It will hold the Flipper app and the ESP32-S3 firmware. The pin map currently in `firmware/esp32_node/main/board_pins.h` still uses the earlier UART pins (A-to-B on GPIO17/18, LoRa on GPIO13/14). The current wiring plan uses A GPIO1/2 for the A-to-B link and GPIO6/7 for each LoRa UART, so the firmware still needs to be updated to match.
