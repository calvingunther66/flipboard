# ESP32 Marauder — vendored attribution

The active 2.4 GHz suite in `firmware/esp32_node/main/wifi_attack.c` and the design of
the `marauder_rf` Flipper app are **adapted from ESP32 Marauder** by JustCallMeKoko.

- Upstream: https://github.com/justcallmekoko/ESP32Marauder
- License: MIT (see `LICENSE` in this directory)
- Pinned commit used as reference: `5534e2385089e5bf5ff97da027ffb46882b4e613`

Only small, self-contained pieces were adapted (not the whole firmware). Specifically,
from `esp32_marauder/WiFiScan.cpp` and `esp32_marauder/WiFiScan.h`:

- the raw-frame TX unlock `ieee80211_raw_frame_sanity_check()` (returns 0),
- the 26-byte deauth frame template and its src/BSSID fill pattern (`sendDeauthFrame`),
- the probe-request template + supported-rates tail (`sendProbeAttack`),
- the EAPOL/PMKID frame idea and the Rick-roll / joke SSID lists.

These were re-expressed as a standalone **ESP-IDF** module (upstream is Arduino/PlatformIO).
Standard 802.11 beacon layout is generic and not copied verbatim.

The full upstream repository is intentionally **not** vendored here; clone it from the URL
above if you want the original firmware. MIT only requires preserving this notice + license.
