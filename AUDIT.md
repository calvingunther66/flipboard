# flipboard — design & firmware audit

Audited 2026-12-28 against commit `9b1f908` (the move to **one** LoRa32 V3 board
plus the MeshCore wrapper). Scope: the perfboard plan in
`hardware/plan-lora-single/` and the firmware in `firmware/`. Verdict: **the design
is sound and internally consistent, the one-LoRa-board move is reflected
end-to-end, and the 2.4 GHz firmware is still genuinely passive (scan-only, no
attacks in the base suite).** Items below are what was verified, the cleanups
applied in this pass, and open notes.

## Topology as built

Two Lonely Binary ESP32-S3 boards (A, B) and **one** Heltec-style LoRa32 V3.
The Flipper UART reaches only A. The LoRa board has **two independent
point-to-point UART links**, one to each ESP32 — not a shared bus — so no pin is
driven by two masters:

- A GPIO6(TX)→LoRa GPIO5(RX, J3-16); LoRa GPIO4(TX, J3-15)→A GPIO7(RX)
- B GPIO6(TX)→LoRa GPIO7(RX, J3-18); LoRa GPIO6(TX, J3-17)→B GPIO7(RX)

The LoRa board runs the MeshCore wrapper (`firmware/lora_wrapper/`), which speaks
the board framing on both links. Both ESP32 boards open a LoRa UART and send text
on their own link. The wrapper fans received text out to both; **only A forwards
it to the Flipper**, B shows it on its own BLE/USB — so no double-print.

## What was verified

- **Wiring diagram ↔ firmware match.** `hardware/plan-lora-single/schematic.png`
  and `flipper-esp32-lora-perfboard-plan.md` agree pin-for-pin with `board_pins.h`,
  `lora_wrapper/board_link.cpp` (`link_a` rx=5/tx=4, `link_b` rx=7/tx=6),
  `DESIGN.md §2`, and `COORDINATION.md`.
- **Pin choice is valid on the Heltec V3.** Per the vendor pinout
  (`hardware/plan-lora/refs/v32.txt`), GPIO4/5/6/7 = J3 pins 15–18, all free
  ADC/TOUCH pins — not strapping pins, not the SX1262/OLED lines, and correctly
  **not** the CP2102 USB serial pins (GPIO43/44, left unused).
- **Protocol framing is coherent** across all four copies (`common`,
  `flipper_app`, `flipper_app_marauder`, `lora_wrapper`): `AA 55 dst src cmd seq
  len16 payload crc16`, CRC-16/CCITT `0x1021`, 512-byte max payload. `common` and
  `flipper_app` `protocol.h` are byte-identical; node/radio/command defs match the
  wrapper copy.
- **Both boards init the LoRa UART** unconditionally (`lora_bridge_init` in
  `app_main`); B sends via its own direct link (`lora_send_frame` →
  `LORA_UART_NUM`), not through A.
- **Backward compatibility.** Frames addressed to the old `NODE_LORA_B` id are
  accepted by the wrapper and by A's receive path and delivered to the single
  board, so an older sender does not disappear.
- **Radio coordination is safe.** Before every SX1262 transmit the wrapper holds
  both ESP32s (40 ms settle) and sends resume on finish/fail; A also pre-holds a
  send it is about to hand over. Each board self-releases on timeout
  (`radio_coord.c`), so a lost resume cannot wedge a board. The 2.4 GHz side is
  passive survey only; coordination starts no transmit.
- **Passive posture confirmed** in the base suite. Wi-Fi survey uses
  `WIFI_SCAN_TYPE_PASSIVE`; BLE survey uses `ble_gap_disc` with `passive = 1`. The
  optional ESP32 Marauder active suite is a separate, clearly-labelled firmware
  (`wifi_attack.c`, `marauder_rf.fap`) — see `MARAUDER.md`.
- **Console freed for UART0 remap.** `sdkconfig.defaults` routes the console to
  USB-Serial-JTAG (`CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y`,
  `CONFIG_ESP_CONSOLE_SECONDARY_NONE=y`), so A can remap UART0 from GPIO43/44 to
  GPIO6/7.

## Power

