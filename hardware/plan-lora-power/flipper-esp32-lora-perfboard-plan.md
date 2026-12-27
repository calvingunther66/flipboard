# Flipper Zero + two ESP32-S3 + two LoRa32 V3 perfboard plan, one USB-C power cable

Revision of the inverted LoRa perfboard plan. The two Lonely Binary ESP32-S3 boards stay turned 180°: USB-C ends down toward the Flipper, antenna ends up. The LoRa32 V3 boards stay USB-C up, antenna ends down. This revision changes power and shortens signal wires. Nothing was purchased, and no Amazon order was touched.

## What changed

- At most one USB-C power cable. It plugs into ESP32-S3 A, not into the Flipper.
- ESP32-S3 A powers ESP32-S3 B from A's 5V pin to B's 5V pin.
- Flipper pin 1 (5V) powers both LoRa32 V3 boards through their 5V pins.
- Flipper pin 9 (3.3 V) stays unconnected.
- LoRa UART on each ESP32-S3 moves from GPIO13/GPIO14, which sit near the bottom after the inversion, to GPIO6/GPIO7, which sit near the antenna end.
- The A-to-B UART moves on ESP32-S3 A from GPIO17/GPIO18, on A's outer left, to GPIO1/GPIO2, on A's side facing B. B stays on GPIO17/GPIO18.
- The Flipper link is unchanged: Flipper TX pin 13 to ESP32-S3 A GPIO16, and A GPIO15 to Flipper RX pin 14. Shared ground stays.
- The logical links stay a tree. The Flipper still talks only to A.

## Board and placement

Use the 9 × 15 cm double-sided perfboard, Amazon B08WJBS4HK. Stand it upright on the Flipper: 90 mm wide and 150 mm tall. The holes are on a 2.54 mm grid. The board is 1.6 mm thick.

Look at the component side with the Flipper edge at the bottom. Pin 1 (5V) is on the left, and pin 18 (GND) is on the right.

Footprints are unchanged from the inverted plan.

- Header row: about 5 mm up from the bottom.
- ESP32 USB-C ends: 24 mm up. ESP32 antenna ends: 86.7 mm up.
- ESP32-S3 A left edge: 7 mm. ESP32-S3 B left edge: 57.6 mm.
- LoRa antenna ends: 95 mm up. LoRa USB-C ends: 145.2 mm up.
- LoRa A left edge: 7 mm. LoRa B left edge: 57.5 mm.
- Gap between an ESP32 antenna end and the LoRa antenna end above it: about 8 mm.
- Below each ESP32 USB-C end: 24 mm to the bottom edge, about 19 mm to the Flipper header row.

After the 180° turn, pin 1 of each ESP32 row is at the top antenna end. The module left header is on the viewer's left. LoRa boards stay USB-C up, so J2 is on the viewer's left and J3 is on the viewer's right.

The one USB-C plug on A points down toward the Flipper. Bend that cable aside before it reaches the Flipper. A right-angle USB-C cable is easier there, but it is not required and is not added to the shopping list.

Antenna mounts stay as in the inverted plan. The two 2.4 GHz SMA bulkheads stay at the top corners. The two 915 MHz antennas stay inboard on the top edge. Each ESP32 U.FL cable leaves the 8 mm gap toward the outer edge. Each LoRa coax leaves that gap toward the center. Do not transmit on a LoRa board until its antenna is connected.

## Power scheme

The one USB-C power cable plugs into ESP32-S3 A. That cable powers A.

| Board | Power source |
|---|---|
| ESP32-S3 A | Its own USB-C cable, the only USB-C power cable |
| ESP32-S3 B | ESP32-S3 A 5V pin, module left pin 21, wired to B 5V pin, module left pin 21 |
| LoRa32 V3 A | Flipper pin 1 (5V) to LoRa A 5V, J2 pin 2 |
| LoRa32 V3 B | Flipper pin 1 (5V) to LoRa B 5V, J2 pin 2 |

A is the board the Flipper talks to directly, so A is the one that gets the USB-C cable. If the cable were on B instead, A would depend on B or on the Flipper, and a missing Flipper 5 V would drop the only board the Flipper can reach.

