# Flipper Zero + two ESP32-S3 + two LoRa32 V3 perfboard plan

Goal: keep the existing Flipper perfboard and the two Lonely Binary ESP32-S3 boards, and add both boards from the DIYmall 2-piece 915 MHz LoRa32 V3 set (Amazon B0CY1XKZQC). Both LoRa boards fit on the same 9 × 15 cm perfboard, so this plan uses both. Nothing in this plan was purchased, and the Amazon order was not touched.

## Why both LoRa boards

Each LoRa32 V3 is 50.2 × 25.5 mm on the Heltec dimension drawing. The space above the two ESP32-S3 boards, from about 87 mm up to the 150 mm top edge, is about 63 mm tall and 90 mm wide. Two LoRa boards standing upright, USB-C up, are 50.2 mm tall and 25.5 mm wide each, so they sit side by side in that space with about 8 mm left between the ESP32 USB-C ends and the LoRa antenna ends. A larger perfboard is not needed.

## Board

Use the 9 × 15 cm double-sided perfboard, Amazon B08WJBS4HK. Stand it upright on the Flipper: 90 mm wide and 150 mm tall. The holes are on a 2.54 mm grid. The board is 1.6 mm thick.

Look at the component side with the Flipper edge at the bottom. Pin 1 (5V) is on the left, and pin 18 (GND) is on the right.

## LoRa32 V3 facts used

The DIYmall board is the Heltec WiFi LoRa 32 V3 style: ESP32-S3, SX1262, 0.96 inch OLED, USB-C, and an IPEX (U.FL) connector for the LoRa antenna.

- Outline, Heltec dimension drawing: 50.2 × 25.5 × 10.2 mm. Some pinout pages say about 51.7 × 25.4 mm. Measure the board that arrives before soldering the sockets.
- Headers: 2 × 18 pins, 2.54 mm pitch. The span from pin 1 to pin 18 is 2.54 × 17 = 43.18 mm.
- Distance between the two header rows is not printed on the Heltec drawing. Measured from that drawing, it is about 22.9 mm. The sockets are drawn 22.86 mm apart, which is 9 holes. If the received board does not match, move the sockets before soldering them.
- With the OLED facing you and USB-C at the bottom, J3 is the left header and J2 is the right header. Pin 1 of each header is the GND at the USB end.
- This plan mounts the boards USB-C up, so the board is turned 180°. Pin 1 is then at the top. J2 is on the viewer's left, and J3 is on the viewer's right.
- J2, pin 1 at the USB end: GND, 5V, Ve, Ve, GPIO44, GPIO43, RST, GPIO0, GPIO36, GPIO35, GPIO34, GPIO33, GPIO47, GPIO48, GPIO26, GPIO21, GPIO20, GPIO19.
- J3, pin 1 at the USB end: GND, 3V3, 3V3, GPIO37, GPIO46, GPIO45, GPIO42, GPIO41, GPIO40, GPIO39, GPIO38, GPIO1, GPIO2, GPIO3, GPIO4, GPIO5, GPIO6, GPIO7.
- GPIO4 is J3 pin 15. GPIO5 is J3 pin 16.
- GPIO43 and GPIO44 are the CP2102 USB serial pins. Do not use them for the UART link.
- The SX1262 is wired inside the board on GPIO8–14, which are not on the headers. The link to the rest of the perfboard is UART, not SPI.
- Power: USB-C. There is also a 5V pin, 3V3 pins, Ve pins, and an SH1.25 battery connector. Do not use those for this board.
- LoRa antenna connector on the board: IPEX 1.0 (U.FL), on the end opposite USB-C.
- Included antenna: 915 MHz, 5 dBi. The listing says each antenna comes with a U.FL/I-PX to SMA connector cable. A matching DIYmall antenna listing calls the antenna SMA male, about 19.5 cm, with a cable about 10 cm. The listing does not say that SMA end is a panel-mount bulkhead.

## Placement

