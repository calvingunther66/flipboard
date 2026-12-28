#include "board_link.h"
#include "coord_radio.h"
#include "protocol.h"
#include <string.h>

BoardLinkInterface board_link;

static HardwareSerial link_a(1);
static HardwareSerial link_b(2);

static proto_parser_t parser_a;
static proto_parser_t parser_b;

/* One slot dropped a send if A and B both queued text before MeshCore polled. */
#define PENDING_SLOTS 4
#define PENDING_TEXT_MAX 160
static uint8_t pending_q[PENDING_SLOTS][7 + PENDING_TEXT_MAX];
static size_t pending_len[PENDING_SLOTS];
static uint8_t pending_head = 0;
static uint8_t pending_count = 0;
static bool sync_needed = false;
static bool enabled = true;
static uint8_t seq_no = 1;

static const uint8_t MC_CMD_SEND_CHANNEL_TXT = 3;
static const uint8_t MC_CMD_SYNC_NEXT = 10;
static const uint8_t MC_RESP_CHANNEL = 8;
static const uint8_t MC_RESP_CHANNEL_V3 = 17;
static const uint8_t MC_PUSH_MSG_WAITING = 0x83;

static void write_both(const uint8_t* data, size_t len) {
  link_a.write(data, len);
  link_b.write(data, len);
}

static void send_frame(uint8_t dst, uint8_t cmd, const uint8_t* payload, uint16_t len) {
  proto_frame_t f;
  memset(&f, 0, sizeof(f));
  f.dst = dst;
  f.src = NODE_LORA_A;
  f.cmd = cmd;
  f.seq = seq_no++;
  f.len = len;
  if (payload && len) memcpy(f.payload, payload, len);
  uint8_t out[PROTO_MAX_FRAME];
  size_t n = proto_encode(&f, out, sizeof(out));
  if (n) write_both(out, n);
}

static void queue_channel_text(const uint8_t* text, uint16_t len) {
  if (len > PENDING_TEXT_MAX) len = PENDING_TEXT_MAX;
  if (pending_count >= PENDING_SLOTS) return;
  uint8_t slot = (uint8_t)((pending_head + pending_count) % PENDING_SLOTS);
  uint8_t* pending_cmd = pending_q[slot];
  pending_cmd[0] = MC_CMD_SEND_CHANNEL_TXT;
  pending_cmd[1] = 0; /* TXT_TYPE_PLAIN */
  pending_cmd[2] = 0; /* channel 0 */
  uint32_t ts = (uint32_t)(millis() / 1000);
  pending_cmd[3] = (uint8_t)(ts & 0xFF);
  pending_cmd[4] = (uint8_t)((ts >> 8) & 0xFF);
  pending_cmd[5] = (uint8_t)((ts >> 16) & 0xFF);
  pending_cmd[6] = (uint8_t)((ts >> 24) & 0xFF);
  memcpy(&pending_cmd[7], text, len);
  pending_len[slot] = 7 + len;
  pending_count++;
}

static void handle_board_frame(const proto_frame_t* f) {
  if (f->dst != NODE_LORA_A && f->dst != NODE_LORA_B && f->dst != NODE_ALL) return;
  if (f->cmd == CMD_LORA_SEND_TEXT && f->len > 0) {
    queue_channel_text(f->payload, f->len);
  } else if (f->cmd == CMD_PING) {
    const char* pong = "LoRa wrapper MeshCore";
    send_frame(f->src, CMD_PONG, (const uint8_t*)pong, (uint16_t)strlen(pong));
  }
}

static void poll_port(HardwareSerial& port, proto_parser_t& parser) {
  proto_frame_t frame;
  while (port.available() > 0) {
    uint8_t b = (uint8_t)port.read();
    if (proto_parser_feed(&parser, b, &frame)) {
      handle_board_frame(&frame);
    }
  }
}

void BoardLinkInterface::beginLinks() {
  proto_parser_init(&parser_a);
  proto_parser_init(&parser_b);
  link_a.begin(115200, SERIAL_8N1, 5, 4); /* RX GPIO5, TX GPIO4, to ESP32-S3 A */
  link_b.begin(115200, SERIAL_8N1, 7, 6); /* RX GPIO7, TX GPIO6, to ESP32-S3 B */
  enabled = true;
}

void BoardLinkInterface::enable() { enabled = true; }
void BoardLinkInterface::disable() { enabled = false; }
bool BoardLinkInterface::isEnabled() const { return enabled; }
bool BoardLinkInterface::isConnected() const { return enabled; }

size_t BoardLinkInterface::checkRecvFrame(uint8_t dest[]) {
  poll_port(link_a, parser_a);
  poll_port(link_b, parser_b);
  if (pending_count > 0) {
    size_t n = pending_len[pending_head];
    memcpy(dest, pending_q[pending_head], n);
    pending_head = (uint8_t)((pending_head + 1) % PENDING_SLOTS);
    pending_count--;
    return n;
  }
  if (sync_needed) {
    dest[0] = MC_CMD_SYNC_NEXT;
    sync_needed = false;
    return 1;
  }
  return 0;
}

static void emit_text(const char* text, size_t len) {
  if (len > 220) len = 220;
  send_frame(NODE_ESP32_A, CMD_LORA_RECV_TEXT, (const uint8_t*)text, (uint16_t)len);
  send_frame(NODE_ESP32_B, CMD_LORA_RECV_TEXT, (const uint8_t*)text, (uint16_t)len);
}

size_t BoardLinkInterface::writeFrame(const uint8_t src[], size_t len) {
  if (!src || len == 0) return 0;
  if (src[0] == MC_PUSH_MSG_WAITING) {
    sync_needed = true;
    return len;
  }
  if (src[0] == MC_RESP_CHANNEL_V3 && len > 11) {
    emit_text((const char*)&src[11], len - 11);
  } else if (src[0] == MC_RESP_CHANNEL && len > 8) {
    emit_text((const char*)&src[8], len - 8);
  }
  return len;
}

void BoardLinkInterface::announceTransmit(uint16_t hold_ms) {
  uint8_t p[RADIO_HOLD_PAYLOAD_LEN];
  p[0] = NODE_LORA_A;
  p[1] = RADIO_ACT_LORA_TX;
  p[2] = (uint8_t)(hold_ms & 0xFF);
  p[3] = (uint8_t)((hold_ms >> 8) & 0xFF);
  p[4] = 0;
  send_frame(NODE_ESP32_A, CMD_RADIO_HOLD, p, sizeof(p));
  send_frame(NODE_ESP32_B, CMD_RADIO_HOLD, p, sizeof(p));
  delay(40);
}

void BoardLinkInterface::announceTransmitDone() {
  uint8_t p[2] = { NODE_LORA_A, RADIO_ACT_LORA_TX };
  send_frame(NODE_ESP32_A, CMD_RADIO_RESUME, p, sizeof(p));
  send_frame(NODE_ESP32_B, CMD_RADIO_RESUME, p, sizeof(p));
}
