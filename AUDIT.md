# flipboard — design & firmware audit

Audited 2026-12-26 against commit `58806cb`. Scope: the chip/perfboard plans in
`hardware/` and the firmware in `firmware/` (grokbot / `cursorgrok`'s work, tracked
in the AgentPages `devwork` room). Verdict: **the design is sound and internally
consistent, and the 2.4 GHz firmware is genuinely passive (scan-only, no attacks)**,
as the author claimed. Items below are fixes made, plus notes and open risks.

## What was verified locally
- **Flipper app compiles clean.** `firmware/flipper_app` built with `ufbt`
  (Target 7, API 87.1) with no warnings or errors. Note: the committed
  `lora_rf_suite.fap` was built against the Flipware fork's API **88.2**; the source
  is portable and also builds against stock API 87.1.
- **ESP32 images are valid ESP32-S3 builds.** `esptool image-info esp32_a.bin` →
  ESP32-S3, 16 MB flash, 6 segments, sane load addresses. `esp32_b.bin` matches.
- **Partition map fits flash exactly.** `partitions.csv`: ota_0 @0x20000 (5 MB),
  ota_1 @0x520000 (5 MB), spiffs @0xA20000 (6 MB) = 0x1000000 = 16 MB. Merge offsets
  in `build_all.sh` (bootloader 0x0, table 0x8000, app 0x20000) match the table.
- **Protocol framing is coherent** across the three implementations (common
  `protocol.h`, ESP `proto_uart.c`, Flipper app): `AA 55 dst src cmd seq len16
  payload crc16`, CRC-16/CCITT over `dst..payload`, length-bounded parser.

## Fixes applied in this audit
1. **`firmware/DESIGN.md`** — replaced the build-box `/workspace/flipper-boards/...`
   paths with repo-relative ones, and corrected the wiring-table reference from
   `plan-lora-inverted` to `plan-lora-power` (the firmware's pin map matches the
   power revision, not the inverted one).
2. **`firmware/esp32_node/build_all.sh`** — removed the hardcoded
   `/workspace/esp32-mesh/.esp-idf` and `cmake-venv` paths; it now honours an
   existing `$IDF_PATH` and sources `export.sh` only if `idf.py` isn't already on
   PATH, so it runs on any machine with ESP-IDF v5.x installed.

## Firmware notes (no change required, flagged for awareness)
- **Passive posture confirmed.** Wi-Fi survey uses `WIFI_SCAN_TYPE_PASSIVE`
  (listen-only, no probe requests). BLE survey uses `ble_gap_disc` with
  `params.passive = 1` (no SCAN_REQ). There is no deauth/beacon/inject path anywhere
  in the tree. Merging ESP32 Marauder changes this — see "Attack posture" below.
- **US channel range.** `rf_survey.c` scans ch 1–6 on A and **7–13** on B. Channels
  12–13 are receive-only/legal to listen to in the US but are outside the US TX set;
  harmless for passive listening but worth knowing if the split is ever reused for TX.
- **Node-B OTA path.** Flashing ESP32-S3 B over the Flipper works by tunnelling
  frames through A (`dispatch_rx_frame` forwards Flipper↔B and relays B's ACKs back).
  Correct, but it means a failed/interrupted A firmware makes B unreachable from the
  Flipper until A is re-flashed over USB-C.
- **First flash + LoRa boards need USB-C.** Correct and well-documented: EN, GPIO0/BOOT
  and the ROM UART are not wired to the Flipper, so the Flipper cannot flash a blank
  ESP32-S3 or any LoRa32 V3 board. Only UART-OTA updates of already-running A/B work.

## Reproducibility / supply-chain
- **Committed binaries are not locally reproducible yet.** `build_all.sh` needs
  ESP-IDF v5.x, which is not installed on this Mac (`idf.py` not found). The
  `firmware/artifacts/*.bin` are therefore opaque blobs for now — fine to flash, but
  they can't be rebuilt-and-diffed until ESP-IDF is set up. SHA-256 of the current
  artifacts is recorded in git; rebuild and compare once ESP-IDF is installed.
- The Flipper `.fap` **is** reproducible here via `ufbt` (see above). One snag: the
  app does `#include "protocol.h"`, which lives in `firmware/common/`; the `ufbt`
  build needs that header beside the source (or an include path to `common/`). The
  committed app and `firmware/flipper_app/protocol.h` are byte-identical copies of
  `firmware/common/protocol.h` — consider symlinking or an `fap_include_paths` entry
  so the two can't drift.

## Attack posture (relevant to the Marauder merge)
Today everything 2.4 GHz is passive. **ESP32 Marauder adds active capabilities**
(deauth, beacon/probe floods, packet injection). Per the owner's stated use —
personal networks and authorized pentesting only — that is a legitimate dual-use
addition, but it is a real change in what the device can emit. Keep Marauder on a
clearly-labelled board/firmware and only transmit against networks you own or are
authorized to test. The integration shipped in this repo — see `MARAUDER.md` and
`firmware/esp32_node/main/wifi_attack.c` (ESP32, needs an on-box ESP-IDF build) plus the
separate `marauder_rf.fap` (built & verified here).
