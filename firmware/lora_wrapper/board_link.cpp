#include "board_link.h"
#include "protocol.h"
#include <Arduino.h>
#include <driver/uart.h>
#include <string.h>

/* The variant's GPS driver opens Serial1, which is the same UART1 as link A, and would
 * re-pin it to GPIO47/48 at 9600 baud. This board has no GPS. */
#if ENV_INCLUDE_GPS
#error "FLIPBOARD_BOARD_LINK needs UART1 for link A: build without ENV_INCLUDE_GPS"
#endif

#if FLIPBOARD_TAP_DEBUG
#define TAP_LOG(...) Serial.printf("TAP: " __VA_ARGS__)
#else
#define TAP_LOG(...) do { } while (0)
#endif

#define LINK_BAUD      115200
#define LINK_BUF_SIZE  1024 /* rides out a blocked loop (OLED refresh, flash write) */
#define SETTLE_MS      40   /* time for the ESP32s to quiet their 2.4 GHz radios */
#define TEXT_MAX       220

BoardLink board_link;

static HardwareSerial link_a(1);
static HardwareSerial link_b(2);

static proto_parser_t parser_a;
static proto_parser_t parser_b;

static board_link_send_fn send_text_fn = NULL;
static uint8_t seq_no = 1;

static void write_both(const uint8_t* data, size_t len) {
  link_a.write(data, len);
  link_b.write(data, len);
}

static void send_frame(uint8_t dst, uint8_t cmd, const uint8_t* payload, uint16_t len) {
  static proto_frame_t f; /* static: over 500 bytes, and only the loop task sends */
  f.dst = dst;
  f.src = NODE_LORA_A;
  f.cmd = cmd;
  f.seq = seq_no++;
  f.len = len;
  if (payload && len) memcpy(f.payload, payload, len);
  static uint8_t out[PROTO_MAX_FRAME];
  size_t n = proto_encode(&f, out, sizeof(out));
  if (n) write_both(out, n);
}

static void handle_send_text(const proto_frame_t* f) {
  const char* text = (const char*)f->payload;
  size_t len = strnlen(text, f->len);
  if (len == 0 || !send_text_fn) return;

  const char* err = send_text_fn(text, len);
  TAP_LOG("inject from node %u, %u bytes: %s\n", f->src, (unsigned)len, err ? err : "queued");
  if (err) {
    /* The Flipper has already logged this text as sent, so tell the sender it was not. */
    char note[80];
    int n = snprintf(note, sizeof(note), "(not sent: %s)", err);
    if (n >= (int)sizeof(note)) n = sizeof(note) - 1;
    send_frame(f->src, CMD_LORA_RECV_TEXT, (const uint8_t*)note, (uint16_t)n);
  }
}

static void handle_board_frame(const proto_frame_t* f) {
  if (f->dst != NODE_LORA_A && f->dst != NODE_LORA_B && f->dst != NODE_ALL) return;
  if (f->cmd == CMD_LORA_SEND_TEXT) {
    handle_send_text(f);
  } else if (f->cmd == CMD_PING) {
    const char* pong = "LoRa wrapper MeshCore";
    send_frame(f->src, CMD_PONG, (const uint8_t*)pong, (uint16_t)strlen(pong));
  }
}

static void poll_port(HardwareSerial& port, proto_parser_t& parser) {
  static proto_frame_t frame;
  /* Bounded by what is buffered now, so a busy link cannot starve the mesh loop. */
  for (int n = port.available(); n > 0; n--) {
    if (proto_parser_feed(&parser, (uint8_t)port.read(), &frame)) {
      handle_board_frame(&frame);
    }
  }
}

static void open_link(HardwareSerial& port, int rx_pin, int tx_pin) {
  port.setRxBufferSize(LINK_BUF_SIZE);
  port.setTxBufferSize(LINK_BUF_SIZE);
  port.begin(LINK_BAUD, SERIAL_8N1, rx_pin, tx_pin);
}

void BoardLink::begin(board_link_send_fn on_send_text) {
  send_text_fn = on_send_text;
  proto_parser_init(&parser_a);
  proto_parser_init(&parser_b);
  open_link(link_a, 5, 4); /* RX GPIO5, TX GPIO4, to ESP32-S3 A */
  open_link(link_b, 7, 6); /* RX GPIO7, TX GPIO6, to ESP32-S3 B */
}

void BoardLink::poll() {
  poll_port(link_a, parser_a);
  poll_port(link_b, parser_b);
}

void BoardLink::mirrorText(const char* text) {
  size_t len = strnlen(text, TEXT_MAX);
  if (len == 0) return;
  TAP_LOG("mirror %u bytes\n", (unsigned)len);
  send_frame(NODE_ESP32_A, CMD_LORA_RECV_TEXT, (const uint8_t*)text, (uint16_t)len);
  send_frame(NODE_ESP32_B, CMD_LORA_RECV_TEXT, (const uint8_t*)text, (uint16_t)len);
}

void BoardLink::announceTransmit(uint16_t hold_ms) {
  uint8_t p[RADIO_HOLD_PAYLOAD_LEN];
  p[0] = NODE_LORA_A;
  p[1] = RADIO_ACT_LORA_TX;
  p[2] = (uint8_t)(hold_ms & 0xFF);
  p[3] = (uint8_t)((hold_ms >> 8) & 0xFF);
  p[4] = 0;
  send_frame(NODE_ESP32_A, CMD_RADIO_HOLD, p, sizeof(p));
  send_frame(NODE_ESP32_B, CMD_RADIO_HOLD, p, sizeof(p));
  /* Mirrored text may still be draining ahead of the hold. Start the settle time only
   * once the hold is on the wire. */
  uart_wait_tx_done(UART_NUM_1, pdMS_TO_TICKS(100));
  uart_wait_tx_done(UART_NUM_2, pdMS_TO_TICKS(100));
  delay(SETTLE_MS);
}

void BoardLink::announceTransmitDone() {
  uint8_t p[2] = { NODE_LORA_A, RADIO_ACT_LORA_TX };
  send_frame(NODE_ESP32_A, CMD_RADIO_RESUME, p, sizeof(p));
  send_frame(NODE_ESP32_B, CMD_RADIO_RESUME, p, sizeof(p));
}