As audited: the one USB-C cable powers A; A's 5V pin feeds B; Flipper pin 1 (5 V)
feeds the LoRa board only. Added 2026-12-29, after this audit: a removable jumper,
JP1, can join the two 5 V nets so Flipper pin 1 powers all three boards. It must be
off whenever USB is plugged into a board. With JP1 off, the wiring is as audited. The plan correctly forbids feeding
the LoRa board from A's 5V pin, since A's Schottky-dropped ~4.6 V is below Heltec's
4.7 V minimum.

## Cleanups applied in this pass

1. **`board_pins.h`** — removed the now-unused `HAS_LOCAL_LORA` and
   `LOCAL_LORA_NODE_ID` macros. They were referenced nowhere, and their role-B
   values (`0`, `NODE_LORA_B`) had become misleading: B does have a direct LoRa
   link, and the board self-IDs as `NODE_LORA_A` on both links.
2. **`proto_uart.c`** — on B, `proto_uart_send` no longer tunnels
   `NODE_LORA_A`/`NODE_LORA_B` frames to A. B reaches the LoRa board on its own
   UART via `lora_bridge`; the old branch was dead but would have misrouted had any
   future B code addressed the board through `proto_uart`.
3. **`radio_coord.c`** — removed a redundant nested `#ifdef CONFIG_NODE_ROLE_A`
   in `send_hold` whose `#else` branch was unreachable (the function is already
   A-only).

The three changes above are comment/structure cleanups with **no change to emitted
behavior**.

4. **Build system now matches the shipped artifacts (`main/CMakeLists.txt`,
   `main/main.c`, `Kconfig.projbuild`).** The committed `esp32_a/b` binaries are
   passive (the active-suite object is excluded — verified: none of
   `wifi_attack.c`'s distinctive strings appear in them), but `CMakeLists.txt`
   compiled `wifi_attack.c` unconditionally, which (a) does not link on ESP-IDF
   v5.5.1 — the `ieee80211_raw_frame_sanity_check` raw-TX unlock collides with
   `libnet80211.a` — and (b) would have produced an attack-capable image, not the
   passive one that is committed. `wifi_attack.c` is now gated behind
   `CONFIG_ENABLE_WIFI_ATTACK` (**default off**), so the default build is passive,
   links cleanly, and reproduces what ships. The active suite stays an explicit,
   unverified opt-in (see `MARAUDER.md`).

## Open notes (no change required)

- **US channel range.** B's passive survey scans ch 7–13; ch 12–13 are
  listen-only-legal in the US — harmless for passive RX, but do not reuse that
  split for TX.
- **Node-B OTA path.** Flashing B over the Flipper tunnels through A; a
  failed/interrupted A firmware makes B unreachable from the Flipper until A is
  re-flashed over USB-C.
- **First flash + LoRa board need USB-C.** EN, GPIO0/BOOT and the ROM UART are not
  wired to the Flipper, so it cannot flash a blank ESP32-S3 or the LoRa32 V3. Only
  UART-OTA updates of an already-running A/B work.

## Reproducibility

- **ESP32 artifacts rebuilt.** `esp32_a/b{,_bootloader,_merged}.bin` were rebuilt
  from current source with ESP-IDF **v5.5.1** (`build_all.sh`, default/passive
  config). The build now includes the passive tracker/locator module
  (`rf_tracker.c`, receive-only); images are confirmed still passive (zero
  distinctive attack strings) and carry the tracker. The partition tables remain
  byte-identical (deterministic); the app/bootloader/merged images changed.
- **`lora_rf_suite.fap` rebuilt** with stock `ufbt` (Target 7 / API 88.2) to add the
  Tracker/Locator UI. `marauder_rf.fap` was **not** rebuilt (its source was untouched).
- **SHA-256 of every artifact is recorded** in
  `firmware/artifacts/SHA256SUMS.txt`. Regenerate with
  `cd firmware/artifacts && sha256sum * > SHA256SUMS.txt` after any rebuild.
- The Flipper app `#include "protocol.h"` is a byte-identical copy of
  `firmware/common/protocol.h`; consider a symlink or an `fap_include_paths` entry
  so the two can't drift.
