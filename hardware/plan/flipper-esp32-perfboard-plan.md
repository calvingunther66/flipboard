# Flipper Zero + two ESP32-S3 perfboard plan

Goal: solder the pictured 8-pin and 10-pin right-angle headers onto a larger perfboard so the assembly plugs straight into the Flipper Zero and does not use the Flipper protoboard. Two Lonely Binary ESP32-S3 boards sit on the perfboard, and both external antennas are mounted at the top.

## Board

Use the 9 × 15 cm double-sided perfboard, Amazon B08WJBS4HK. Stand it upright on the Flipper: 90 mm wide and 150 mm tall. The holes are on a 2.54 mm grid. The board is 1.6 mm thick.

Look at the component side with the Flipper edge at the bottom. Pin 1 (5V) is on the left, and pin 18 (GND) is on the right.

## Placement

Distances are measured up from the bottom Flipper edge, and from the left edge.

- Header row: about 5 mm up from the bottom.
- 8-pin right-angle header: pins 1–8, starting about 15.8 mm from the left edge.
- 10-pin right-angle header: pins 9–18.
- Gap from pin 8 to pin 9: 17.78 mm center to center, set by the Flipper.
- Both ESP32-S3 boards sit in female headers so they can be pulled off.
- USB-C ends face up. Antenna ends face down.
- ESP32 antenna ends: 24 mm up from the bottom.
- ESP32-S3 A left edge: 7 mm from the left.
- ESP32-S3 B left edge: 57.6 mm from the left.
- Gap between the two ESP32 boards: about 25 mm.
- SMA bulkheads: top corners, threaded barrel up.

With the USB-C end up, the module's left header, the 3V3 / GPIO15–18 row, is on the viewer's right of each ESP32 footprint. The module's right header, the GND / TX / RX row, is on the viewer's left.

## Antenna mounts

Each included Lonely Binary antenna cable ends in a panel-mount SMA bulkhead with a nut, not a plain SMA plug. The kit also includes the 2.4 GHz SMA antenna.

Mount one bulkhead at each top corner, antenna pointing up. Zip-tie the bulkhead through the edge slots. The corner holes are 3 mm, which is too small for the bulkhead thread, so do not try to pass the thread through a corner hole.

Run each coax from the U.FL connector at the bottom antenna end, up the outer edge, to the bulkhead. Keep the coax away from the USB plugs, which come in from above.

## Wiring

Solder 22 AWG solid-core insulated wire point to point on the solder side. DuPont jumpers are not needed on the finished board. A 10 cm DuPont kit is only useful for a temporary test before soldering.

| From | To |
|---|---|
| Flipper GND pins 8, 11, and 18 | ESP32-S3 A GND and ESP32-S3 B GND |
| Flipper TX, pin 13 | ESP32-S3 A GPIO16, module left header pin 9 |
| ESP32-S3 A GPIO15, module left header pin 8 | Flipper RX, pin 14 |
| ESP32-S3 A GPIO17, module left header pin 10 | ESP32-S3 B GPIO18, module left header pin 11 |
| ESP32-S3 B GPIO17, module left header pin 10 | ESP32-S3 A GPIO18, module left header pin 11 |
| Flipper 5V pin 1 and 3V3 pin 9 | Not connected |

GPIO15 and GPIO16 are used for the Flipper link instead of the pins labeled TX and RX. Those labeled pins are the USB serial console, so wiring the Flipper there can clash with it. Firmware on ESP32-S3 A must use GPIO16 as UART TX and GPIO15 as UART RX for the Flipper, and GPIO17 as TX and GPIO18 as RX for the link to ESP32-S3 B.

On the solder side, the board is flipped over, so left and right swap. Match wires by the printed pin numbers, not by which side looks left.

Grey header pins are soldered for strength but not wired. White header pins are ground.

Leave unconnected: Flipper pin 1 (5V), Flipper pin 9 (3V3), ESP32 3V3, 5V, TX, RX, and GPIO35, GPIO36, and GPIO37.

## Power rules

1. Power each ESP32-S3 only from its own USB-C cable.
2. Leave Flipper pin 1 (5V) and pin 9 (3V3) unconnected.
3. Never connect Flipper 5V to an ESP32 3V3 pin.
4. Do not power an ESP32 from USB and from an external 3.3 V supply at the same time.
5. All signal wires are 3.3 V logic. Cross TX to RX.
6. Ground must be shared, or the UART links will not work.

## Build steps

1. Plug the 8-pin and 10-pin right-angle headers into the Flipper GPIO. The Flipper sets the 17.78 mm gap between pin 8 and pin 9.
2. The free legs point out sideways because the finished board stands up.
3. Hold the perfboard vertical and press it onto those free legs so they pass through one row of holes near the bottom edge.
4. Check that pin 1 (5V) is on the left when you look at the component side with the Flipper edge at the bottom.
5. Solder the header pins. Unplug the board from the Flipper before soldering anything else, so the Flipper is not heated.
6. The official Flipper modules use a 1.0–1.2 mm PCB. This perfboard is 1.6 mm. Check that the short legs stick through far enough to solder. If a short leg barely shows, solder the tip and add a small fillet.
7. Solder four 22-pin female header strips, cut from 1x40 strips, for the two ESP32 boards. Do not insert the ESP32 boards until the soldering is done.
8. Solder the wires on the solder side. Strip about 3 mm, push the wire through the hole beside the socket or header pin, and solder the wire to that pad. Keep each wire flat. Do not bridge neighboring pads.
9. Zip-tie the two SMA bulkheads at the top corners and route the coax up the outer edges.
10. Let the joints cool. Seat the ESP32 boards in the female headers. Plug the perfboard into the Flipper.

## Checks before power-on

- Continuity from Flipper GND pins 8, 11, and 18 to a GND pin on each ESP32.
- Continuity on the four UART wires in the table, and no continuity between neighboring pads.
- No continuity from Flipper pin 1 or pin 9 to any ESP32 pin.
- Pin 1 is 5V on the left of the component side.
- Antennas are screwed onto the bulkheads, and the coax is clear of the USB plugs.

## Parts

| Part | Why | Link |
|---|---|---|
| 9 × 15 cm double-sided perfboard, 5-pack | Carrier board | https://www.amazon.com/dp/B08WJBS4HK |
| HiLetgo 1x40 female header strips, 10 pcs | Four 22-pin sockets for the ESP32 boards | https://www.amazon.com/dp/B00VVI1L1W |
| TUOFENG 22 AWG solid wire, 6 colors | Point-to-point wiring | https://www.amazon.com/dp/B07TX6BX47 |
| 63-37 rosin-core solder, 0.8 mm, 50 g | Only if solder is not already on hand | https://www.amazon.com/dp/B075WB98FJ |
| uxcell 60 mm zip ties | Hold the SMA bulkheads and coax | https://www.amazon.com/dp/B083FTYJ4G |
| Optional ELEGOO 10 cm DuPont jumpers | Temporary test only | https://www.amazon.com/dp/B0H6F9SSWQ |

The right-angle headers are the ones already pictured. The antennas and SMA pigtails came with the ESP32 boards. Nothing in this plan was purchased.

## Drawings

- schematic.png: electrical schematic
- layout-top.png: component-side placement and antenna mounts
- layout-solder.png: solder-side wire paths
- side-view.png: side view on the Flipper, with the antenna mount and header-spacing steps
