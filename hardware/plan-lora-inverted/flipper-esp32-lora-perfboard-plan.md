# Flipper Zero + two ESP32-S3 + two LoRa32 V3 perfboard plan, ESP32-S3 boards inverted

Revision of the LoRa perfboard plan. On Dec 26, 2026, the two Lonely Binary ESP32-S3 boards are turned 180° in the same footprints. Their USB-C ends now face down toward the Flipper, and their antenna ends face up toward the top antennas. The LoRa32 V3 boards stay USB-C up, antenna ends down. Nothing in this plan was purchased, and the Amazon order was not touched.

## What changed

- The two ESP32-S3 boards stay in the same footprints and are rotated 180°.
- USB-C ends, which were 86.7 mm up, are now 24 mm up, facing the Flipper.
- Antenna ends, which were 24 mm up, are now 86.7 mm up, facing the LoRa boards.
- The about 8 mm gap is now between each ESP32 antenna end and the LoRa antenna end above it. That gap holds the ESP32 U.FL cable and the LoRa IPEX cable. Both cables leave the gap sideways.
- Rotating an ESP32 swaps which socket holes each pin lands in, and swaps left and right relative to the viewer. Wire by pin name, not by the old hole position.
- GPIO13 and GPIO14 stay the LoRa UART pins. After the turn they sit near the bottom, away from the LoRa board, so those two wires are longer. They are still free pins, and changing them would only shorten a wire. The pin names do not change.
- LoRa boards are not rotated. There is no reason to turn them: their USB-C ends already face the open top edge.

## Board

Use the 9 × 15 cm double-sided perfboard, Amazon B08WJBS4HK. Stand it upright on the Flipper: 90 mm wide and 150 mm tall. The holes are on a 2.54 mm grid. The board is 1.6 mm thick.

Look at the component side with the Flipper edge at the bottom. Pin 1 (5V) is on the left, and pin 18 (GND) is on the right.

## LoRa32 V3 facts used

The DIYmall board is the Heltec WiFi LoRa 32 V3 style: ESP32-S3, SX1262, 0.96 inch OLED, USB-C, and an IPEX (U.FL) connector for the LoRa antenna.

- Outline, Heltec dimension drawing: 50.2 × 25.5 × 10.2 mm. Some pinout pages say about 51.7 × 25.4 mm. Measure the board that arrives before soldering the sockets.
- Headers: 2 × 18 pins, 2.54 mm pitch. The span from pin 1 to pin 18 is 2.54 × 17 = 43.18 mm.
- Distance between the two header rows is not printed on the Heltec drawing. Measured from that drawing, it is about 22.9 mm. The sockets are drawn 22.86 mm apart, which is 9 holes. If the received board does not match, move the sockets before soldering them.
- With the OLED facing you and USB-C at the bottom, J3 is the left header and J2 is the right header. Pin 1 of each header is the GND at the USB end.
- This plan mounts the LoRa boards USB-C up, so each LoRa board is turned 180° from that drawing. Pin 1 is then at the top. J2 is on the viewer's left, and J3 is on the viewer's right.
- J2, pin 1 at the USB end: GND, 5V, Ve, Ve, GPIO44, GPIO43, RST, GPIO0, GPIO36, GPIO35, GPIO34, GPIO33, GPIO47, GPIO48, GPIO26, GPIO21, GPIO20, GPIO19.
- J3, pin 1 at the USB end: GND, 3V3, 3V3, GPIO37, GPIO46, GPIO45, GPIO42, GPIO41, GPIO40, GPIO39, GPIO38, GPIO1, GPIO2, GPIO3, GPIO4, GPIO5, GPIO6, GPIO7.
- GPIO4 is J3 pin 15. GPIO5 is J3 pin 16.
- GPIO43 and GPIO44 are the CP2102 USB serial pins. Do not use them for the UART link.
- The SX1262 is wired inside the board on GPIO8–14, which are not on the headers. The link to the rest of the perfboard is UART, not SPI.
- Power: USB-C. There is also a 5V pin, 3V3 pins, Ve pins, and an SH1.25 battery connector. Do not use those for this board.
- LoRa antenna connector on the board: IPEX 1.0 (U.FL), on the end opposite USB-C.
- Included antenna: 915 MHz, 5 dBi. The listing says each antenna comes with a U.FL/I-PX to SMA connector cable. A matching DIYmall antenna listing calls the antenna SMA male, about 19.5 cm, with a cable about 10 cm. The listing does not say that SMA end is a panel-mount bulkhead.

