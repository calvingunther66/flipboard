# Flipper Zero + Dual ESP32-S3 + One LoRa32 V3 Firmware Design

**Version:** 1.0.0  
**Date:** December 26, 2026  
**Location:** `firmware/` (in the `flipboard` repo)

## 1. System Architecture & Message Flow

The perfboard carries two 2.4 GHz **Lonely Binary ESP32-S3 N16R8** boards (A and B) and one 915 MHz **DIYmall/Heltec-style LoRa32 V3** board, wired to both ESP32-S3 A and ESP32-S3 B. The wiring plan is `hardware/plan-lora-single/`. Because the Flipper Zero UART reaches only **ESP32-S3 A**, A acts as the primary router while running the same unified codebase as B (compiled with `CONFIG_NODE_ROLE_A` vs `CONFIG_NODE_ROLE_B`).

```
[Phone / Computer]
   │  (BLE Nordic UART Service "FlipperLoRa-A" or Native USB-C Serial/JTAG)
   ▼
[Flipper Zero (.fap)] ◄── UART1 115200 ──► [ESP32-S3 A] ◄── UART0 (GPIO6/7) ──► [LoRa32 V3 wrapper]
                                                │                                      ▲
                                        UART2 230400 (A GPIO1/2, B GPIO17/18)          │
                                                │                                      │
                                                ▼                                      │
                                          [ESP32-S3 B] ◄── UART2 (GPIO6/7) ────────────┘
```

All links between Flipper Zero, ESP32-S3 A, and ESP32-S3 B use a shared binary framed protocol (`common/protocol.h`):
- Frame layout: `[0xAA][0x55][dst][src][cmd][seq][len_lo][len_hi][payload...][crc16_lo][crc16_hi]`
- Node IDs: `NODE_FLIPPER (0x00)`, `NODE_ESP32_A (0x01)`, `NODE_ESP32_B (0x02)`, `NODE_LORA_A (0x03)`, `NODE_LORA_B (0x04)`, `NODE_ALL (0xFF)`.
- ESP32-S3 A transparently routes frames addressed to `NODE_ESP32_B` over UART2, and routes replies from B back to `NODE_FLIPPER`.
- The LoRa32 V3 runs the MeshCore wrapper and speaks the same framed protocol on both ESP32 links. The MeshCore phone app connects to it over BLE at the same time and owns the companion session. The ESP32 links carry only public channel text. See [lora_wrapper/MESHCORE-BLE.md](lora_wrapper/MESHCORE-BLE.md).
- A sends LoRa text on its own LoRa UART. B sends LoRa text on its own LoRa UART.
- The wrapper sends received LoRa text to both ESP32 boards. A forwards it to the Flipper. B shows it on its own phone or computer link and does not send a second copy to the Flipper.

## 2. Pin Mapping

Matches the wiring table in `hardware/plan-lora-single/flipper-esp32-lora-perfboard-plan.md`:

| Link | Source Pin | Destination Pin | ESP32-S3 Peripheral | Baud |
|---|---|---|---|---|
| Flipper -> ESP32-S3 A | Flipper TX (pin 13) | A GPIO16 (RX) | A `UART_NUM_1` | 115200 |
| ESP32-S3 A -> Flipper | A GPIO15 (TX) | Flipper RX (pin 14) | A `UART_NUM_1` | 115200 |
| ESP32-S3 A -> ESP32-S3 B | A GPIO1 (TX) | B GPIO18 (RX) | A `UART_NUM_2` / B `UART_NUM_1` | 230400 |
| ESP32-S3 B -> ESP32-S3 A | B GPIO17 (TX) | A GPIO2 (RX) | B `UART_NUM_1` / A `UART_NUM_2` | 230400 |
| ESP32-S3 A <-> the one LoRa32 V3 | A GPIO6 (TX) / GPIO7 (RX) | LoRa GPIO5 (RX) / GPIO4 (TX) | A `UART_NUM_0` (remapped) | 115200 |
| ESP32-S3 B <-> the same LoRa32 V3 | B GPIO6 (TX) / GPIO7 (RX) | LoRa GPIO7 (RX) / GPIO6 (TX) | B `UART_NUM_2` | 115200 |
| USB-C Console & CLI | Native USB D-/D+ (GPIO19/20) | Host PC | `USB_SERIAL_JTAG` | Native USB |

**Important wiring-note catch:** An earlier prose paragraph in `flipper-esp32-lora-perfboard-plan.md` mistakenly said *"use GPIO16 as UART TX and GPIO15 as UART RX"*, which contradicted its own wiring table (`Flipper TX pin 13 -> A GPIO16`, `A GPIO15 -> Flipper RX pin 14`). The firmware follows the physical wiring table (**A TX = GPIO15, A RX = GPIO16**).

