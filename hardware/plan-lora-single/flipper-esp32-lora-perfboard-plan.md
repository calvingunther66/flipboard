# Flipper Zero + two ESP32-S3 + one LoRa32 V3 perfboard plan

Revision of the one-USB-C power plan in `hardware/plan-lora-power/`. The perfboard now carries one Heltec-style LoRa32 V3 instead of two. Both Lonely Binary ESP32-S3 boards stay, turned 180°: USB-C ends down toward the Flipper, antenna ends up. The single LoRa board is laid horizontally so its OLED reads left to right. Nothing was purchased, and no Amazon order was touched.

## What changed

- One LoRa32 V3 instead of two. The second LoRa board and its socket are omitted.
- The remaining LoRa board is horizontal, USB-C on the left and antenna end on the right, matching Heltec's cover and dimension drawing.
- That LoRa board has a direct UART to both ESP32-S3 boards. A GPIO6 TX goes to LoRa GPIO5 RX, and LoRa GPIO4 TX goes to A GPIO7 RX. B GPIO6 TX goes to LoRa GPIO7 RX, and LoRa GPIO6 TX goes to B GPIO7 RX.
- LoRa GPIO6 is J3 pin 17 and LoRa GPIO7 is J3 pin 18. Those are header pins, not the CP2102 USB serial pins GPIO43 and GPIO44.
- Flipper pin 1 (5V) powers only the one LoRa 5V pin. It no longer feeds a second LoRa board.
- ESP32-S3 A still powers ESP32-S3 B from A's 5V pin. The one USB-C power cable still plugs into A.
- One 915 MHz antenna is mounted. The second 915 MHz antenna is not mounted.
- Firmware on each ESP32-S3 talks to the LoRa board on its own UART. The LoRa board runs a MeshCore wrapper, not stock Meshtastic or LoRaWAN.

## Board and placement

Use the 9 × 15 cm double-sided perfboard, Amazon B08WJBS4HK. Stand it upright on the Flipper: 90 mm wide and 150 mm tall. The holes are on a 2.54 mm grid. The board is 1.6 mm thick.

Look at the component side with the Flipper edge at the bottom. Pin 1 (5V) is on the left, and pin 18 (GND) is on the right.

ESP32 footprints are unchanged.

- Header row: about 5 mm up from the bottom.
- ESP32 USB-C ends: 24 mm up. ESP32 antenna ends: 86.7 mm up.
- ESP32-S3 A left edge: 7 mm. ESP32-S3 B left edge: 57.6 mm.
- Below each ESP32 USB-C end: 24 mm to the bottom edge, about 19 mm to the Flipper header row.

The space above the ESP32 antenna ends is about 63 mm tall and 90 mm wide. One LoRa32 V3 is 50.2 mm long and 25.5 mm wide, so it fits there horizontally. Two horizontal LoRa boards would not fit side by side, and stacking them is unnecessary now that there is only one.

One LoRa board, horizontal:

- Left edge, USB-C: 19.9 mm from the left edge of the perfboard.
- Right edge, antenna/IPEX: 70.1 mm.
- Bottom edge: 104 mm up. Top edge: 129.5 mm up.
- Gap from the ESP32 antenna ends to the LoRa bottom edge: about 17 mm.
- Space from the LoRa top edge to the perfboard top edge: about 20 mm.

### OLED orientation

Heltec's cover, `hardware/plan-lora/refs/desc-01.png`, shows the WiFi LoRa 32 V3 horizontal, USB-C on the left, OLED toward the right, and the V3 marking upright. The dimension drawing, `hardware/plan-lora/refs/dim-crop.png`, uses the same horizontal view with USB-C on the left and the antenna connector on the right. The OLED glass in the cover photo is dark, so the reading direction is taken from that horizontal presentation and the upright V3 marking, not from readable text on the glass.

Mounted this way, the OLED reads left to right. The previous plan stood both LoRa boards upright, USB-C at the top, which put that text sideways. Meshtastic can rotate the display 180°, not 90°, so turning the board is the fix.

### Pin rows after the turn

The previous mount was USB-C up, J2 on the viewer's left, J3 on the viewer's right, pin 1 at the USB-C end.

A 90° counter-clockwise turn from USB-C up puts USB-C on the left.

- J3 moves to the top row.
- J2 moves to the bottom row.
- Pin 1 of each row stays at the USB-C end, now the left end.
- LoRa GPIO5 is J3 pin 16 and GPIO4 is J3 pin 15, on the top row toward the right.
- LoRa GPIO6 is J3 pin 17 and GPIO7 is J3 pin 18, the next two pins on that same top row.
- LoRa 5V is J2 pin 2 and LoRa GND is J2 pin 1, on the bottom row toward the left.

