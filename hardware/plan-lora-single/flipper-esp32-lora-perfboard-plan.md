# Flipper Zero + two ESP32-S3 + one LoRa32 V3 perfboard plan

Revision of `hardware/plan-lora-power/`. The perfboard now carries one Heltec-style LoRa32 V3 instead of two. Both Lonely Binary ESP32-S3 boards stay, turned 180°: USB-C ends down toward the Flipper, antenna ends up. The single LoRa board is laid horizontally so its OLED reads left to right. Nothing was purchased, and no Amazon order was touched.

## What changed

- One LoRa32 V3 instead of two. The second LoRa board and its socket are omitted.
- The remaining LoRa board is horizontal, USB-C on the left and antenna end on the right, matching Heltec's cover and dimension drawing.
- That LoRa board has a direct UART to both ESP32-S3 boards. A GPIO6 TX goes to LoRa GPIO5 RX, and LoRa GPIO4 TX goes to A GPIO7 RX. B GPIO6 TX goes to LoRa GPIO7 RX, and LoRa GPIO6 TX goes to B GPIO7 RX.
- LoRa GPIO6 is J3 pin 17 and LoRa GPIO7 is J3 pin 18. Those are header pins, not the CP2102 USB serial pins GPIO43 and GPIO44.
- A removable power jumper, JP1, joins the two 5 V nets. With JP1 on, Flipper pin 1 (5V) powers all three boards and no USB cable is used. With JP1 off, the USB-C cable into A powers A and B, and Flipper pin 1 powers only the LoRa board.
- The perfboard's long edge now goes on the Flipper. On the short edge the lowest holes are too far in for the right-angle header to reach. Every position has changed, so do not solder from earlier drawings or notes. Some earlier drawings also had the board turned the other way, with the letters running right to left; the same letters there mean different holes.
- The ground wire now uses A's right pin 22 and B's left pin 22, the GND pins that face the middle of the board. The other pin connections are unchanged.
- One 915 MHz antenna is mounted. The second 915 MHz antenna is not mounted.
- Firmware on each ESP32-S3 talks to the LoRa board on its own UART. The LoRa board runs a MeshCore wrapper, not stock Meshtastic or LoRaWAN.

## Board and placement

Use the 9 × 15 cm double-sided perfboard, Amazon B08WJBS4HK. It lies flat, in line with the Flipper, with its **long edge** on the Flipper's GPIO edge. The boards face the same way as the Flipper screen. It is 150 mm wide and 90 mm tall this way, 1.6 mm thick, on a 2.54 mm grid of 54 × 33 holes.

Look at the component side with the Flipper edge at the bottom. Pin 1 (5V) is on the left, and pin 18 (GND) is on the right. The Flipper's own printed labels confirm that with the screen facing you.

### How holes are named

- Letters name the 54 columns. Turn the board so the printed letters are upright. From the component side they run **left to right**: A to Z, A to Z again, then A and B. This plan writes them as "1st A" to "1st Z", "2nd A" to "2nd Z", "3rd A" and "3rd B". 1st A is the far left column and 3rd B is the far right.
- Numbers name the 33 rows, counted up from the Flipper edge. Row 1 is next to the Flipper. Count them; they may not match anything printed on the board.
- From the solder side, with the board turned over left to right, the letters run right to left.
- The bars along the two short edges are solid pads, not holes.

### Positions

| Part | Letters | Rows | Direction |
|---|---|---|---|
| ESP32-S3 A | 1st A and 1st J | 12 to 33 | USB-C down, antenna up |
| ESP32-S3 B | 2nd S and 3rd B | 12 to 33 | USB-C down, antenna up |
| LoRa32 V3 | 1st S (left end) to 2nd J (right end) | J3 on 25, J2 on 17 | USB-C left |
| Flipper pins 1 to 8 | 1st O to 1st V | 1 | pin 1 in 1st O |
| Flipper pins 9 to 18 | 2nd C to 2nd L | 1 | pin 18 in 2nd L |
| JP1 power jumper | 1st T and 1st U | 9 | pin 1 in 1st T |

Read from a photo of the board after the sockets were soldered, three strips are not exactly the length of their board. Find a leg by its letter and row, not by counting from the end of the strip:

- The lower LoRa strip is on row 17, not row 16 as first planned. It has a spare hole at its left end, in 1st R. LoRa pin 1 (GND) is in 1st S.
- The strip in 2nd S has two spare holes at the bottom, rows 11 and 10.
- The strip in 1st A ends at row 13, so ESP32-S3 A's left pin 22 (GND) has no socket. Nothing is wired to that pin.

A is at the left end and B at the right end. The LoRa board is between them, above the middle of the Flipper.

### Why the long edge

Row 1 is about 4.4 mm from the long edge. On the short edge the nearest holes are about 7.7 mm in, and the right-angle header does not reach far enough into the Flipper from there.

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

