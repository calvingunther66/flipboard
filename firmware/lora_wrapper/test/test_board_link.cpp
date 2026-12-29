/* Host test for the tap's UART side. Run with test/run.sh. It does not cover the mesh,
 * BLE or the radio; those need the board. */
#include "board_link.h"
#include "protocol.h"
#include <Arduino.h>
#include <cstdlib>
#include <string>

int delayed_ms = 0;
static int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

static std::vector<std::string> injected;
static const char* refuse = NULL;
static const char* on_send(const char* t, size_t n) { injected.emplace_back(t, n); return refuse; }

static std::vector<uint8_t> encode(uint8_t dst, uint8_t src, uint8_t cmd, const std::string& body) {
  static proto_frame_t f;
  f.dst = dst; f.src = src; f.cmd = cmd; f.seq = 1; f.len = (uint16_t)body.size();
  memcpy(f.payload, body.data(), body.size());
  std::vector<uint8_t> out(PROTO_MAX_FRAME);
  out.resize(proto_encode(&f, out.data(), out.size()));
  return out;
}
static void feed(int port, const std::vector<uint8_t>& b) {
  auto& rx = HardwareSerial::port(port)->rx;
  rx.insert(rx.end(), b.begin(), b.end());
}

/* Frames the ESP32 on this port would accept: see lora_rx_task() in lora_bridge.c. */
struct Got { uint8_t src, cmd; std::string body; };
static std::vector<Got> take(int port, uint8_t node) {
  std::vector<Got> r;
  static proto_frame_t f;
  proto_parser_t p;
  proto_parser_init(&p);
  for (uint8_t b : HardwareSerial::port(port)->tx)
    if (proto_parser_feed(&p, b, &f) && (f.dst == node || f.dst == NODE_ALL))
      r.push_back({f.src, f.cmd, std::string((char*)f.payload, f.len)});
  HardwareSerial::port(port)->tx.clear();
  return r;
}

int main() {
  board_link.begin(on_send);

  /* Pins and baud match hardware/plan-lora-single. */
  CHECK(HardwareSerial::port(1)->rx_pin == 5 && HardwareSerial::port(1)->tx_pin == 4);
  CHECK(HardwareSerial::port(2)->rx_pin == 7 && HardwareSerial::port(2)->tx_pin == 6);
  CHECK(HardwareSerial::port(1)->baud == 115200 && HardwareSerial::port(2)->baud == 115200);

  /* RX mirror reaches each board exactly once. */
  board_link.mirrorText("alice: hi");
  for (int port = 1; port <= 2; port++) {
    auto g = take(port, port == 1 ? NODE_ESP32_A : NODE_ESP32_B);
    CHECK(g.size() == 1 && g[0].cmd == CMD_LORA_RECV_TEXT && g[0].body == "alice: hi" && g[0].src == NODE_LORA_A);
  }

  /* TX inject from either link, including the legacy NODE_LORA_B address, back to back. */
  feed(1, encode(NODE_LORA_A, NODE_ESP32_A, CMD_LORA_SEND_TEXT, "from A"));
  feed(1, encode(NODE_LORA_B, NODE_ESP32_A, CMD_LORA_SEND_TEXT, "again"));
  feed(2, encode(NODE_LORA_A, NODE_ESP32_B, CMD_LORA_SEND_TEXT, "from B"));
  board_link.poll();
  CHECK((injected == std::vector<std::string>{"from A", "again", "from B"}));
  CHECK(take(1, NODE_ESP32_A).empty() && take(2, NODE_ESP32_B).empty());

  /* Not injected: empty text, another node's frame, a corrupt frame, a non-text command.
   * An embedded NUL ends the text. */
  injected.clear();
  feed(1, encode(NODE_LORA_A, NODE_ESP32_A, CMD_LORA_SEND_TEXT, ""));
  feed(1, encode(NODE_ESP32_B, NODE_ESP32_A, CMD_LORA_SEND_TEXT, "not mine"));
  auto bad = encode(NODE_LORA_A, NODE_ESP32_A, CMD_LORA_SEND_TEXT, "corrupt");
  bad[10] ^= 0xFF;
  feed(1, bad);
  feed(1, encode(NODE_LORA_A, NODE_ESP32_A, CMD_LORA_RAW, "raw"));
  feed(1, encode(NODE_LORA_A, NODE_ESP32_A, CMD_LORA_SEND_TEXT, std::string("ab\0cd", 5)));
  board_link.poll();
  CHECK((injected == std::vector<std::string>{"ab"}));

  /* A refused send is reported to the sender only. */
  refuse = "radio busy";
  feed(2, encode(NODE_LORA_A, NODE_ESP32_B, CMD_LORA_SEND_TEXT, "x"));
  board_link.poll();
  auto gb = take(2, NODE_ESP32_B);
  CHECK(gb.size() == 1 && gb[0].cmd == CMD_LORA_RECV_TEXT && gb[0].body == "(not sent: radio busy)");
  CHECK(take(1, NODE_ESP32_A).empty());
  refuse = NULL;

  /* Ping still answers. */
  feed(1, encode(NODE_LORA_A, NODE_ESP32_A, CMD_PING, ""));
  board_link.poll();
  auto gp = take(1, NODE_ESP32_A);
  CHECK(gp.size() == 1 && gp[0].cmd == CMD_PONG);

  /* Radio coordination: hold to both boards, then the 40 ms settle, then resume. */
  board_link.announceTransmit(1234);
  CHECK(delayed_ms == 40);
  for (int port = 1; port <= 2; port++) {
    auto g = take(port, port == 1 ? NODE_ESP32_A : NODE_ESP32_B);
    CHECK(g.size() == 1 && g[0].cmd == CMD_RADIO_HOLD &&
          g[0].body == std::string("\x03\x01\xD2\x04\x00", RADIO_HOLD_PAYLOAD_LEN));
  }
  board_link.announceTransmitDone();
  for (int port = 1; port <= 2; port++) {
    auto g = take(port, port == 1 ? NODE_ESP32_A : NODE_ESP32_B);
    CHECK(g.size() == 1 && g[0].cmd == CMD_RADIO_RESUME);
  }

  printf(failures ? "%d FAILED\n" : "board_link: all checks passed\n", failures);
  return failures ? 1 : 0;
}