## Placement

Distances are measured up from the bottom Flipper edge, and from the left edge. Footprints are unchanged. Only the ESP32-S3 orientation changes.

- Header row: about 5 mm up from the bottom.
- 8-pin right-angle header: pins 1–8, starting about 15.8 mm from the left edge.
- 10-pin right-angle header: pins 9–18.
- Gap from pin 8 to pin 9: 17.78 mm center to center, set by the Flipper.
- ESP32-S3 boards sit in female headers, USB-C ends down, antenna ends up.
- ESP32 USB-C ends: 24 mm up. ESP32 antenna ends: 86.7 mm up.
- ESP32-S3 A left edge: 7 mm. ESP32-S3 B left edge: 57.6 mm.
- LoRa32 V3 boards sit in female headers, USB-C ends up, antenna ends down.
- LoRa antenna ends: 95 mm up. LoRa USB-C ends: 145.2 mm up.
- LoRa A left edge: 7 mm, directly above ESP32-S3 A.
- LoRa B left edge: 57.5 mm, directly above ESP32-S3 B.
- Gap between an ESP32 antenna end and the LoRa antenna end above it: about 8 mm.

After the 180° turn, pin 1 of each ESP32 row is at the antenna end, so pin 1 is at the top. The module's left header, the 3V3 / GPIO15–18 / GPIO13–14 row, is on the viewer's left. The module's right header, the GND / TX / RX row, is on the viewer's right. Before the turn, those sides were the other way around.

## USB-C clearance at the bottom

The ESP32 USB-C ends are 24 mm up from the bottom edge of the perfboard. The Flipper header row is about 5 mm up, so there is about 19 mm from the USB-C end down to that header row.

That is more room than the old 8 mm gap above the ESP32 boards, but the plug length of the USB-C cables was not measured. This plan does not claim that a straight USB-C plug fits in that space. A straight plug points down toward the header row and the Flipper under the perfboard. The cable has to bend aside, toward the outer edge or the center gap, before it reaches the Flipper. A right-angle USB-C cable is easier there.

The footprints were not shifted. Moving the ESP32 boards up would give the downward USB plugs more room, but it would shrink the 8 mm antenna-cable gap. Moving them down would make the USB space smaller.

## Antenna mounts

Keep the two 2.4 GHz SMA bulkheads at the top corners, threaded barrel up, zip-tied through the edge slots. The corner holes are 3 mm, too small for the bulkhead thread.

Mount the two 915 MHz antennas inboard on the top edge, about 32 mm and 58 mm from the left edge, pointing up. Zip-tie each SMA connector body through the edge slots. If the cable that arrives is a bulkhead with a nut, use the nut the same way as the 2.4 GHz mounts. The new cable route does not need a mount change.

Each ESP32 U.FL connector is now at the top antenna end, in the 8 mm gap. Run the ESP32-S3 A cable left to the outer edge, then up to the top-left bulkhead. Run the ESP32-S3 B cable right to the outer edge, then up to the top-right bulkhead.

Run each LoRa coax from the IPEX connector at the lower antenna end of its LoRa board, into the center gap, and up to its top mount. Keep the LoRa coax toward the center and the 2.4 GHz coax toward the outer edges, so the two cables in the 8 mm gap leave sideways in opposite directions. The included LoRa cable is about 10 cm, which is enough for this route.