With JP1 off, the USB-C plug on A points down, to the left of the Flipper's sloping corner. By the drawing there is room for a straight plug, but check it with your cable. The LoRa USB-C faces left and is used only to flash that board.

## Antenna routing

All three antenna connectors go along the top edge, held by zip ties. The board has no slots for the ties, so enlarge these holes just enough, in rows 31 and 33:

| Antenna | Centre | Holes |
|---|---|---|
| 2.4 GHz for A | 1st N | 1st L and 1st P |
| 915 MHz for LoRa | 2nd A | 1st Y and 2nd C |
| 2.4 GHz for B | 2nd O | 2nd M and 2nd Q |

Tie each connector body down in two places. Dry-fit the connectors first, because their size has not been measured.

The LoRa antenna socket is on the right end of that board. Leave slack in the thin cables so the small sockets carry no weight. The 915 MHz antenna is much longer than the others. Unscrew it before carrying the assembly, because it levers on the Flipper header.

Do not power the LoRa board until its antenna is connected. The second 915 MHz antenna from the two-board set is not mounted.

## Power scheme

There are two 5 V nets, joined only by the removable jumper JP1:

- Flipper net: Flipper pin 1, JP1 pin 1, LoRa 5V (J2 pin 2).
- ESP32 net: A 5V, JP1 pin 2, B 5V (module left pin 21 on each).

| | JP1 on | JP1 off |
|---|---|---|
| ESP32-S3 A | Flipper pin 1 | USB-C cable into A |
| ESP32-S3 B | Flipper pin 1 | A's 5V pin, from the same cable |
| LoRa32 V3 | Flipper pin 1 | Flipper pin 1 |
| USB cable in A, B or LoRa | Never | A only |

**Take JP1 off before plugging USB into any board on the perfboard.** With JP1 on, a USB cable would tie a second supply to the Flipper's 5 V output.

On battery, pin 1 is off until 5V on GPIO is turned on in the Flipper's GPIO menu. With JP1 on, all three boards stay off until then. With JP1 off, only the LoRa board does.

With JP1 off, the LoRa board stays on the Flipper because A's 5V pin cannot feed it. Lonely Binary says USB-C feeds the 5 V rail through a Schottky, so the 5V pin reads about 4.6 V while USB is connected. Heltec's 5V pin minimum is 4.7 V.

Flipper pin 9 (3.3 V) stays unconnected. Do not connect a battery to the LoRa board.

To flash a board over USB, lift it out of its socket first.

### Current budget

| Source | Load | Estimate | Limit |
|---|---|---|---|
| Flipper pin 1, JP1 on | A, B and LoRa | about 910 mA if both ESP32s transmit Wi-Fi at full power while the LoRa board transmits | 1.2 A |
| Flipper pin 1, JP1 off | LoRa | about 230 mA typical at 22 dBm | 1.2 A |
| USB-C on A, JP1 off | A and B | about 680 mA at Wi-Fi transmit peaks | A charger rated 1 A or more is enough |

These are datasheet figures: about 340 mA for each ESP32-S3 at its Wi-Fi transmit peak, and about 230 mA for the LoRa board. They leave out regulator, LED, OLED and USB-serial overhead, and Bluetooth bursts from the LoRa board's own ESP32. Nothing here has been measured on the real board.

The normal firmware should stay well below the 910 mA case. Its Wi-Fi only listens, and the LoRa board tells both ESP32s to pause scanning before it transmits (`firmware/COORDINATION.md`). That pause lowers the load but does not guarantee it: the ESP32s stay awake and their Bluetooth keeps running, and it does not cover start-up.

The optional active Wi-Fi suite does transmit. Do not run it with JP1 on.

The earlier two-LoRa plan, `hardware/plan-lora-power/`, rejected powering everything from pin 1, because four boards came to about 1.14 A. One LoRa board fewer is what makes JP1 reasonable.

Plugging USB into the Flipper itself while JP1 is on has not been checked. That cable would then have to supply the Flipper, its charging, and all three boards.

## Signal wiring

Solder 22 AWG solid-core insulated wire point to point on the solder side. Wire by pin name.

| From | To | Status |
|---|---|---|
| Flipper GND pins 8, 11, and 18 | ESP32-S3 A GND, module right pin 22, and ESP32-S3 B GND, module left pin 22 | Different GND pins, same net |
| Flipper TX, pin 13 | ESP32-S3 A GPIO16, module left header pin 9 | Unchanged |
| ESP32-S3 A GPIO15, module left header pin 8 | Flipper RX, pin 14 | Unchanged |
| ESP32-S3 A GPIO1, module right header pin 4 | ESP32-S3 B GPIO18, module left header pin 11 | Unchanged |
| ESP32-S3 B GPIO17, module left header pin 10 | ESP32-S3 A GPIO2, module right header pin 5 | Unchanged |
| ESP32-S3 A GPIO6, module left header pin 6 | LoRa GPIO5, J3 pin 16 | Kept, A to LoRa |
| LoRa GPIO4, J3 pin 15 | ESP32-S3 A GPIO7, module left header pin 7 | Kept, LoRa to A |
| ESP32-S3 B GPIO6, module left header pin 6 | LoRa GPIO7, J3 pin 18 | Added, B to LoRa |
| LoRa GPIO6, J3 pin 17 | ESP32-S3 B GPIO7, module left header pin 7 | Added, LoRa to B |
| Ground bus | LoRa GND, J2 pin 1 | One LoRa ground |
| Flipper pin 1, 5V | JP1 pin 1 (1st T, row 9), then LoRa 5V, J2 pin 2 | Now passes through JP1 pin 1 |
| ESP32-S3 A 5V, module left pin 21 | JP1 pin 2 (1st U, row 9), then ESP32-S3 B 5V, module left pin 21 | Now passes through JP1 pin 2 |
| Flipper pin 9, 3V3 | Not connected | Unchanged |

