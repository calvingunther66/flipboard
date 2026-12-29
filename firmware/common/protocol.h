#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define PROTO_MAGIC_0 0xAA
#define PROTO_MAGIC_1 0x55
#define PROTO_MAX_PAYLOAD 512
#define PROTO_HEADER_SIZE 8
#define PROTO_CRC_SIZE 2
#define PROTO_MAX_FRAME (PROTO_HEADER_SIZE + PROTO_MAX_PAYLOAD + PROTO_CRC_SIZE)

#define FW_VERSION_STR "1.0.0"

typedef enum {
    NODE_FLIPPER = 0x00,
    NODE_ESP32_A = 0x01,
    NODE_ESP32_B = 0x02,
    NODE_LORA_A  = 0x03,
    NODE_LORA_B  = 0x04,
    NODE_ALL     = 0xFF,
} proto_node_t;

typedef enum {
    CMD_PING           = 0x01,
    CMD_PONG           = 0x02,
    CMD_LORA_SEND_TEXT = 0x10,
    CMD_LORA_RECV_TEXT = 0x11,
    CMD_LORA_SET_MODE  = 0x12,
    CMD_LORA_RAW       = 0x13,
    CMD_SCAN_START     = 0x20,
    CMD_SCAN_STOP      = 0x21,
    CMD_SCAN_RESULT    = 0x22,
    CMD_OTA_BEGIN      = 0x30,
    CMD_OTA_CHUNK      = 0x31,
    CMD_OTA_END        = 0x32,
    CMD_OTA_ACK        = 0x33,
    CMD_LOG_TEXT       = 0x40,
    /* Active 2.4 GHz ("Marauder-lite") suite. Authorized/own-network testing only. */
    CMD_ATK_ADD_TARGET = 0x50, /* payload: channel(1) + bssid(6) */
    CMD_ATK_CLEAR_TGTS = 0x51, /* clear target list */
    CMD_ATK_START      = 0x52, /* payload: type(1) + param(1) (rf_attack_type_t) */
    CMD_ATK_STOP       = 0x53,
    CMD_ATK_EVENT      = 0x54, /* ESP->Flipper: status / handshake / PMKID text line */

    /* Radio coordination on the existing UART links. See firmware/COORDINATION.md.
     * These frames never command the stock LoRa firmware. */
    CMD_RADIO_HOLD     = 0x60, /* payload: actor(1) + action(1) + hold_ms LE(2) + flags(1) */
    CMD_RADIO_RESUME   = 0x61, /* payload: actor(1) + action(1); release a hold early */

    /* Passive tracker / locator (receive-only; no transmit, no attack frames).
     * See firmware/TRACKER.md. */
    CMD_TRACK_SET_TARGET = 0x70, /* Flipper->ESP: kind(1) channel(1) mac(6) */
    CMD_TRACK_START      = 0x71, /* Flipper->ESP: mode(1) (rf_track_mode_t) */
    CMD_TRACK_STOP       = 0x72, /* Flipper->ESP: stop tracker, restore idle */
    CMD_TRACK_UPDATE     = 0x73, /* ESP->Flipper: board(1) rssi(1 int8) peak(1 int8) pps(1) age_ms LE(2) */
    CMD_TRACK_FOUND      = 0x74, /* ESP->Flipper: kind(1) channel(1) rssi(1 int8) mac(6) name(rest, <=24) */
} proto_cmd_t;

typedef enum {
    LORA_MODE_MESHTASTIC_TEXT  = 1,
    LORA_MODE_MESHTASTIC_PROTO = 2,
    LORA_MODE_MESHCORE         = 3,
    LORA_MODE_LORAWAN_AT       = 4,
} lora_mode_t;


#define RADIO_ACT_LORA_TX       1 /* we are about to hand a transmit request to the LoRa board */
#define RADIO_ACT_LORA_RX_SEEN  2 /* LoRa serial delivered traffic after the fact; possible reply TX */
#define RADIO_FLAG_BEST_EFFORT  0x01
#define RADIO_HOLD_PAYLOAD_LEN  5

typedef enum {
    SCAN_MODE_STOP        = 0,
    SCAN_MODE_WIFI        = 1,
    SCAN_MODE_BLE         = 2,
    SCAN_MODE_DUAL        = 3,
} rf_scan_mode_t;

/* Passive tracker target kinds and modes. All receive-only. */
typedef enum {
    TRACK_KIND_WIFI_AP  = 0, /* match a BSSID */
    TRACK_KIND_WIFI_STA = 1, /* match a client station MAC */
    TRACK_KIND_BLE      = 2, /* match a BLE advertiser MAC */
} rf_track_kind_t;

typedef enum {
    TRACK_MODE_LOCATE   = 0, /* lock to the set target and report live RSSI */
    TRACK_MODE_FIND_AP  = 1, /* discover nearby APs (for picking a target) */
    TRACK_MODE_FIND_STA = 2, /* discover client devices via passive promiscuous sniff */
    TRACK_MODE_FIND_BLE = 3, /* discover BLE advertisers */
    TRACK_MODE_CHAN_ACT = 4, /* per-channel activity monitor */
} rf_track_mode_t;