Do not transmit on a LoRa board until its antenna is connected.

## Wiring

Solder 22 AWG solid-core insulated wire point to point on the solder side. The connections stay on the same pin names. The holes change because the ESP32 boards are turned.

| From | To | Status |
|---|---|---|
| Flipper GND pins 8, 11, and 18 | ESP32-S3 A GND and ESP32-S3 B GND | Same pins. A GND, module left pin 22, is now on the viewer's left, near the bottom. B GND, module right pin 21, is now on the viewer's right, near the bottom. |
| Flipper TX, pin 13 | ESP32-S3 A GPIO16, module left header pin 9 | Same pins. That header is now on the viewer's left. |
| ESP32-S3 A GPIO15, module left header pin 8 | Flipper RX, pin 14 | Same pins. That header is now on the viewer's left. |
| ESP32-S3 A GPIO17, module left header pin 10 | ESP32-S3 B GPIO18, module left header pin 11 | Same pins. Route across the solder side, through the center between A and B. |
| ESP32-S3 B GPIO17, module left header pin 10 | ESP32-S3 A GPIO18, module left header pin 11 | Same pins. Route across the solder side, through the center between A and B. |
| ESP32-S3 A GPIO13, module left header pin 19 | LoRa A GPIO5, J3 pin 16 | Same pins. GPIO13 is now near the bottom, so the wire runs up the solder side of A. |
| LoRa A GPIO4, J3 pin 15 | ESP32-S3 A GPIO14, module left header pin 20 | Same pins. GPIO14 is now near the bottom. |
| ESP32-S3 B GPIO13, module left header pin 19 | LoRa B GPIO5, J3 pin 16 | Same pins. GPIO13 is now near the bottom. |
| LoRa B GPIO4, J3 pin 15 | ESP32-S3 B GPIO14, module left header pin 20 | Same pins. GPIO14 is now near the bottom. |
| Ground bus | LoRa A GND, J2 pin 1, and LoRa B GND, J3 pin 1 | Unchanged |
| Flipper 5V pin 1 and 3V3 pin 9 | Not connected | Unchanged |

Firmware must set ESP32 GPIO13 as UART TX and GPIO14 as UART RX for its LoRa board, and set LoRa GPIO5 as UART RX and GPIO4 as UART TX. Firmware on ESP32-S3 A must use GPIO16 as UART TX and GPIO15 as UART RX for the Flipper, and GPIO17 as TX and GPIO18 as RX for the link to ESP32-S3 B.

On the solder side, match wires by pin name. The solder-side drawing is drawn as if looking through the board from the component side, so left and right match the component-side layout. If you flip the board over to solder, left and right swap.

Where two insulated wires cross on the solder-side drawing, they do not join. A colored dot is a solder joint.

Leave unconnected: Flipper pin 1 (5V), Flipper pin 9 (3V3), ESP32 3V3, 5V, TX, RX, GPIO35, GPIO36, and GPIO37, and LoRa 5V, 3V3, Ve, GPIO43, and GPIO44.

## Power rules

1. Power each ESP32-S3 and each LoRa32 V3 only from its own USB-C cable. That is four USB-C cables.
2. Leave Flipper pin 1 (5V) and pin 9 (3V3) unconnected.
3. Leave LoRa 5V, 3V3, and Ve unconnected. Do not connect a battery for this build.
4. Never connect Flipper 5V to a 3V3 pin.
5. Do not power a board from USB and from an external supply at the same time.
6. All signal wires are 3.3 V logic. Cross TX to RX.
7. Ground must be shared, or the UART links will not work.

## Is Flipper power alone enough?

The Flipper Zero can supply both 3.3 V and 5 V from its GPIO header. The question is whether that supply has enough current for these boards, and which rail to use if any.

Flipper Zero GPIO documentation, https://docs.flipper.net/zero/gpio-and-modules:

