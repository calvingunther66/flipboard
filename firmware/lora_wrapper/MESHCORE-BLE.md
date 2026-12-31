# MeshCore: BLE app + Flipper system at the same time

Design for making the one LoRa32 V3 board serve the **official MeshCore phone
app over BLE** *and* our **Flipper / ESP32 system over the wired UART links** at
the same time, from one MeshCore Companion Radio.

Status: **implemented; compiles and links. Not yet run on a board.** BLE, LoRa and
UART behaviour is unverified until the steps in [BRINGUP.md](BRINGUP.md) are done.
The build output is in [BUILD-LOG.txt](BUILD-LOG.txt). No pin/wiring changes — this
is firmware and protocol only.

## 1. Why this is an extension, not a reverse-engineering job

MeshCore upstream is **MIT-licensed**, and its source (v1.19.0) is vendored in
`firmware/vendor/MeshCore/`. Our wrapper already compiled against it before this
change: `board_link` subclassed MeshCore's `BaseSerialInterface` and spoke the
Companion Radio binary protocol. So we are modifying firmware we already build, not
black-boxing a binary.

**License obligation:** MIT permits modifying and redistributing a derived
binary, but the MeshCore copyright and MIT notice must travel with the source
and with any redistributed binary. The upstream text is in
`firmware/lora_wrapper/LICENSE.MeshCore`, and next to the committed binaries as
`firmware/artifacts/lora_wrapper_meshcore.LICENSE`.

## 2. The core constraint: the companion session is 1:1 and stateful

The MeshCore Companion link is **not** a broadcast bus. It is a stateful
controller↔radio session:

- the controller sends commands and expects correlated responses;
- incoming mesh messages are held and delivered one at a time via a
  **message-waiting → `SYNC_NEXT` → deliver one** queue.

The previous `board_link.cpp` *was* that single controller, impersonated over the
wire: it injected `SEND_CHANNEL_TXT`, drained with `SYNC_NEXT`, and translated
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
    companion command.
  - **Echo:** a node does not receive its own transmissions, so each side is told
    what the other one sent on Public. See section 4.

This gives both links what they need without fighting over one queue.

### Scope of the tap (v1)

- **In:** public **channel** text, both directions (receive-mirror + send-inject).
  This is what the Flipper UI already models (`CMD_LORA_SEND_TEXT` /
  `CMD_LORA_RECV_TEXT`).
- **Out of scope for v1:** private/contact DMs, contact sync, config, and OTA
  from the Flipper side — those stay app-only, because they are the stateful
  flows that do not survive a second controller. The Flipper can still *see*
  channel traffic; it just is not a full MeshCore client.

## 4. Where the tap hooks in

Paths are under `firmware/vendor/MeshCore/`. Every hook is inside
`#ifdef FLIPBOARD_BOARD_LINK`, so upstream's own environments build unchanged.

### RX mirror

A received channel text goes through these functions, all on the Arduino loop task:

| Step | Function | File |
|---|---|---|
| Read the packet from the SX1262 | `Dispatcher::checkRecv()` → `processRecvPacket()` | `src/Dispatcher.cpp` |
| Drop duplicates, find the channel key, check the MAC, decrypt | `Mesh::onRecvPacket()`, case `PAYLOAD_TYPE_GRP_TXT` | `src/Mesh.cpp` |
| Split text messages from data | `BaseChatMesh::onGroupDataRecv()` | `src/helpers/BaseChatMesh.cpp` |
| **Queue for the app** | **`MyMesh::onChannelMessageRecv()`** | `examples/companion_radio/MyMesh.cpp` |

`MyMesh::onChannelMessageRecv()` is the hook. It builds the `RESP_CODE_CHANNEL_MSG_RECV`
frame, calls `addToOfflineQueue()` (the queue `SYNC_NEXT` pops) and sends the app the
`PUSH_CODE_MSG_WAITING` tickle. After all of that, the tap calls
`board_link.mirrorText(text)`, which writes `CMD_LORA_RECV_TEXT` to both UARTs. It never
reads or changes the app's queue. The text is `sender: message`, the same as before.

### TX inject

The app's `CMD_SEND_CHANNEL_TXT_MSG` is handled in `MyMesh::handleCmdFrame()`, which
calls the public method
**`BaseChatMesh::sendGroupMessage(timestamp, channel, sender_name, text, len)`**. That
builds and encrypts the packet, then queues it through `MyMesh::sendFloodScoped()` →
`Mesh::sendFlood()`.

A `CMD_LORA_SEND_TEXT` frame reaches the same `sendGroupMessage()` through a new
`MyMesh::injectPublicChannelText()`. No companion command or response is involved, so
the app sees no stray `OK` or `ERR` frames. `main.cpp` connects the two: it passes the
method to `board_link.begin()` and calls `board_link.poll()` once per loop.

### Echoes: each side sees the other's sends

| Sent from | Shown on | How |
|---|---|---|
| Flipper, A or B | Phone app | `MyMesh::echoBoardSendToApp()` adds a channel message to the app's offline queue, as if it had been received |
| Phone app, on Public | Flipper, A and B | `MyMesh::echoAppSendToBoards()` calls `board_link.mirrorText()` |

Both read `<this node's name>: text`, cut to the length that went on the air. An echo
means the send was queued for the radio, not that anyone received it. A refused send is
not echoed. If the app's queue is full, the echo to the app is dropped, so it never
pushes out a received message.

