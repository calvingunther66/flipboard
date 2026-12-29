# MeshCore: BLE app + Flipper system at the same time

Design for making the one LoRa32 V3 board serve the **official MeshCore phone
app over BLE** *and* our **Flipper / ESP32 system over the wired UART links** at
the same time, from one MeshCore Companion Radio.

Status: **design only, not built.** Needs on-hardware bring-up when the LoRa
board arrives. No pin/wiring changes — this is firmware and protocol only.

## 1. Why this is an extension, not a reverse-engineering job

MeshCore upstream is **MIT-licensed**, and our wrapper already compiles against
the MeshCore source: `firmware/lora_wrapper/board_link.h` subclasses MeshCore's
`BaseSerialInterface` and `board_link.cpp` speaks the Companion Radio binary
protocol directly (`MC_CMD_SEND_CHANNEL_TXT=3`, `MC_CMD_SYNC_NEXT=10`,
`MC_RESP_CHANNEL=8`/`17`, `MC_PUSH_MSG_WAITING=0x83`). So we are modifying
firmware we already build, not black-boxing a binary.

**License obligation:** MIT permits modifying and redistributing a derived
binary, but the MeshCore copyright and MIT notice must travel with the source
and with any redistributed binary. Add the upstream `LICENSE` text (or a
`NOTICE`) under `firmware/lora_wrapper/`, and reference it next to the committed
`firmware/artifacts/lora_wrapper_meshcore*.bin`.

## 2. The core constraint: the companion session is 1:1 and stateful

The MeshCore Companion link is **not** a broadcast bus. It is a stateful
controller↔radio session:

- the controller sends commands and expects correlated responses;
- incoming mesh messages are held and delivered one at a time via a
  **message-waiting → `SYNC_NEXT` → deliver one** queue.

Our current `board_link.cpp` *is* that single controller, impersonated over the
wire: it injects `SEND_CHANNEL_TXT`, drains with `SYNC_NEXT`, and translates
`RESP_CHANNEL` back to `CMD_LORA_RECV_TEXT`.

**Therefore a naive "two equal companions" (BLE app + our board-link both as
controllers) breaks:** both would poll `SYNC_NEXT` against the same queue and
each would pop a *different subset* of waiting messages — the phone and the
Flipper would each see only part of the traffic. Config writes, contact sync,
and read-ACKs collide the same way. Do not do this.

## 3. Chosen architecture: BLE companion is primary, board-link is a tap

Make the two links **asymmetric**:

- **Phone app = the real companion, over BLE.** Stock, unmodified MeshCore BLE
  Companion behaviour: contacts, channels, config, OTA — full app support. The
  app owns the companion session and its `SYNC_NEXT` queue.
- **Flipper / ESP path = a tap, not a second companion.** Move our board-link
  glue *below* the companion-session layer, to the **mesh packet layer**:
  - **RX mirror:** when the radio receives a channel/text packet, emit a *copy*
    to the board-link as `CMD_LORA_RECV_TEXT`, independent of the app's
    `SYNC_NEXT` queue. The phone never loses a message to the mirror.
  - **TX inject:** when the Flipper sends (`CMD_LORA_SEND_TEXT`), inject the
    message into the mesh **send path** directly, rather than as a competing
    companion command. Optionally also surface Flipper-originated sends to the
    app as a locally-echoed sent message.

This gives both links what they need without fighting over one queue.

### Scope of the tap (v1)

- **In:** public **channel** text, both directions (receive-mirror + send-inject).
  This is what the Flipper UI already models (`CMD_LORA_SEND_TEXT` /
  `CMD_LORA_RECV_TEXT`).
- **Out of scope for v1:** private/contact DMs, contact sync, config, and OTA
  from the Flipper side — those stay app-only, because they are the stateful
  flows that do not survive a second controller. The Flipper can still *see*
  channel traffic; it just is not a full MeshCore client.

## 4. Where the tap hooks in (to be confirmed against upstream source)

Target the mesh dispatch, not the companion serial layer:

- **RX:** the point where the Companion firmware decides a received packet is a
  channel/text message and enqueues it for the app. Add a side-call there that
  also formats `CMD_LORA_RECV_TEXT` and hands it to `board_link` for the A and B
  UARTs. (`board_link.cpp` already frames and writes to both links via
  `write_both()`.)
- **TX:** the function the Companion uses to originate a channel text message on
  the mesh. Call it from a board-link receive handler when a `CMD_LORA_SEND_TEXT`
  frame arrives, reusing the same path the app's `SEND_CHANNEL_TXT` would reach.
- **Radio coordination:** keep the existing `CMD_RADIO_HOLD` / `CMD_RADIO_RESUME`
  handshake (see `firmware/COORDINATION.md`) so the ESP32 2.4 GHz radios quiet
  during a LoRa transmit. BLE activity on the LoRa board is on the 2.4 GHz side
  of *that* chip; confirm BLE/LoRa coexistence timing on-hardware (MeshCore
  already runs BLE+LoRa concurrently, so this is a tuning check, not a blocker).