- Pin 9, +3.3 V: the output is enabled by default. The maximum load is 1.2 A. The microSD card is powered from the same 3.3 V rail, and pin 9 is temporarily disabled during firmware updates and when the card is mounted.
- Pin 1, +5 V: the maximum current is 1.2 A. When the Flipper is connected to USB, pin 1 is supplied directly from USB. When the Flipper is on its battery, pin 1 is not enabled by default. It has to be turned on in the GPIO menu, under 5V on GPIO.

Current draw of the boards:

- ESP32-S2 datasheet: Wi-Fi transmit peak 310 mA for 802.11b at 19.5 dBm. The official Wi-Fi DevBoard uses an ESP32-S2 and is powered from the Flipper GPIO. It runs easily on that supply. That is evidence that Flipper power can run one ESP32-class board.
- ESP32-S3 datasheet, table 5-7, measured at 3.3 V: Wi-Fi transmit peak 340 mA for 802.11b at 21 dBm. Bluetooth LE transmit peak 335 mA at 21 dBm. These are chip figures. A Lonely Binary ESP32-S3 board has an AMS1117-3.3 regulator. Its 5V pin feeds that regulator. Its 3V3 pins are the regulator output.
- Heltec WiFi LoRa 32 V3 description, table 3.4, USB powered: LoRa transmit typical 230 mA at 22 dBm, 210 mA at 17 dBm, 200 mA at 14 dBm. Wi-Fi AP typical 150 mA. Table 3.2 says the USB-C supply and the 5V pin should be able to supply at least 500 mA, and the 3V3 pin at least 150 mA.

One ESP32-class board: yes. The Wi-Fi DevBoard shows Flipper GPIO power can run one ESP32-S2 board, and one ESP32-S3 peak of about 340 mA is well under the 1.2 A limit on either rail.

Both ESP32-S3 boards: current can cover them. Two Wi-Fi transmit peaks are about 680 mA at 3.3 V, still under 1.2 A. A linear regulator draws about the same current at its 5 V input as it delivers at 3.3 V, so the 5 V pin sees a similar current.

All four boards: not a safe sole supply. If both ESP32-S3 boards and both LoRa boards transmit at the same time, the draw is about 680 mA plus about 460 mA, roughly 1.1 A, before board overhead such as the OLED and USB-serial chips. That is close to the 1.2 A maximum on pin 1, and closer or over it on pin 9 if the LoRa boards are fed at 3.3 V, because the same power is a higher current at the lower voltage. The Heltec 3V3 pin is also specified for a supply of at least 150 mA, which is below the 230 mA LoRa transmit figure.

Which rail, if Flipper power is used at all: 5 V on pin 1, into each board's 5V pin. Do not use pin 9 for these boards. Pin 9 is the 3.3 V rail, it is interrupted during a firmware update or SD mount, and it is the wrong input for a board that expects 5 V at its regulator. Never connect Flipper 5 V to a 3V3 pin. On battery, pin 1 stays off until 5V on GPIO is turned on.

This four-board plan still powers each ESP32-S3 and each LoRa32 V3 from its own USB-C cable, four cables in all, and still leaves Flipper pin 1 and pin 9 unconnected. That is because all four boards together are not clearly inside the 1.2 A limit during simultaneous transmit peaks, not because those pins cannot supply power. Flipper 5 V could run the two ESP32-S3 boards, but the two LoRa boards would still need their own supply, and a board should not be powered from USB-C and from the Flipper at the same time.

## Does the Flipper link to all of them?

The Flipper does not have a wire to every board, and the four boards are not one daisy chain.

The wiring is a tree:

- The Flipper UART reaches only ESP32-S3 A: Flipper TX pin 13 to A GPIO16, and A GPIO15 to Flipper RX pin 14.
- ESP32-S3 A has a UART pair to ESP32-S3 B: A GPIO17 to B GPIO18, and B GPIO17 to A GPIO18.
- ESP32-S3 A has its own UART pair to LoRa A: A GPIO13 to LoRa A GPIO5, and LoRa A GPIO4 to A GPIO14.
- ESP32-S3 B has its own UART pair to LoRa B: B GPIO13 to LoRa B GPIO5, and LoRa B GPIO4 to B GPIO14.