The one USB-C plug on A points down toward the Flipper. Bend that cable aside before it reaches the Flipper. The LoRa USB-C faces left and is used only to flash that board.

## Antenna routing

The two 2.4 GHz SMA bulkheads stay at the top corners. Each ESP32 U.FL cable still leaves its antenna end toward the outer edge and runs up that edge.

One 915 MHz antenna is mounted inboard on the top edge, at about 58 mm from the left. The LoRa IPEX is on the right end of the horizontal board. Its coax leaves that end to the right, to about 76 mm, turns up to about 140 mm, runs left to the 915 MHz mount, and goes up to the mount. That path stays clear of the 2.4 GHz coax on the right edge, which runs at about 86.6 mm.

Do not transmit on the LoRa board until its antenna is connected. The second 915 MHz antenna from the two-board set is not mounted.

## Power scheme

The one USB-C power cable plugs into ESP32-S3 A. That cable powers A.

| Board | Power source |
|---|---|
| ESP32-S3 A | Its own USB-C cable, the only USB-C power cable |
| ESP32-S3 B | ESP32-S3 A 5V pin, module left pin 21, wired to B 5V pin, module left pin 21 |
| LoRa32 V3 | Flipper pin 1 (5V) to LoRa 5V, J2 pin 2 |

Do not feed the LoRa board from A's 5V pin. Lonely Binary says USB-C feeds the 5 V rail through a Schottky, so the 5V pin reads about 4.6 V while USB is connected. Heltec's 5V pin minimum is 4.7 V. About 4.6 V is below that minimum.

Do not plug the one USB-C cable into the Flipper for this plan. Pin 1 can be supplied from Flipper USB, but the earlier power revision already kept the cable on A so the Flipper pin does not have to supply the ESP32 boards.

Flipper pin 9 (3.3 V) stays unconnected.

### Current budget

| Source | Load | Estimate | Limit |
|---|---|---|---|
| USB-C on ESP32-S3 A | A plus B | about 680 mA at Wi-Fi transmit peaks, plus overhead | A charger rated 1 A or more is enough |
| Flipper pin 1, 5 V | one LoRa board | about 230 mA typical at 22 dBm | 1.2 A |
| Flipper pin 9, 3.3 V | none | 0 | unused |

On battery, pin 1 is off until 5V on GPIO is turned on. Until then the LoRa board stays off. A and B can still run from the USB cable on A.

Do not power a board from USB and from an external supply at the same time. Before flashing B or the LoRa board over USB, disconnect that board's 5 V feed. Do not connect a battery to the LoRa board.

## Signal wiring

Solder 22 AWG solid-core insulated wire point to point on the solder side. Wire by pin name.

| From | To | Status |
|---|---|---|
| Flipper GND pins 8, 11, and 18 | ESP32-S3 A GND and ESP32-S3 B GND | Unchanged |
| Flipper TX, pin 13 | ESP32-S3 A GPIO16, module left header pin 9 | Unchanged |
| ESP32-S3 A GPIO15, module left header pin 8 | Flipper RX, pin 14 | Unchanged |
| ESP32-S3 A GPIO1, module right header pin 4 | ESP32-S3 B GPIO18, module left header pin 11 | Unchanged |
| ESP32-S3 B GPIO17, module left header pin 10 | ESP32-S3 A GPIO2, module right header pin 5 | Unchanged |
| ESP32-S3 A GPIO6, module left header pin 6 | LoRa GPIO5, J3 pin 16 | Kept, A to LoRa |
| LoRa GPIO4, J3 pin 15 | ESP32-S3 A GPIO7, module left header pin 7 | Kept, LoRa to A |
| ESP32-S3 B GPIO6, module left header pin 6 | LoRa GPIO7, J3 pin 18 | Added, B to LoRa |
| LoRa GPIO6, J3 pin 17 | ESP32-S3 B GPIO7, module left header pin 7 | Added, LoRa to B |
| Ground bus | LoRa GND, J2 pin 1 | One LoRa ground |
| Flipper pin 1, 5V | LoRa 5V, J2 pin 2 | One LoRa power wire |
| ESP32-S3 A 5V, module left pin 21 | ESP32-S3 B 5V, module left pin 21 | Unchanged |
| Flipper pin 9, 3V3 | Not connected | Unchanged |

The logical links:

- The Flipper UART reaches only ESP32-S3 A.
- A has a UART pair to B.
- A has a UART pair to the one LoRa board.
- B has its own UART pair to the same LoRa board.