### Why not plug that USB-C cable into the Flipper

Plugging the one USB-C cable into the Flipper's own USB-C port does power pin 1. Flipper GPIO documentation says pin 1 can be supplied by the built-in battery or a USB cable, and that when the Flipper is connected to USB, pin 1 is supplied directly from USB. The same page says never to exceed 1.2 A on pin 1. Source: https://docs.flipper.net/zero/gpio-and-modules

That does not make it a safe supply for all four boards.

- If the only USB-C cable is in the Flipper, none of the four boards has its own USB power. All four would have to come from pin 1.
- ESP32-S3 Wi-Fi transmit peak is about 340 mA. Two of those are about 680 mA.
- Heltec WiFi LoRa 32 V3 LoRa transmit typical is about 230 mA at 22 dBm, USB powered. Two of those are about 460 mA.
- All four together are about 1.14 A before extra board overhead. That is only about 60 mA under the 1.2 A pin limit, about 5 percent. That is not enough margin.
- Flipper tech specs list USB maximum charging current as 1 A. Source: https://docs.flipper.net/zero/development/hardware/tech-specs. The Flipper itself also draws current: up to about 30 mA in active mode with the backlight, and up to about 400 mA with an active transceiver. Source: https://docs.flipper.net/zero/basics/power. If the USB input is in the neighborhood of that 1 A charging figure, four boards at about 1.14 A plus the Flipper's own draw do not fit.
- The power page also says consumption can reach 2 A with an active transceiver and a connected external module. That sentence describes a possible device load. It does not raise the 1.2 A limit on pin 1.

So Flipper USB power can run the Flipper and can supply pin 1, but it cannot safely run all four boards. The one USB-C cable stays on ESP32-S3 A.

### Why this split, and not the other splits

Feeding B and both LoRa boards from Flipper pin 1 would put about 340 + 460 = 800 mA on pin 1, plus overhead. That is under 1.2 A, with roughly 400 mA of margin before overhead. It can work, but it is the heavier Flipper load, and in this build the Flipper is on its battery, because the one USB cable is on A. On battery, pin 1 is supplied by the Flipper's boost from the battery, and it is off until 5V on GPIO is turned on.

Feeding the LoRa boards from the USB-powered ESP32's 5V pin is worse. Lonely Binary says USB-C feeds the 5 V rail through a Schottky, so the 5V pin reads about 4.6 V while USB is connected. Source: https://learn.lonelybinary.com/boards/esp32-s3/powering-the-board. Heltec's 5V pin minimum is 4.7 V, and that pin is specified for a supply of at least 500 mA. Source: Heltec WiFi LoRa 32 V3 description, table 3.2. About 4.6 V is below that 4.7 V minimum, so the LoRa boards should not be fed from A's 5V pin.

Feeding all three remaining boards from A's 5V pin would also put about 800 mA extra through A's Schottky, and the one USB cable would carry all four boards, about 1.14 A. That is worse than splitting the load.

The chosen split is better for three reasons:

- The LoRa boards get Flipper pin 1, which is a 5 V output, not the 4.6 V rail behind A's Schottky.
- Flipper pin 1 carries only the two LoRa boards, about 460 mA typical while both transmit, instead of about 800 mA.
- B can run from about 4.6 V. Its AMS1117-3.3 needs its input to stay above 3.3 V plus dropout. Lonely Binary says that dropout is around 0.6 V at idle and a little over 1 V near an amp. At a few hundred milliamps, 4.6 V is enough.

### Current budget

| Source | Load | Estimate | Limit | Margin |
|---|---|---|---|---|
| USB-C on ESP32-S3 A | A plus B | about 680 mA at Wi-Fi transmit peaks, plus regulator and USB-serial overhead | Depends on the USB source. A charger rated 1 A or more is enough. A 500 mA port is tight. | About 300 mA on a 1 A source, before overhead |
| Flipper pin 1, 5 V | LoRa A plus LoRa B | about 460 mA typical if both transmit at 22 dBm | 1.2 A | About 740 mA |
| Flipper pin 9, 3.3 V | none | 0 | 1.2 A, and interrupted during firmware updates and microSD mounts | unused |