So ESP32-S3 A is the only board the Flipper talks to directly. A can pass traffic to B, and A can pass traffic to LoRa A. Traffic from the Flipper to LoRa B has to go Flipper to A to B to LoRa B. That last hop is forwarded by B, not by a wire from A to LoRa B. Ground is shared, but ground is not a data link. The forwarding is firmware. The wires do not pass the signal on by themselves.

## Build steps

1. Set the Flipper header spacing as before: plug the 8-pin and 10-pin right-angle headers into the Flipper, press the perfboard onto the free legs, check that pin 1 is on the left, and solder. Unplug before soldering anything else.
2. Solder the four 22-pin female header strips for the ESP32-S3 boards, in the original positions. The sockets do not move. The ESP32 boards are seated turned 180°, USB-C toward the Flipper.
3. Solder four 18-pin female header strips for the LoRa boards, above the ESP32 sockets, at the positions above. Check the row spacing against the LoRa board before soldering.
4. If the LoRa boards arrive with unsoldered header pins, solder the included 2.54 mm pins onto them. The listing says soldering is required.
5. Solder the wires on the solder side, matching pin names to the inverted ESP32 positions.
6. Zip-tie the two 2.4 GHz SMA bulkheads at the top corners and the two 915 MHz SMA connectors inboard on the top edge.
7. Seat the four boards. Plug the perfboard into the Flipper. Connect all four antennas before powering a LoRa transmitter. Plug each board into its own USB-C cable, and bend the ESP32 USB cables aside before they reach the Flipper.

## Checks before power-on

- Continuity from Flipper GND pins 8, 11, and 18 to a GND pin on each ESP32-S3 and each LoRa board.
- Continuity on the original four UART wires and the four LoRa UART wires, and no continuity between neighboring pads.
- Each ESP32 USB-C end faces the Flipper, and each ESP32 antenna end faces the LoRa board above it.
- Each ESP32 module left header, the GPIO15–18 row, is on the viewer's left of the component side.
- No continuity from Flipper pin 1 or pin 9 to any board pin.
- No continuity from any 5V, 3V3, or Ve pin to another board.
- Antennas are connected, and coax is clear of the USB plugs.

## Parts

Already on the shopping list, doc 7 in the devwork room:

| Part | Why | Link |
|---|---|---|
| 9 × 15 cm double-sided perfboard, 5-pack | Same carrier board | https://www.amazon.com/dp/B08WJBS4HK |
| HiLetgo 1x40 female header strips, 10 pcs | ESP32 sockets, plus four 18-pin sockets for the LoRa boards | https://www.amazon.com/dp/B00VVI1L1W |
| TUOFENG 22 AWG solid wire | Point-to-point wiring, including the LoRa UART and ground wires | https://www.amazon.com/dp/B07TX6BX47 |
| uxcell 60 mm zip ties | SMA bulkheads, LoRa SMA connectors, and coax | https://www.amazon.com/dp/B083FTYJ4G |
| DIYmall 2pcs 915 MHz LoRa32 V3 | Both LoRa boards, antennas, and 2.54 mm pins | https://www.amazon.com/dp/B0CY1XKZQC |

The LoRa set includes the 2.54 mm header pins and the antenna cables. No extra part is required beyond that list. A right-angle USB-C cable is easier at the bottom, but it is not required by this plan and is not on that list. Solder, flux, wick, and the Pinecil are also on that list.

## Drawings

- schematic.png: electrical schematic, same pin names, with the inverted ESP32 orientation noted
- layout-top.png: component-side placement, ESP32 USB-C ends down, antenna ends up
- layout-solder.png: solder-side wire paths after the pin holes move
- side-view.png: side view on the Flipper, ESP32 USB plug pointing down
