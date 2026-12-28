# Passive Tracker / Locator

A **receive-only** direction-finding and discovery feature for the two ESP32-S3
nodes, driven from the Flipper app (or the BLE/USB CLI). It integrates the
*non-attack* ideas from ESP32-Marauder-style tools — discover what is around
you, pick a thing, and let the radios help you walk toward it — without any
transmitting-attack behaviour (no deauth, no beacon/probe spam, no injection).

Everything here uses only:

- Wi-Fi **promiscuous receive** (`esp_wifi_set_promiscuous`, RX callback) for
  per-packet RSSI, plus the normal **passive** scan (`WIFI_SCAN_TYPE_PASSIVE`)
  for AP discovery.
- BLE **passive** advert scanning (NimBLE `ble_gap_disc`, no scan requests).

The nodes never send a Wi-Fi or BLE frame for this feature. The SX1262 LoRa
radio is untouched except that the tracker honours the existing radio
coordination: it drops promiscuous/BLE RX while a LoRa transmit settles
(`CMD_RADIO_HOLD` → 40 ms → `CMD_RADIO_RESUME`), the same handshake the survey
uses.

## Capabilities

| Mode | What it does |
|------|--------------|
| **Find Wi-Fi AP** | Passive scan lists nearby access points (SSID, channel, RSSI, BSSID). |
| **Find Device (STA)** | Promiscuous sniff lists client stations (transmitter MACs) seen on air; if an AP is first set as target, only that AP's clients. |
| **Find BLE Device** | Passive advert scan lists BLE advertisers (name + MAC + RSSI). |
| **Locate** | Lock onto one chosen AP / station / BLE device and stream a live RSSI proximity meter. |
| **Channel Activity** | Per-channel packet-rate monitor (a quick "where is the air busy" view). |

## Dual-board split and the "lean" hint

The two nodes divide the 2.4 GHz band so they cover more at once and so their
two antennas give a crude left/right sense:

- **Node A** sweeps / listens on channels **1–6**.
- **Node B** sweeps/listens on channels **7–13**.

In **Locate** mode both boards tune to the *target's* channel and each reports
its own RSSI. The Flipper shows:

- a big proximity bar + dBm number from the **stronger** of the two boards,
- **peak-hold** (the best RSSI seen; press OK to reset),
- **WARMER / colder** vs a slow moving average (are you getting closer?),
- an **A ◄ / ► B lean** hint from the A-vs-B difference — if A reads
  noticeably stronger than B (or vice-versa), the target is toward that
  board's antenna. This is a coarse hint, not a calibrated bearing.
- **pps** (matching packets per second) and **age** (ms since last hit) so you
  can tell a live lock from a stale one.

## Protocol

New opcodes (non-attack block, `firmware/common/protocol.h`, mirrored to the
Flipper app):

| Cmd | Dir | Payload |
|-----|-----|---------|
| `CMD_TRACK_SET_TARGET` (0x70) | Flipper→ESP | `kind(1) channel(1) mac(6)` |
| `CMD_TRACK_START` (0x71) | Flipper→ESP | `mode(1)` = `rf_track_mode_t` |
| `CMD_TRACK_STOP` (0x72) | Flipper→ESP | — |
| `CMD_TRACK_UPDATE` (0x73) | ESP→Flipper | `board(1) rssi(i8) peak(i8) pps(1) age_ms(u16 LE)` |
| `CMD_TRACK_FOUND` (0x74) | ESP→Flipper | `kind(1) channel(1) rssi(i8) mac(6) name(≤24)` |

`kind`: 0 = Wi-Fi AP (BSSID), 1 = Wi-Fi station, 2 = BLE.
`mode`: 0 = Locate, 1 = Find AP, 2 = Find STA, 3 = Find BLE, 4 = Channel activity.

The Flipper addresses tracker commands to `NODE_ALL`, so both nodes act; each
tags its `CMD_TRACK_UPDATE`/`CMD_TRACK_FOUND` with its own node id as `board`.
Node B's frames reach the Flipper through Node A's existing forward path.

## Using it from the Flipper

**Main menu → Tracker / Locator**:

1. Pick a **Find** mode. A live list fills as things are heard (passive).
2. Scroll with **↑/↓**, press **OK** on a target. The app sends
   `CMD_TRACK_SET_TARGET` + `CMD_TRACK_START(LOCATE)` to both nodes and opens
   the live meter.
3. Walk around. The bar/dBm, WARMER-colder, and A/B lean guide you in.
   **OK** resets peak-hold; **Back** stops the tracker.
4. **Channel Activity** streams per-channel counts into the log view instead of
   a pick-list.

## Using it from BLE / USB CLI

```
/find ap        passive AP discovery
/find sta       passive station discovery
/find ble       passive BLE discovery
/find chan      channel-activity monitor
/track          stop the tracker
```

(Locking onto a specific target to get the Locate meter is driven from the
Flipper, which supplies the target MAC/channel via `CMD_TRACK_SET_TARGET`.)

## What this is not

This feature does not and will not transmit attack frames. The repository's
active-transmit module (`wifi_attack.c`) remains **compiled out by default**
(`CONFIG_ENABLE_WIFI_ATTACK`, off) and is unrelated to the tracker. See
`MARAUDER.md` for that separate, opt-in build.