Because ESP32-S3 has 3 hardware UARTs and A needs all 3, console logging and the USB-C text CLI are routed to ESP32-S3's native `USB_SERIAL_JTAG` (GPIO19/20), freeing `UART_NUM_0` to be remapped from GPIO43/44 to GPIO6/7 for the LoRa board.

## 3. Multi-Protocol LoRa Firmware Support

The LoRa32 V3 runs the MeshCore wrapper in `firmware/lora_wrapper/`. MeshCore sits inside that wrapper. The wrapper speaks the board framing to both ESP32 boards. Meshtastic and LoRaWAN are not on this wrapper path. `/mode` reports that the LoRa board runs the MeshCore wrapper and does not change the 115200 baud. The older stock-serial modes below are historical and are not used by the wrapper:

| Mode | Stock Firmware & Serial Protocol | Default Baud | What Works | Limitations / LoRa-Side Setup |
|---|---|---|---|---|
| **Meshtastic Text** (`LORA_MODE_MESHTASTIC_TEXT`) | Stock Meshtastic **Serial Module** in `TEXTMSG` mode (newline-terminated UTF-8) | 38400 8N1 | Out-of-the-box send/receive text on configured channel; zero custom LoRa firmware needed | Configure once via Meshtastic app/CLI: `serial.enabled=true`, `serial.mode=TEXTMSG`, `serial.rxd=5`, `serial.txd=4`, `serial.baud=BAUD_38400` |
| **Meshtastic Proto** (`LORA_MODE_MESHTASTIC_PROTO`) | Stock Meshtastic **Serial Module** in `PROTO` mode (`0x94 0xC3` protobuf framing) | 115200 8N1 | Raw protobuf passthrough via `CMD_LORA_RAW` | Full protobuf encode/decode is left to host/companion client; text fallback sends raw lines |
| **MeshCore** (`LORA_MODE_MESHCORE`) | Stock **MeshCore Companion Radio** binary serial framing (`0x3C` app->radio, `0x3E` radio->app, 16-bit LE len) | 115200 8N1 | Sends channel text (`CMD_SEND_CHANNEL_TXT_MSG`, 0x03) and parses incoming channel/contact text (`0x07` / `0x08`) | Stock Heltec V3 MeshCore builds bind serial to USB/UART0 by default; requires setting UART pins to TX=4, RX=5 in MeshCore build/config |
| **LoRaWAN AT** (`LORA_MODE_LORAWAN_AT`) | Standard AT-command LoRaWAN modem (`AT+SEND=2:<HEX>`, `+RECV=...`, raw `AT+...`) | 9600 8N1 | Hex-encodes text into port-2 uplinks, passes raw `AT+` commands (e.g. `AT+JOIN`), forwards downlink lines | LoRaWAN is gateway/server-based (e.g. TTN/ChirpStack), not peer-to-peer chat; requires AT modem firmware configured for UART TX=4, RX=5 |

## 4. Phone & Computer Texting (Bluetooth LE + USB-C)

Both ESP32-S3 A and ESP32-S3 B expose:
1. **Bluetooth LE Nordic UART Service (NUS)** via NimBLE:
   - Advertised name: `FlipperLoRa-A` (and `FlipperLoRa-B`)
   - Service UUID: `6E400001-B5A3-F393-E0A9-E50E24DCCA9E` (RX Write `...0002`, TX Notify `...0003`)
   - Works with any standard BLE serial terminal app on iOS, Android, macOS, Windows, or Linux (e.g., nRF Connect, Serial Bluetooth Terminal, Bluefruit Connect).
2. **Native USB-C Serial/JTAG CLI**:
   - Plug into the ESP32-S3's native **USB** port (GPIO19/20) and open a serial terminal (115200).
   - Not while the board is seated on the perfboard: Flipper pin 1 powers it there, so lift it out first.
3. **Interactive Commands** (same over BLE and USB):
   - Bare text (anything not starting with `/`) or `/send <message>` -> sends via the one LoRa board, on that ESP32's own LoRa UART.
   - `/lora ...` -> replies that this board has one LoRa node, with a direct link from both ESP32-S3 A and ESP32-S3 B.
   - `/mode ...` -> replies that the LoRa board runs the MeshCore wrapper.
   - `/scan wifi|ble|dual|stop` -> start/stop passive 2.4 GHz survey on both boards
   - `/status` | `/help` -> status summary or command list
   - Incoming LoRa messages are simultaneously pushed to the Flipper Zero screen, BLE NUS client, and USB-C terminal.

## 5. 2.4 GHz Passive RF Survey