The logical links:

- The Flipper UART reaches only ESP32-S3 A.
- A has a UART pair to B.
- A has a UART pair to the one LoRa board.
- B has its own UART pair to the same LoRa board.

A message from the Flipper to LoRa goes Flipper to A, then A to the LoRa board. A phone or computer on B's Bluetooth or USB sends text on B's own UART to the LoRa board. The MeshCore wrapper sends received LoRa text to both ESP32 boards. A forwards that text to the Flipper. B shows it on a phone or computer connected to B, and does not send a second copy to the Flipper.

The solder-side drawing shows what you see with the board turned over left to right, Flipper edge still at the bottom. From that side the letters run right to left. It lists the holes for every wire.

Where two insulated wires cross on that drawing, they do not join. Only the numbered dots and the G dots are solder joints. The ground wire is five separate pieces that hop from one GND leg to the next, so no wire has a joint in its middle.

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

1. Check that both header strips seat fully in the Flipper with their legs in row 1, and that pin 1 is on the left. Solder them with the Flipper unplugged from the board.
2. Solder header pins onto the LoRa board. Only J3 pins 15 to 18 and J2 pins 1 and 2 are needed. Add J3 pins 1, 2, 8 and 9 and J2 pins 8, 9, 17 and 18 to hold the board. Leave out any pins under the display ribbon, so none press on it.
3. Push the female headers onto each board's pins, set them in the holes, check that both rows line up, then solder the headers: four 22-pin strips for the ESP32-S3 boards and two 18-pin strips for the LoRa board.
4. Solder a 2-pin male header at JP1, 1st T and 1st U, row 9, on the component side.
5. Solder the signal, ground and power wires on the solder side.
6. Mount the antennas.
7. Flash each board over USB before seating it.
8. With no boards seated and JP1 off, do the checks below.
9. Seat the boards and connect the three antennas.

First power-on, JP1 off: plug the board into the Flipper, turn on 5V on GPIO, and plug USB-C into A. Check that all three boards run.

Then JP1 on: turn off 5V on GPIO, unplug USB-C from A, fit JP1, and turn 5V on GPIO back on. Measure the 5 V at the LoRa board while it transmits. It should stay above 4.7 V. If it drops lower, if any board restarts, or if the Flipper turns 5V on GPIO off, go back to JP1 off.

## Checks before power-on

- Continuity from Flipper GND pins 8, 11, and 18 to a GND pin on each ESP32-S3 socket and on the LoRa socket.
- Continuity on the Flipper UART wires, the A-to-B wires, and the four LoRa UART wires, and no continuity between neighboring pads.
- Continuity from ESP32-S3 A 5V to JP1 pin 2 and to ESP32-S3 B 5V.
- Continuity from Flipper pin 1 to JP1 pin 1 and to the LoRa 5V pin, J2 pin 2.
- JP1 off: no continuity from Flipper pin 1 to A 5V. JP1 on: continuity.
- No continuity from either 5 V net to ground.
- No continuity from either 5 V net to any 3V3 pin, and none from Flipper pin 9 to any board pin.
- Continuity from B GPIO6 to LoRa GPIO7, J3 pin 18, and from LoRa GPIO6, J3 pin 17, to B GPIO7.
- Each ESP32 USB-C end faces the Flipper. The LoRa USB-C faces left, and the LoRa antenna end faces right.

## Parts

JP1 needs a 2-pin 2.54 mm male header, which can be cut from a spare header strip, and a matching jumper cap rated for at least 2 A. The jumper cap is not on `hardware/amazon-shopping-list.md`.

One of the two LoRa32 V3 boards and one of the two 915 MHz antennas are unused by this board. They can stay as spares.

## Drawings

- schematic.png: electrical schematic, including JP1
- layout-top.png: placement from the front, with the Flipper attached
- layout-solder.png: wiring from the solder side, with the hole for every wire end
- draw_schematic.py and draw_layout.py: scripts that draw them
- plan.html: this plan with the three drawings
- flipper-esp32-lora-perfboard-plan.pdf: printable copy of plan.html