**Limit in the app:** the companion protocol has no way to say "this was sent from
elsewhere". The app gets a Flipper send as an incoming message from this node's own
name, so it will probably show it on the received side and may notify. How the app
really displays it needs checking on a phone.

**Safe point:** the inject only queues a packet, between mesh loop passes.
`Dispatcher::checkSend()` still decides when it goes out, after any receive or transmit
in progress, the channel-busy check and the airtime budget.

### Radio coordination

Unchanged in meaning. `CoordSX1262Wrapper` (`coord_radio.cpp`) sends `CMD_RADIO_HOLD`
before every SX1262 transmit, whether it came from the app, the Flipper or MeshCore
itself, and `CMD_RADIO_RESUME` after. The 40 ms settle time now starts when the hold
frame has left the UART, because mirrored text can be queued ahead of it.

### Decisions and differences from the original design

1. **"Public channel" means the Public channel key**, not "any channel" or "channel 0".
   Private and hashtag channels the user adds in the app are not mirrored. ESP32-S3 B
   repeats received text to its own phone link, so mirroring them would send private
   traffic there. If the user deletes Public in the app, the Flipper gets
   `(not sent: no Public channel)`.
2. **Refused sends are reported** to the board that asked, as a `CMD_LORA_RECV_TEXT`
   starting `(not sent: ...)`. The Flipper logs its text as sent before the LoRa board
   has seen it, so a silent drop would look like success. A send is refused as
   `radio busy` when 4 packets are already waiting, which leaves most of MeshCore's
   16-packet pool to the app and the mesh.
3. **Flipper sends use the node's default flood scope.** The scope the app sets for its
   own sends is session state, so the tap does not inherit it.
4. **Timestamps come from the node clock.** The old glue used seconds since boot. The
   clock is right once the phone app has connected and set it.
5. **GPS support is compiled out.** This was a bug in the previous wrapper build: the
   Heltec V3 variant gives the GPS driver `Serial1`, which is UART1, the same UART as
   link A. `sensors.begin()` ran after the links opened and moved UART1 to GPIO47/48 at
   9600 baud, which cuts link A, the only path to the Flipper. The build now fails with
   an `#error` if GPS is enabled.
6. **WiFi companion is compiled out.** Upstream's BLE build also accepts the app over
   WiFi once it is configured. That would be a second controller on the one session.
7. **The first-boot radio setting is MeshCore's USA/Canada preset** (910.525 MHz,
   BW 62.5, SF7, CR5) instead of upstream's 869.618 MHz SF8, because the board and
   antenna are 915 MHz parts. The app can change it, and the change is saved.
8. **Low-battery shutdown is compiled out.** The plan forbids a battery on this board,
   and upstream's BLE build powers off when the battery pin reads under 3.4 V.

## 5. Build / toolchain

- MeshCore builds under **PlatformIO (Arduino framework)**, not ESP-IDF. Only the
  **LoRa board** uses it. The two ESP32-S3 nodes stay ESP-IDF.
- `firmware/lora_wrapper/platformio.ini` defines the environment `flipboard_lora_ble`,
  for the **Heltec WiFi LoRa 32 V3**. It replaces `Heltec_v3_flipboard_wrapper`, which
  was in the vendored `platformio.ini` and used the two-controller scheme.
- Build with `firmware/lora_wrapper/build.sh`. Do not pass `-v`: PlatformIO 6 fails
  printing one of its own commands in verbose mode.
- `firmware/lora_wrapper/test/run.sh` tests the UART framing, mirror, inject and hold
  frames on the host. It also runs MeshCore's real `MyMesh` on two simulated nodes and
  checks who sees which message: mirror, inject, echoes, private channels, a full app
  queue and a busy radio. It does not cover BLE, RF, timing or the phone app. Run
  `build.sh` first, because the test uses the libraries it fetches.

| Build | RAM | Flash |
|---|---|---|
| Upstream `Heltec_v3_companion_radio_ble` | 195,092 bytes (59.5%) | 1,679,425 bytes (50.2%) |
| `flipboard_lora_ble` | 174,668 bytes (53.3%) | 1,284,897 bytes (38.4%) |

Ours is smaller because it has no WiFi or GPS. RAM is static use only. MeshCore's
ESP32 BLE uses the Bluedroid stack, not NimBLE, and it allocates more at run time.

## 6. Chip / wiring note

No signal wiring changes. The LoRa board keeps the same UART pins:
`A GPIO6/7 ↔ LoRa GPIO5/4`, `B GPIO6/7 ↔ LoRa GPIO7/6`, LoRa 5V from Flipper
pin 1, per `hardware/plan-lora-single/`. BLE needs no pins — it uses the
LoRa board's own 2.4 GHz radio and antenna.

## 7. Open questions

1. ~~Is there a clean mesh-layer RX hook?~~ Yes, `MyMesh::onChannelMessageRecv()`.
2. ~~Is there a reusable "send channel message" entry point?~~ Yes,
   `BaseChatMesh::sendGroupMessage()`, which is public.
3. **Needs hardware:** BLE + LoRa + two UARTs under load. Does the `RADIO_HOLD` window
   need widening when BLE is active? See BRINGUP.md, step 7.
4. ~~Should Flipper sends show up in the phone app, and phone sends on the Flipper?~~
   Yes, both. See "Echoes" in section 4.
5. **Needs hardware:** how the phone app displays an echoed Flipper send. See
   BRINGUP.md, step 5.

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
- Not read: `examples/dualmode/main.cpp`. The entry points we needed came from the
  vendored upstream source instead (section 4).