#define TRACK_NAME_MAX 24

#define ATK_MAX_TARGETS 16

typedef enum {
    ATK_DEAUTH          = 1, /* broadcast deauth from each selected AP's BSSID */
    ATK_BEACON_RANDOM   = 2, /* beacon spam, random SSIDs */
    ATK_BEACON_RICKROLL = 3, /* beacon spam, Rick Astley lyric SSIDs */
    ATK_BEACON_FUNNY    = 4, /* beacon spam, joke SSIDs */
    ATK_PROBE_FLOOD     = 5, /* probe-request flood for selected SSIDs */
    ATK_PMKID_HARVEST   = 6, /* passive EAPOL/PMKID capture, emit as hex */
} rf_attack_type_t;

typedef struct {
    uint8_t dst;
    uint8_t src;
    uint8_t cmd;
    uint8_t seq;
    uint16_t len;
    uint8_t payload[PROTO_MAX_PAYLOAD];
} proto_frame_t;

static inline uint16_t proto_crc16(const uint8_t* data, size_t len) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (int b = 0; b < 8; b++) {
            if (crc & 0x8000) {
                crc = (uint16_t)((crc << 1) ^ 0x1021);
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}

static inline uint32_t proto_crc32_update(uint32_t crc, const uint8_t* data, size_t len) {
    crc = ~crc;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) {
            crc = (crc & 1) ? ((crc >> 1) ^ 0xEDB88320U) : (crc >> 1);
        }
    }
    return ~crc;
}

static inline size_t proto_encode(const proto_frame_t* f, uint8_t* out, size_t out_cap) {
    if (!f || !out || f->len > PROTO_MAX_PAYLOAD) return 0;
    size_t total = PROTO_HEADER_SIZE + f->len + PROTO_CRC_SIZE;
    if (out_cap < total) return 0;
    out[0] = PROTO_MAGIC_0;
    out[1] = PROTO_MAGIC_1;
    out[2] = f->dst;
    out[3] = f->src;
    out[4] = f->cmd;
    out[5] = f->seq;
    out[6] = (uint8_t)(f->len & 0xFF);
    out[7] = (uint8_t)((f->len >> 8) & 0xFF);
    for (uint16_t i = 0; i < f->len; i++) {
        out[8 + i] = f->payload[i];
    }
    uint16_t crc = proto_crc16(&out[2], 6 + f->len);
    out[8 + f->len] = (uint8_t)(crc & 0xFF);
    out[9 + f->len] = (uint8_t)((crc >> 8) & 0xFF);
    return total;
}

typedef struct {
    uint8_t state;
    uint16_t idx;
    uint16_t expected_len;
    uint8_t buf[PROTO_MAX_FRAME];
} proto_parser_t;

static inline void proto_parser_init(proto_parser_t* p) {
    p->state = 0;
    p->idx = 0;
    p->expected_len = 0;
}

static inline bool proto_parser_feed(proto_parser_t* p, uint8_t byte, proto_frame_t* out) {
    switch (p->state) {
    case 0:
        if (byte == PROTO_MAGIC_0) {
            p->buf[0] = byte;
            p->state = 1;
        }
        return false;
    case 1:
        if (byte == PROTO_MAGIC_1) {
            p->buf[1] = byte;
            p->idx = 2;
            p->state = 2;
        } else if (byte == PROTO_MAGIC_0) {
            p->buf[0] = byte;
            p->state = 1;
        } else {
            p->state = 0;
        }
        return false;
    case 2:
        p->buf[p->idx++] = byte;
        if (p->idx == PROTO_HEADER_SIZE) {
            uint16_t len = (uint16_t)p->buf[6] | ((uint16_t)p->buf[7] << 8);
            if (len > PROTO_MAX_PAYLOAD) {
                p->state = 0;
                return false;
            }
            p->expected_len = (uint16_t)(PROTO_HEADER_SIZE + len + PROTO_CRC_SIZE);
            p->state = 3;
        }
        return false;
    case 3:
        p->buf[p->idx++] = byte;
        if (p->idx == p->expected_len) {
            uint16_t len = (uint16_t)p->buf[6] | ((uint16_t)p->buf[7] << 8);
            uint16_t rx_crc = (uint16_t)p->buf[8 + len] | ((uint16_t)p->buf[9 + len] << 8);
            uint16_t calc = proto_crc16(&p->buf[2], 6 + len);
            p->state = 0;
            if (rx_crc == calc) {
                out->dst = p->buf[2];
                out->src = p->buf[3];
                out->cmd = p->buf[4];
                out->seq = p->buf[5];
                out->len = len;
                for (uint16_t i = 0; i < len; i++) {
                    out->payload[i] = p->buf[8 + i];
                }
                return true;
            }
        }
        return false;
    default:
        p->state = 0;
        return false;
    }
}
