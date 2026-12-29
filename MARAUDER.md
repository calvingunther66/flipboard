# Marauder-lite integration

This adds an **active 2.4 GHz suite** to the dual-ESP32-S3 rig, forked/adapted from
ESP32 Marauder (MIT), on top of grokbot's passive survey + LoRa firmware — without any
rewiring vs `hardware/plan-lora-power/`.

> **Authorized use only.** Deauth, beacon spam and probe flooding are disruptive and
> transmitting them against networks you do not own or are not explicitly authorized to
> test may be illegal. This is built for personal networks and authorized pentesting.

## What was added

- **ESP32 firmware** (`firmware/esp32_node/main/wifi_attack.c`, `.h`): a light attack
  module beside the existing passive survey + LoRa bridges. Capabilities: broadcast
  **deauth** (per selected AP BSSID), **beacon spam** (random / rick-roll / joke SSIDs),
  **probe-request flood**, and passive **EAPOL/PMKID** capture. New protocol opcodes
  `0x50–0x54` in `firmware/common/protocol.h` (`CMD_ATK_*`) plus `rf_attack_type_t`.
- **Flipper app** (`firmware/flipper_app_marauder/`, built → `firmware/artifacts/marauder_rf.fap`):
  a separate, heavier app that scans APs, lets you pick targets, and drives the firmware
  over the same binary protocol on pins 13/14. `lora_rf_suite.fap` is **unchanged**.

## How it fits the existing design

- Board **A** stays the Flipper-facing router. Both A and B run the same firmware, so you
  can attack from both antennas (send to `NODE_ALL`) or target one board (`NODE_ESP32_A/B`).
- The attack module shares the one Wi-Fi driver with the passive survey. Starting an
  attack **stops the survey** and switches Wi-Fi to `APSTA` (needed to raw-TX on
  `WIFI_IF_AP`); stopping restores `STA`. Only one of {survey, attack} runs at a time
  on a given board.
- **No wiring change.** Same pins as `plan-lora-power`.

## Usage

1. The active suite is **off by default** — the shipped firmware and
   `firmware/artifacts/esp32_*.bin` are passive survey + LoRa only, with the attack
   object excluded from the build. To compile it in, enable
   `CONFIG_ENABLE_WIFI_ATTACK` in the node's menuconfig and rebuild/flash. That build
   is **unverified on ESP-IDF v5.x** (the raw-TX unlock collides with `libnet80211.a`
   at link; expect to resolve that before it builds). Only enable and transmit on
   networks you own or are explicitly authorized to test.
2. Copy `firmware/artifacts/marauder_rf.fap` to `SD:/apps/GPIO/` (alongside
   `lora_rf_suite.fap`).
3. **Marauder RF** → *Scan APs (passive)* → *Targets* (press OK to toggle) → *Attacks*.
   Beacon / Probe / PMKID need no targets; Deauth uses the selected APs.
4. *Stop* halts attack + scan.

## Build

- **Flipper app** — verified locally (Target 7, API 87.1):
  ```bash
  cd firmware/flipper_app_marauder && ufbt      # -> dist/marauder_rf.fap
  ```
  (`protocol.h` is copied beside the source; this SDK rejects `fap_include_paths`.)
- **ESP32 module** — part of `firmware/esp32_node`; excluded from the default build.
  Enable `CONFIG_ENABLE_WIFI_ATTACK` to compile `wifi_attack.c` in (needs ESP-IDF
  v5.x; unverified — the raw-TX unlock collides with `libnet80211.a` at link on v5.5.x).

## Provenance / license

Adapted from **ESP32 Marauder** by JustCallMeKoko (MIT). Attribution, license and the
pinned reference commit are in `firmware/vendor/ESP32Marauder/` (`NOTICE.md`, `LICENSE`).
The full upstream repo is not vendored — clone it if you want the original Arduino firmware.

## Status — verify on hardware before trusting it

- ⚠️ **`wifi_attack.c` has not been compiled here** (no ESP-IDF on this Mac). Build it
  on-box first; expect to fix small API mismatches.
- Validate the `STA → APSTA` switch and raw TX **coexisting with NimBLE** on the device.
- PMKID/EAPOL capture uses a heuristic ethertype-`0x888e` offset scan; verify against
  real handshakes and tune if needed.
- Deauth v1 is broadcast-from-BSSID; **targeted-station** deauth (sniff associated STAs
  first) is future work. Reason code is 0x0002.
- Channel set uses 1–14; US TX is 1–11 — keep to your region's channels.