Exact function/class names are to be filled in from the upstream Companion
source during bring-up.

## 5. Build / toolchain

- MeshCore builds under **PlatformIO (Arduino framework)**, not ESP-IDF. Our
  `lora_wrapper/` is already Arduino-style (`HardwareSerial`, `millis()`), so it
  ports in as a component of a PlatformIO project targeting the **Heltec
  WiFi LoRa 32 V3** (ESP32-S3 + SX1262).
- Only the **LoRa board** firmware moves to PlatformIO. The two ESP32-S3 nodes
  stay ESP-IDF; nothing about their build changes.
- Resource budget on the Heltec V3: BLE (NimBLE) + SX1262 (SPI) + OLED (I2C) is
  the stock Companion-BLE load; we add the two hardware UARTs to A and B. The
  ESP32-S3 has the peripherals to spare.

## 6. Chip / wiring note

No wiring changes. The LoRa board keeps the same UART pins:
`A GPIO6/7 ↔ LoRa GPIO5/4`, `B GPIO6/7 ↔ LoRa GPIO7/6`, LoRa 5V from Flipper
pin 1, per `hardware/plan-lora-single/`. BLE needs no pins — it uses the
LoRa board's own 2.4 GHz radio and antenna.

## 7. Open questions for bring-up

1. Does the upstream Companion firmware expose a clean mesh-layer RX hook, or do
   we tap inside the packet dispatcher? (Read the Companion example source.)
2. For TX inject, is there a public "send channel message" entry point reusable
   outside the companion-command handler?
3. BLE + LoRa + dual-UART timing under load — does the `RADIO_HOLD` window need
   widening when BLE is active?
4. Should Flipper-originated sends echo into the app's sent-message view, or stay
   invisible to the app? (UX decision.)

## 8. Prior art

Community "dual-mode" MeshCore forks exist; `tek126/MeshCore-dualmode` was
reviewed (findings in section 9). Short version: it does **not** solve the
shared-companion-session problem — it avoids it with a boot-time switch — so our
tap design in section 3 stands as the right approach. Two of its techniques are
still worth borrowing.

## 9. Dual-mode fork findings (`tek126/MeshCore-dualmode`)

Reviewed from the repo README and the `dualmode` / `companion_radio` example
docs (source files not read line-by-line). MIT-licensed, same as upstream;
based on MeshCore v1.18.0; built with PlatformIO (Arduino framework).

**What its "dual mode" actually is:** "one device, one flash, two jobs" — a
BLE companion and a repeater are both *compiled into one image*, but only **one
runs per boot**. A launcher (`examples/dualmode/main.cpp`) owns the real
`setup()/loop()`, reads a mode flag from a `/dualmode` file in internal flash,
and dispatches to `cmp_*` or `rpt_*`. Pressing the user button five times flips
the flag and reboots. So it is companion-**or**-repeater, never both live at
once — it never runs two controllers against one companion session, which is
exactly the conflict our board needs to handle. **It does not answer the
`SYNC_NEXT`/two-controller question**; it designs around it.

**Techniques worth borrowing:**

1. **The `DUALMODE` compose/rename pattern.** Under `-D DUALMODE`, each example's
   entry points are renamed (`cmp_setup()/cmp_loop()`, `rpt_setup()/rpt_loop()`),
   and a `dualmode_rename.h` renames colliding globals (`MyMesh`/`UITask` →
   `RptMesh`/`RptUITask`) so two MeshCore apps link into one binary without
   symbol clashes. If we ever want the LoRa board to carry more than one MeshCore
   personality, this is the clean way to compose them. For our v1 (single
   companion + tap) we do **not** need it, but it is the reference if scope grows.
2. **Radio-quiescence gating.** Their Meshtastic-presence engine changes the
   radio "only between packets" and "waits while the mesh has queued or
   in-progress work." That is the same discipline our tap's TX-inject must follow:
   only hand a Flipper-originated send to the mesh at a safe point, and keep the
   existing `RADIO_HOLD` window. Confirms section 4's coordination note.

**Fit notes / cautions:**

- Its documented ESP32-S3 target is **Heltec V4**, not the **V3** we use
  (`heltec_v4_dualmode_...`). Upstream MeshCore supports V3 directly, so this is
  just a reminder to select the **V3** environment, not the fork's V4 one.
- The companion side is BLE-only there ("a BLE companion has no serial console";
  serial CLI is repeater-side). That reinforces that a *serial* controller
  alongside BLE is not a stock capability — our board-link tap is genuinely new
  glue we add, not something the fork already provides.
- Not read: `examples/dualmode/main.cpp` and the companion `MyMesh` source, which
  would show the exact RX enqueue / TX send entry points we need for the tap.
  That is the first thing to read in the upstream Companion source at bring-up.