Heltec says the USB-C supply and the 5V pin should be able to supply at least 500 mA. That is a supply rating, not the typical draw. Even if each LoRa board is budgeted at 500 mA, two boards are 1.0 A, still under 1.2 A, with about 200 mA margin.

### Battery versus USB on the Flipper

The one USB-C cable is on A, so the Flipper is normally on its battery.

- On battery, pin 1 is not enabled by default. Turn it on in Main Menu, GPIO, 5V on GPIO, ON. Until that is on, both LoRa boards stay off. A and B can still run from the USB cable on A.
- On battery, pin 1 is supplied from the battery through the Flipper, and the maximum load is still 1.2 A. The two LoRa boards at about 460 mA are inside that.
- If a USB cable is later plugged into the Flipper as well, that is a second USB cable, which this plan does not use. Pin 1 would then be supplied from that USB. Do not do that as part of this plan.
- Pin 9 stays unused. It is 3.3 V, it is interrupted during firmware updates and when the microSD card is mounted, and it is the wrong pin for a board that should be fed at its 5V pin. Never connect Flipper 5 V to a 3V3 pin.

### Flashing

Programming over USB is separate from leaving a power cable plugged in.

- ESP32-S3 A can be flashed over the same USB-C cable that powers it.
- ESP32-S3 B and both LoRa boards still need USB only to flash. They do not need a USB cable left plugged in for power.
- Before flashing B or a LoRa board over USB, disconnect that board's 5 V feed. Do not power a board from USB and from an external supply at the same time. Lonely Binary says a USB cable left plugged in while the 5V pin is fed is tolerated by the Schottky, unless the back solder pad is bridged, and that it is not a habit worth having. Heltec says that except when USB or the 5V pin is connected separately, a lithium battery can be connected to charge it, and in other cases only a single power supply can be connected.
- Do not connect a battery to a LoRa board for this build.

## Signal wiring

Solder 22 AWG solid-core insulated wire point to point on the solder side. Wire by pin name.

| From | To | Status |
|---|---|---|
| Flipper GND pins 8, 11, and 18 | ESP32-S3 A GND and ESP32-S3 B GND | Unchanged |
| Flipper TX, pin 13 | ESP32-S3 A GPIO16, module left header pin 9 | Unchanged |
| ESP32-S3 A GPIO15, module left header pin 8 | Flipper RX, pin 14 | Unchanged |
| ESP32-S3 A GPIO1, module right header pin 4 | ESP32-S3 B GPIO18, module left header pin 11 | Changed on A. A's right header faces B. |
| ESP32-S3 B GPIO17, module left header pin 10 | ESP32-S3 A GPIO2, module right header pin 5 | Changed on A. B stays GPIO17. |
| ESP32-S3 A GPIO6, module left header pin 6 | LoRa A GPIO5, J3 pin 16 | Changed. GPIO6 is near the antenna end. |
| LoRa A GPIO4, J3 pin 15 | ESP32-S3 A GPIO7, module left header pin 7 | Changed. GPIO7 is near the antenna end. |
| ESP32-S3 B GPIO6, module left header pin 6 | LoRa B GPIO5, J3 pin 16 | Changed. |
| LoRa B GPIO4, J3 pin 15 | ESP32-S3 B GPIO7, module left header pin 7 | Changed. |
| Ground bus | LoRa A GND, J2 pin 1, and LoRa B GND, J3 pin 1 | Unchanged |
| Flipper pin 1, 5V | LoRa A 5V, J2 pin 2, and LoRa B 5V, J2 pin 2 | New power wire |
| ESP32-S3 A 5V, module left pin 21 | ESP32-S3 B 5V, module left pin 21 | New power wire |
| Flipper pin 9, 3V3 | Not connected | Unchanged |

GPIO6 and GPIO7 are free, and they are not ESP32-S3 strapping pins. The strapping pins are GPIO0, GPIO3, GPIO45, and GPIO46. GPIO1 and GPIO2 are also free on A, and they are not strapping pins. GPIO13, GPIO14, and A's old GPIO17 and GPIO18 are now unused.