Distances are measured up from the bottom Flipper edge, and from the left edge. The two ESP32-S3 boards and the Flipper headers stay where they were.

- Header row: about 5 mm up from the bottom.
- 8-pin right-angle header: pins 1–8, starting about 15.8 mm from the left edge.
- 10-pin right-angle header: pins 9–18.
- Gap from pin 8 to pin 9: 17.78 mm center to center, set by the Flipper.
- ESP32-S3 boards sit in female headers, USB-C ends up, antenna ends down.
- ESP32 antenna ends: 24 mm up. ESP32 USB-C ends: 86.7 mm up.
- ESP32-S3 A left edge: 7 mm. ESP32-S3 B left edge: 57.6 mm.
- LoRa32 V3 boards sit in female headers, USB-C ends up, antenna ends down.
- LoRa antenna ends: 95 mm up. LoRa USB-C ends: 145.2 mm up.
- LoRa A left edge: 7 mm, directly above ESP32-S3 A.
- LoRa B left edge: 57.5 mm, directly above ESP32-S3 B.
- Gap between an ESP32 USB-C end and the LoRa antenna end above it: about 8 mm. That gap is for the ESP32 USB plug and the LoRa IPEX cable.

With the USB-C end up, the ESP32 module's left header, the GPIO15–18 row, is on the viewer's right.

## Antenna mounts

Keep the two 2.4 GHz SMA bulkheads at the top corners, threaded barrel up, zip-tied through the edge slots. The corner holes are 3 mm, too small for the bulkhead thread.

Mount the two 915 MHz antennas inboard on the top edge, about 32 mm and 58 mm from the left edge, pointing up. Zip-tie each SMA connector body through the edge slots. If the cable that arrives is a bulkhead with a nut, use the nut the same way as the 2.4 GHz mounts.

Run each LoRa coax from the IPEX connector at the lower antenna end of its LoRa board, into the center gap, and up to its top mount. Keep that coax out of the ESP32 USB plugs. The included LoRa cable is about 10 cm, which is enough for this route. Keep the 2.4 GHz coax on the outer edges, as before.

Do not transmit on a LoRa board until its antenna is connected.

## Wiring

Solder 22 AWG solid-core insulated wire point to point on the solder side. The original wires stay, except the two wires between ESP32-S3 A and ESP32-S3 B. Those two still connect the same pins, but they now run through the gap between the ESP32 USB-C ends and the LoRa boards, because the old route above the ESP32 boards is where the LoRa boards sit.

| From | To | Status |
|---|---|---|
| Flipper GND pins 8, 11, and 18 | ESP32-S3 A GND and ESP32-S3 B GND | Unchanged |
| Flipper TX, pin 13 | ESP32-S3 A GPIO16, module left header pin 9 | Unchanged |
| ESP32-S3 A GPIO15, module left header pin 8 | Flipper RX, pin 14 | Unchanged |
| ESP32-S3 A GPIO17, module left header pin 10 | ESP32-S3 B GPIO18, module left header pin 11 | Same pins, route moved into the gap |
| ESP32-S3 B GPIO17, module left header pin 10 | ESP32-S3 A GPIO18, module left header pin 11 | Same pins, route moved into the gap |
| ESP32-S3 A GPIO13, module left header pin 19 | LoRa A GPIO5, J3 pin 16 | New |
| LoRa A GPIO4, J3 pin 15 | ESP32-S3 A GPIO14, module left header pin 20 | New |
| ESP32-S3 B GPIO13, module left header pin 19 | LoRa B GPIO5, J3 pin 16 | New |
| LoRa B GPIO4, J3 pin 15 | ESP32-S3 B GPIO14, module left header pin 20 | New |
| Ground bus | LoRa A GND, J2 pin 1, and LoRa B GND, J3 pin 1 | New |
| Flipper 5V pin 1 and 3V3 pin 9 | Not connected | Unchanged |