A message from the Flipper to LoRa goes Flipper to A, then A to the LoRa board. A phone or computer on B's Bluetooth or USB sends text on B's own UART to the LoRa board. The MeshCore wrapper sends received LoRa text to both ESP32 boards. A forwards that text to the Flipper. B shows it on a phone or computer connected to B, and does not send a second copy to the Flipper.

On the solder side, match wires by pin name. The solder-side drawing is drawn as if looking through the board from the component side, so left and right match the component-side layout. If you flip the board over to solder, left and right swap.

Where two insulated wires cross on the solder-side drawing, they do not join. A colored dot is a solder joint.

Leave unconnected: Flipper pin 9 (3V3), ESP32 3V3, TX, RX, GPIO13, GPIO14, GPIO35, GPIO36, and GPIO37, A's unused GPIO17 and GPIO18, and LoRa 3V3, Ve, GPIO43, and GPIO44.

## Firmware

Both ESP32 boards open a LoRa UART on GPIO6 TX and GPIO7 RX.

- The LoRa board runs the MeshCore wrapper in `firmware/lora_wrapper/`. It speaks the board framing on LoRa GPIO5/GPIO4 to A and on LoRa GPIO7/GPIO6 to B.
- ESP32-S3 B starts its LoRa UART and sends text to the wrapper directly.
- Text typed on B goes to the LoRa board on B's own link, not through A.
- Before the SX1262 transmits, the wrapper sends a hold to both ESP32 boards. See `firmware/COORDINATION.md`.
- Frames addressed to the old LoRa B node ID are delivered to the LoRa board on A, so an older sender does not disappear into B.
- The Flipper app has one "Text via LoRa" item and one set of mode choices.
- The 2.4 GHz feature stays passive scan and survey only.

## Build steps

1. Set the Flipper header spacing as before: plug the 8-pin and 10-pin right-angle headers into the Flipper, press the perfboard onto the free legs, check that pin 1 is on the left, and solder. Unplug before soldering anything else.
2. Solder the four 22-pin female header strips for the ESP32-S3 boards, in the same positions. Seat the ESP32 boards turned 180°, USB-C toward the Flipper.
3. Solder two 18-pin female header strips for the one LoRa board, horizontal, above the ESP32 sockets. The rows are 22.86 mm apart, one above the other. Check the row spacing against the LoRa board before soldering.
4. If the LoRa board arrives with unsoldered header pins, solder the included 2.54 mm pins onto it.
5. Solder the signal, ground, and power wires on the solder side, matching pin names.
6. Zip-tie the antenna mounts. Mount one 915 MHz antenna.
7. Seat the three boards. Plug the perfboard into the Flipper. Connect the three antennas before powering the LoRa transmitter.
8. Plug the one USB-C power cable into ESP32-S3 A, and bend it aside before it reaches the Flipper.
9. If the Flipper is on battery, turn on 5V on GPIO so pin 1 powers the LoRa board.

## Checks before power-on

- Continuity from Flipper GND pins 8, 11, and 18 to a GND pin on each ESP32-S3 and on the LoRa board.
- Continuity on the Flipper UART wires, the A-to-B wires, and the four LoRa UART wires, and no continuity between neighboring pads.
- Continuity from ESP32-S3 A 5V to ESP32-S3 B 5V.
- Continuity from Flipper pin 1 to the LoRa 5V pin, J2 pin 2.
- No continuity from Flipper pin 1 to any 3V3 pin, and no continuity from Flipper pin 9 to any board pin.
- No continuity from A 5V to Flipper pin 1. Those are separate supplies.
- Continuity from B GPIO6 to LoRa GPIO7, J3 pin 18, and from LoRa GPIO6, J3 pin 17, to B GPIO7.
- Each ESP32 USB-C end faces the Flipper. The LoRa USB-C faces left, and the LoRa antenna end faces right.
- Antennas are connected, and coax is clear of the USB plug on A.

## Parts

No new part is required. One of the two LoRa32 V3 boards and one of the two 915 MHz antennas are unused by this board. They can stay as spares.

## Drawings

- schematic.png: electrical schematic, one LoRa board wired to ESP32-S3 A and ESP32-S3 B
- layout-top.png: component-side placement, horizontal LoRa board, OLED reading left to right
- layout-solder.png: solder-side signal and power wires
- side-view.png: side view from the left edge, LoRa USB-C end facing the viewer
- plan.html: this plan with the four drawings
- flipper-esp32-lora-perfboard-plan.pdf: printable copy of plan.html