Firmware must set ESP32 GPIO6 as UART TX and GPIO7 as UART RX for its LoRa board, and set LoRa GPIO5 as UART RX and GPIO4 as UART TX. Firmware on ESP32-S3 A must use GPIO16 as UART TX and GPIO15 as UART RX for the Flipper, and GPIO1 as TX and GPIO2 as RX for the link to ESP32-S3 B. ESP32-S3 B still uses GPIO17 as TX and GPIO18 as RX for the link to A.

The logical tree is unchanged:

- The Flipper UART reaches only ESP32-S3 A.
- A has a UART pair to B.
- A has a UART pair to LoRa A.
- B has a UART pair to LoRa B.

A message from the Flipper to LoRa B still goes Flipper to A, then to B, then to LoRa B. A direct wire from A to LoRa B would need a third UART on A. ESP32-S3 UART0 is the USB serial console, so that change is not clearly better. The four boards are not one daisy chain, and the wires do not forward by themselves. Forwarding is firmware.

On the solder side, match wires by pin name. The solder-side drawing is drawn as if looking through the board from the component side, so left and right match the component-side layout. If you flip the board over to solder, left and right swap.

Where two insulated wires cross on the solder-side drawing, they do not join. A colored dot is a solder joint. The red Flipper 5 V wire runs up the center gap and crosses the A-to-B wires and the A 5 V wire. Those crossings are insulated and are not joints.

Leave unconnected: Flipper pin 9 (3V3), ESP32 3V3, TX, RX, GPIO13, GPIO14, GPIO35, GPIO36, and GPIO37, A's unused GPIO17 and GPIO18, and LoRa 3V3, Ve, GPIO43, and GPIO44.

## Build steps

1. Set the Flipper header spacing as before: plug the 8-pin and 10-pin right-angle headers into the Flipper, press the perfboard onto the free legs, check that pin 1 is on the left, and solder. Unplug before soldering anything else.
2. Solder the four 22-pin female header strips for the ESP32-S3 boards, in the same positions. Seat the ESP32 boards turned 180°, USB-C toward the Flipper.
3. Solder four 18-pin female header strips for the LoRa boards, above the ESP32 sockets. Check the row spacing against the LoRa board before soldering.
4. If the LoRa boards arrive with unsoldered header pins, solder the included 2.54 mm pins onto them.
5. Solder the signal, ground, and power wires on the solder side, matching pin names.
6. Zip-tie the antenna mounts as before.
7. Seat the four boards. Plug the perfboard into the Flipper. Connect all four antennas before powering a LoRa transmitter.
8. Plug the one USB-C power cable into ESP32-S3 A, and bend it aside before it reaches the Flipper.
9. If the Flipper is on battery, turn on 5V on GPIO so pin 1 powers the LoRa boards.

## Checks before power-on

- Continuity from Flipper GND pins 8, 11, and 18 to a GND pin on each ESP32-S3 and each LoRa board.
- Continuity on the Flipper UART wires, the A-to-B wires, and the four LoRa UART wires, and no continuity between neighboring pads.
- Continuity from ESP32-S3 A 5V to ESP32-S3 B 5V.
- Continuity from Flipper pin 1 to LoRa A 5V and LoRa B 5V.
- No continuity from Flipper pin 1 to any 3V3 pin, and no continuity from Flipper pin 9 to any board pin.
- No continuity from A 5V to Flipper pin 1. Those are separate supplies.
- Each ESP32 USB-C end faces the Flipper, and each ESP32 antenna end faces the LoRa board above it.
- Antennas are connected, and coax is clear of the USB plug on A.

## Parts

No new part is required. The shopping list in devwork doc 7 already has the perfboard, female headers, 22 AWG wire, zip ties, and the LoRa set. A right-angle USB-C cable is easier at A's downward USB-C port, but it is not required.

## Drawings

- schematic.png: electrical schematic, with the new power wires and the shorter UART pins
- layout-top.png: component-side placement, inverted ESP32 boards, power pins marked
- layout-solder.png: solder-side signal and power wires
- side-view.png: side view, one USB-C power cable on ESP32-S3 A
