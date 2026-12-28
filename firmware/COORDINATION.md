# Radio coordination over the data pins

This is the scheme for Calvin's request that the boards tell each other over
data pins before a high-current radio action, so the others can drop to a
lower-power radio state until that action finishes.

Power wiring is unchanged. The USB-C cable still goes into ESP32-S3 A, A still
feeds B, and Flipper pin 1 still powers only the one LoRa32 V3.

The 2.4 GHz side of this firmware is passive survey only. This coordination
does not start, schedule, or extend any transmit attack.

## Links

Both ESP32-S3 boards have a direct framed UART to the one LoRa board.

| Link | ESP32 pins | LoRa pins |
|---|---|---|
| ESP32-S3 A | GPIO6 TX, GPIO7 RX | GPIO5 RX (J3 pin 16), GPIO4 TX (J3 pin 15) |
| ESP32-S3 B | GPIO6 TX, GPIO7 RX | GPIO7 RX (J3 pin 18), GPIO6 TX (J3 pin 17) |

LoRa GPIO6 and GPIO7 are header pins on J3. They are not the CP2102 USB serial
pins. Those are GPIO43 and GPIO44, and they stay unused.

The LoRa board runs a custom wrapper around MeshCore companion firmware, in
`firmware/lora_wrapper/`. Meshtastic and LoRaWAN are not on this wrapper path.
Both links use the board framing: `0xAA 0x55`, CRC16, at 115200.

## Who announces in advance

| Board | Can it announce before its own radio action? |
|---|---|
| LoRa32 V3 wrapper | Yes. Before the SX1262 starts a transmit, including acknowledgements, adverts, and forwards that MeshCore starts itself, the wrapper sends `CMD_RADIO_HOLD` to both ESP32 boards, waits 40 ms, then transmits. When that transmit finishes, or if it fails to start, it sends `CMD_RADIO_RESUME`. |
| ESP32-S3 A | Yes, for a send it is about to hand to the LoRa board. A pauses its own passive survey and sends `CMD_RADIO_HOLD` to B and to the Flipper, then waits 40 ms. The wrapper announces again immediately before the radio actually transmits. |
| ESP32-S3 B | B can send text straight to the LoRa board. B does not originate a hold. The wrapper's hold, sent before the SX1262 transmits, is what pauses A and B. |
| Flipper app | A text typed on the Flipper becomes `CMD_LORA_SEND_TEXT`. The app does not have to handle `CMD_RADIO_HOLD`. No Flipper firmware change is required. |

## Messages

| Command | Value | Payload |
|---|---|---|
| `CMD_RADIO_HOLD` | `0x60` | actor (1), action (1), hold_ms little-endian (2), flags (1) |
| `CMD_RADIO_RESUME` | `0x61` | actor (1), action (1). Releases a hold early. |

Actions:

- `RADIO_ACT_LORA_TX` (1): a LoRa transmit is about to start, or A is about to hand a transmit request to the LoRa board.
- `RADIO_ACT_LORA_RX_SEEN` (2): an ESP32 saw LoRa serial traffic after the fact. Flag bit 0, `RADIO_FLAG_BEST_EFFORT`, is set. This is a short extra pause, not an advance warning.

The wrapper's hold time is the estimated airtime plus 250 ms, at least 500 ms
and at most 8000 ms. A hold from A uses 3000 ms. Each ESP32 ends a hold when
resume arrives or when the hold time runs out, so a lost resume cannot leave a
board paused forever.

## What "low power" means here

The boards do not enter deep sleep. The UART links have to stay alive.

For the ESP32-S3 passive survey, low power means:

- Stop the in-progress Wi-Fi passive scan and do not start the next channel.
- Stop BLE passive discovery.
- Leave the Wi-Fi driver started and leave BLE advertising, and any phone connection, running.
- Remember the requested scan mode and restore it when the hold ends.

Passive scanning is receive. Pausing it lowers current toward idle-with-radio-on.
It does not stop BLE advertising or a BLE connection.

The wrapper does not put the LoRa radio to sleep while the ESP32s scan. Passive
survey does not transmit Wi-Fi probe requests.

## Power wiring

Coordination does not change the power wiring. Keep the USB-C cable on
ESP32-S3 A, A feeding B, and Flipper pin 1 feeding only the LoRa board.
Flipper-only power for all three boards is not part of this change. The current
estimates are not measurements from this board, and BLE advertising can still
use the ESP32 radio during a hold.

## Source

- `firmware/common/protocol.h` and `firmware/flipper_app/protocol.h`: `CMD_RADIO_HOLD`, `CMD_RADIO_RESUME`.
- `firmware/lora_wrapper/`: MeshCore wrapper, both UART links, hold before SX1262 transmit.
- `firmware/esp32_node/main/radio_coord.c`: hold, settle, timeout, and restore.
- `firmware/esp32_node/main/rf_survey.c`: pause and restore of the passive survey.
- `firmware/esp32_node/main/lora_bridge.c`: framed text to the wrapper on each ESP32's own LoRa UART.