`rf_survey.c` implements passive observation across both ESP32-S3 boards and their external 2.4 GHz antennas:
- **Wi-Fi Passive Survey**: `WIFI_SCAN_TYPE_PASSIVE` (no probe requests transmitted). Splits channels across the two boards (**A scans ch 1–6, B scans ch 7–13**) for faster dual-antenna coverage. Reports channel, RSSI, security mode (`OPEN/WEP/WPA/WPA2/WPA3`), BSSID, and SSID.
- **BLE Passive Survey**: NimBLE `ble_gap_disc` with `passive = 1` (no `SCAN_REQ` transmitted), reporting RSSI, MAC address, and advertised device name while keeping the BLE NUS GATT server active.
- **Scope:** Strictly passive scanning, survey, and monitoring only. No deauthentication, beacon spam, evil portal, credential capture, or packet injection is implemented.

## 6. Flashing Boards from the Flipper App (Honest Hardware Analysis)

### What the current perfboard wiring CANNOT do:
- The perfboard only connects **Flipper TX/RX (pins 13/14) -> ESP32-S3 A GPIO16/GPIO15** and GND.
- **EN (reset)**, **GPIO0 (BOOT)**, and **UART0 (GPIO43/44)** are **not wired** to the Flipper.
- ESP32-S3's built-in ROM serial bootloader only listens on **UART0 (GPIO43/44)** or **USB (GPIO19/20)** and requires EN/GPIO0 toggling to enter download mode.
- Therefore, **the Flipper CANNOT flash a blank/factory ESP32-S3 over the current UART**, and **cannot flash stock Meshtastic/MeshCore/LoRaWAN firmware onto the LoRa32 V3 over GPIO4/5**.

### What the Flipper App CAN and DOES flash over the existing UART:
- Both `esp32_a` and `esp32_b` use a **16 MB dual-OTA partition table** (`ota_0` 5 MB + `ota_1` 5 MB + `otadata` + automatic rollback enabled).
- Once the initial firmware is flashed once over USB-C, the Flipper app (**Flash ESP32-S3 A (OTA)** / **Flash ESP32-S3 B (OTA)**) lets you pick any `.bin` from `SD:/apps_data/lora_rf_suite/firmware/` and flashes it over the existing UART:
  - Computes CRC32 on the Flipper, sends `CMD_OTA_BEGIN`, streams 256-byte `CMD_OTA_CHUNK` frames with per-chunk ACKs and retries, and sends `CMD_OTA_END`.
  - For **ESP32-S3 B**, ESP32-S3 A relays the OTA frames over the A-to-B UART (A GPIO1/2, B GPIO17/18) so the Flipper updates **both** ESP32-S3 boards without plugging in USB!
  - If a bad image fails to boot, ESP-IDF's rollback automatically reverts to the previous working slot.
- **First-time ESP32-S3 flash & LoRa32 V3 flashing**: plug each board's USB-C port into a computer (or use Meshtastic/MeshCore BLE OTA from a phone for the LoRa boards). To add bare-metal ROM flashing from the Flipper in a future wiring revision, you would need EN, GPIO0, and UART0 (GPIO43/44) wired to Flipper GPIO pins.

## 7. Build & Flash Instructions

### Build Everything on the Box
```bash
# 1. Build Flipper Zero .fap (SDK API 88.2 — binary-compatible with Flipware 88.5)
cd firmware/flipper_app
ufbt            # builds dist/lora_rf_suite.fap (needs protocol.h beside it; see note below)
cp dist/lora_rf_suite.fap ../artifacts/lora_rf_suite.fap

# 2. Build both ESP32-S3 A and ESP32-S3 B images (ESP-IDF v5.5.1)
./firmware/esp32_node/build_all.sh   # set IDF_PATH first; see note
```

### Compiled Artifacts (`firmware/artifacts/`)
- `lora_rf_suite.fap` — copy to Flipper SD card: `/ext/apps/GPIO/lora_rf_suite.fap`
- `esp32_a_merged.bin` — first-time USB-C flash to ESP32-S3 A at offset `0x0`
- `esp32_b_merged.bin` — first-time USB-C flash to ESP32-S3 B at offset `0x0`
- `esp32_a.bin` / `esp32_b.bin` — copy to Flipper SD card `/ext/apps_data/lora_rf_suite/firmware/` for future UART OTA updates from the Flipper app

### Initial USB-C Flash Commands (on Mac/PC with `esptool`)
```bash
esptool.py --chip esp32s3 -p <PORT_A> -b 460800 write_flash 0x0 esp32_a_merged.bin
esptool.py --chip esp32s3 -p <PORT_B> -b 460800 write_flash 0x0 esp32_b_merged.bin
```

## 8. Flipware Compatibility
- Flipware (`calvingunther66/flipware`) targets Flipper SDK API **88.5**.
- `lora_rf_suite.fap` is compiled against SDK API **88.2** (same major version 88, minor `88.2 <= 88.5`), so it loads directly on Flipware and stock firmware without any changes required in Flipware.

## 9. Radio coordination

Boards announce a LoRa send that ESP32-S3 A is about to request, and the other ESP32 pauses its passive survey until the hold expires. See [COORDINATION.md](COORDINATION.md). Power wiring is unchanged.