GPIO13 and GPIO14 are free on each ESP32-S3 and sit near the USB-C end, facing the LoRa board above. GPIO4 and GPIO5 on the LoRa board are free, are not strapping pins, and sit near the antenna end, facing the ESP32-S3 below. Firmware must set ESP32 GPIO13 as UART TX and GPIO14 as UART RX for its LoRa board, and set LoRa GPIO5 as UART RX and GPIO4 as UART TX.

On the solder side, match wires by pin name. Left and right swap if the board is flipped over.

Leave unconnected: Flipper pin 1 (5V), Flipper pin 9 (3V3), ESP32 3V3, 5V, TX, RX, GPIO35, GPIO36, and GPIO37, and LoRa 5V, 3V3, Ve, GPIO43, and GPIO44.

## Power rules

1. Power each ESP32-S3 and each LoRa32 V3 only from its own USB-C cable. That is four USB-C cables.
2. Leave Flipper pin 1 (5V) and pin 9 (3V3) unconnected.
3. Leave LoRa 5V, 3V3, and Ve unconnected. Do not connect a battery for this build.
4. Never connect Flipper 5V to a 3V3 pin.
5. Do not power a board from USB and from an external supply at the same time.
6. All signal wires are 3.3 V logic. Cross TX to RX.
7. Ground must be shared, or the UART links will not work.

## Build steps

1. Set the Flipper header spacing as before: plug the 8-pin and 10-pin right-angle headers into the Flipper, press the perfboard onto the free legs, check that pin 1 is on the left, and solder. Unplug before soldering anything else.
2. Solder the four 22-pin female header strips for the ESP32-S3 boards, in the original positions.
3. Solder four 18-pin female header strips for the LoRa boards, above the ESP32 sockets, at the positions above. Check the row spacing against the LoRa board before soldering.
4. If the LoRa boards arrive with unsoldered header pins, solder the included 2.54 mm pins onto them. The listing says soldering is required.
5. Solder the wires on the solder side. Move the A-to-B UART pair into the gap if those wires were already planned above the ESP32 boards.
6. Zip-tie the two 2.4 GHz SMA bulkheads at the top corners and the two 915 MHz SMA connectors inboard on the top edge.
7. Seat the four boards. Plug the perfboard into the Flipper. Connect all four antennas before powering a LoRa transmitter.

## Checks before power-on

- Continuity from Flipper GND pins 8, 11, and 18 to a GND pin on each ESP32-S3 and each LoRa board.
- Continuity on the original four UART wires and the four new LoRa UART wires, and no continuity between neighboring pads.
- No continuity from Flipper pin 1 or pin 9 to any board pin.
- No continuity from any 5V, 3V3, or Ve pin to another board.
- Antennas are connected, and coax is clear of the USB plugs.

## Parts

Already on the shopping list, doc 7 in the devwork room:

| Part | Why | Link |
|---|---|---|
| 9 × 15 cm double-sided perfboard, 5-pack | Same carrier board | https://www.amazon.com/dp/B08WJBS4HK |
| HiLetgo 1x40 female header strips, 10 pcs | ESP32 sockets, plus four 18-pin sockets for the LoRa boards | https://www.amazon.com/dp/B00VVI1L1W |
| TUOFENG 22 AWG solid wire | Point-to-point wiring, including the new UART and ground wires | https://www.amazon.com/dp/B07TX6BX47 |
| uxcell 60 mm zip ties | SMA bulkheads, LoRa SMA connectors, and coax | https://www.amazon.com/dp/B083FTYJ4G |
| DIYmall 2pcs 915 MHz LoRa32 V3 | Both LoRa boards, antennas, and 2.54 mm pins | https://www.amazon.com/dp/B0CY1XKZQC |

The LoRa set includes the 2.54 mm header pins and the antenna cables. No extra part is required beyond that list. Solder, flux, wick, and the Pinecil are also on that list.

## Drawings

- schematic.png: electrical schematic, including the LoRa UART links
- layout-top.png: component-side placement and all four antenna mounts
- layout-solder.png: solder-side wire paths
- side-view.png: side view on the Flipper, with the LoRa board and both antenna types
