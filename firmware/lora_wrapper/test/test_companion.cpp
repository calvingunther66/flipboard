/* Runs MeshCore's real companion (MyMesh) with the tap on a computer: one node under
 * test, a peer node, a simulated radio between them, a scripted phone app, and the real
 * board_link on simulated UARTs. Checks who sees which message. It says nothing about
 * RF, Bluetooth, timing, or how the phone app displays a message. */
#include "MyMesh.h"
#include "board_link.h"
#include "protocol.h"
#include <string>
#include <vector>

typedef std::vector<std::string> Lines;

unsigned long sim_ms = 1000;
int delayed_ms = 0;
Stream Serial;
SimBoard board;
SimRadio radio_driver;
SensorManager sensors;
static SimRadio peer_radio;

static int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

mesh::LocalIdentity radio_new_identity() { StdRNG r; return mesh::LocalIdentity(&r); }

/* Nothing is stored: every run is a first boot. */
DataStore::DataStore(FILESYSTEM& fs, mesh::RTCClock& c) : _fs(&fs), _fsExtra(NULL), _clock(&c), identity_store(fs, "") {}
bool DataStore::formatFileSystem() { return true; }
bool DataStore::loadMainIdentity(mesh::LocalIdentity&) { return false; }
bool DataStore::saveMainIdentity(const mesh::LocalIdentity&) { return true; }
void DataStore::loadPrefs(NodePrefs&) {}
bool DataStore::savePrefs(NodePrefs&) { return true; }
void DataStore::loadContacts(DataStoreHost*) {}
void DataStore::saveContacts(DataStoreHost*, bool (*)(const ContactInfo&)) {}
void DataStore::loadChannels(DataStoreHost*) {}
void DataStore::saveChannels(DataStoreHost*) {}
uint8_t DataStore::getBlobByKey(const uint8_t*, int, uint8_t*) { return 0; }
bool DataStore::putBlobByKey(const uint8_t*, int, const uint8_t*, uint8_t) { return true; }
bool DataStore::deleteBlobByKey(const uint8_t*, int) { return true; }
File DataStore::openRead(const char*) { return File(); }
File DataStore::openRead(FILESYSTEM*, const char*) { return File(); }
bool DataStore::removeFile(const char*) { return true; }
bool DataStore::removeFile(FILESYSTEM*, const char*) { return true; }
uint32_t DataStore::getStorageUsedKb() const { return 0; }
uint32_t DataStore::getStorageTotalKb() const { return 0; }

struct Phone : BaseSerialInterface {
  bool connected = true;
  std::vector<std::string> to_radio, from_radio;
  void enable() override {}
  void disable() override {}
  bool isEnabled() const override { return true; }
  bool isConnected() const override { return connected; }
  bool isWriteBusy() const override { return false; }
  size_t writeFrame(const uint8_t* b, size_t n) override {
    if (connected) from_radio.emplace_back((const char*)b, n);
    return n;
  }
  size_t checkRecvFrame(uint8_t* d) override {
    if (to_radio.empty()) return 0;
    size_t n = to_radio[0].size();
    memcpy(d, to_radio[0].data(), n);
    to_radio.erase(to_radio.begin());
    return n;
  }
};

static SimFS fs;
static VolatileRTCClock rtc, peer_rtc;
static StdRNG rng;
static SimpleMeshTables tables, peer_tables;
static DataStore store(fs, rtc);
MyMesh the_mesh(radio_driver, rng, rtc, tables, store);
static MyMesh peer(peer_radio, rng, peer_rtc, peer_tables, store);
static Phone phone, peer_phone;

static void run(int ms = 3000) {
  for (int i = 0; i < ms / 10; i++) {
    sim_ms += 10;
    rtc.tick();
    peer_rtc.tick();
    the_mesh.loop();
    board_link.poll();
    /* Both nodes share the one board_link object; only the first has boards attached. */
    size_t a = HardwareSerial::port(1)->tx.size(), b = HardwareSerial::port(2)->tx.size();
    peer.loop();
    HardwareSerial::port(1)->tx.resize(a);
    HardwareSerial::port(2)->tx.resize(b);
  }
}

/* What the boards received as LoRa text. Both must get the same. */
static Lines boards() {
  Lines got[2];
  for (int i = 0; i < 2; i++) {
    static proto_frame_t f;
    proto_parser_t p;
    proto_parser_init(&p);
    HardwareSerial* s = HardwareSerial::port(i + 1);
    for (uint8_t c : s->tx)
      if (proto_parser_feed(&p, c, &f) && f.dst == (i ? NODE_ESP32_B : NODE_ESP32_A) && f.cmd == CMD_LORA_RECV_TEXT)
        got[i].emplace_back((char*)f.payload, f.len);
    s->tx.clear();
  }
  CHECK(got[0] == got[1]);
  return got[0];
}

static bool tickled(Phone& ph) {
  for (auto& f : ph.from_radio) if ((uint8_t)f[0] == 0x83) return true;
  return false;
}

/* Drain the companion queue with SYNC_NEXT until "no more messages", as the app does. */
static Lines sync(Phone& ph, uint8_t channel = 0) {
  Lines r;
  for (int guard = 0; guard < 100; guard++) {
    ph.from_radio.clear();
    ph.to_radio.push_back(std::string(1, 10));
    run(20);
    bool more = false;
    for (auto& f : ph.from_radio) {
      if (f[0] != 17) continue;
      CHECK((uint8_t)f[4] == channel);
      r.push_back(f.substr(11));
      more = true;
    }
    if (!more) return r;
  }
  CHECK(!"queue never drained");
  return r;
}

static std::string channel_cmd(uint8_t idx, const std::string& text) {
  static uint32_t ts = 1800000000;
  ts++;
  return std::string("\x03\x00", 2) + (char)idx + std::string((char*)&ts, 4) + text;
}
static void app_send(Phone& ph, const std::string& t, uint8_t idx = 0) { ph.to_radio.push_back(channel_cmd(idx, t)); run(); }

static void board_send(int port, const std::string& t) {
  static proto_frame_t f;
  f.dst = NODE_LORA_A; f.src = port == 1 ? NODE_ESP32_A : NODE_ESP32_B; f.cmd = CMD_LORA_SEND_TEXT; f.len = t.size();
  memcpy(f.payload, t.data(), t.size());
  uint8_t out[PROTO_MAX_FRAME];
  size_t n = proto_encode(&f, out, sizeof(out));
  auto& rx = HardwareSerial::port(port)->rx;
  rx.insert(rx.end(), out, out + n);
}

static void clear_all() {
  sync(phone); sync(peer_phone);
  phone.from_radio.clear(); peer_phone.from_radio.clear();
  boards();
}

int main() {
  radio_driver.peer = &peer_radio;
  peer_radio.peer = &radio_driver;
  rng.begin(1);
  the_mesh.begin();
  peer.begin();
  strcpy(the_mesh.getNodePrefs()->node_name, "me");
  strcpy(peer.getNodePrefs()->node_name, "peer");
  the_mesh.startInterface(phone);
  peer.startInterface(peer_phone);
  board_link.begin([](const char* t, size_t n) { return the_mesh.injectPublicChannelText(t, n); });

  std::string hello("\x16\x03", 2); /* DEVICE_QUERY, protocol 3 */
  phone.to_radio.push_back(hello);
  peer_phone.to_radio.push_back(hello);
  run();
  clear_all();

  /* Received text: boards get it at once, and the app still gets all of it. */
  app_send(peer_phone, "one");
  app_send(peer_phone, "two");
  CHECK((boards() == Lines{"peer: one", "peer: two"}));
  CHECK(tickled(phone));
  CHECK((sync(phone) == Lines{"peer: one", "peer: two"}));
  clear_all();

  /* The same with the app away. It catches up later. */
  phone.connected = false;
  app_send(peer_phone, "while away");
  CHECK((boards() == Lines{"peer: while away"}));
  phone.connected = true;
  CHECK((sync(phone) == Lines{"peer: while away"}));
  clear_all();

  /* Sent from either board: on the air once, shown in the app, no stray replies to the
   * app, and nothing sent back to the boards. */
  for (int port = 1; port <= 2; port++) {
    int before = radio_driver.sent;
    board_send(port, "from board");
    run();
    CHECK(radio_driver.sent == before + 1);
    CHECK((sync(peer_phone) == Lines{"me: from board"}));
    for (auto& f : phone.from_radio) CHECK((uint8_t)f[0] >= 0x80); /* pushes only */
    CHECK(tickled(phone));
    CHECK((sync(phone) == Lines{"me: from board"}));
    CHECK(boards().empty());
    clear_all();
  }

  /* Sent from the app: on the air, copied to the boards, OK reply, not echoed to the app. */
  app_send(phone, "from app");
  CHECK((sync(peer_phone) == Lines{"me: from app"}));
  CHECK((boards() == Lines{"me: from app"}));
  bool ok = false;
  for (auto& f : phone.from_radio) ok |= f == std::string(1, 0);
  CHECK(ok);
  CHECK(sync(phone).empty());
  clear_all();

  /* Long text is cut the same way on the air and in both copies. */
  std::string longest(160, 'x');
  board_send(1, longest);
  run();
  Lines air = sync(peer_phone);
  CHECK(air.size() == 1 && air[0].size() == 160);
  CHECK(sync(phone) == air);
  app_send(phone, longest);
  CHECK(sync(peer_phone) == boards());
  clear_all();

  /* A private channel stays between the apps, both ways. */
  std::string set = std::string("\x20\x01", 2) + std::string("secret") + std::string(26, '\0') + std::string(16, '\x42');
  phone.to_radio.push_back(set);
  peer_phone.to_radio.push_back(set);
  run();
  clear_all();
  app_send(peer_phone, "private in", 1);
  CHECK((sync(phone, 1) == Lines{"peer: private in"}));
  app_send(phone, "private out", 1);
  CHECK((sync(peer_phone, 1) == Lines{"me: private out"}));
  CHECK(boards().empty());
  clear_all();

  /* A full app queue: board sends still go out, but never displace received messages. */
  phone.connected = false;
  Lines received;
  for (int i = 0; i < 16; i++) {
    app_send(peer_phone, std::to_string(i));
    received.push_back("peer: " + std::to_string(i));
  }
  board_send(1, "queue is full");
  run();
  CHECK((sync(peer_phone) == Lines{"me: queue is full"}));
  phone.connected = true;
  CHECK(sync(phone) == received);
  clear_all();

  /* A stuck transmitter: sends are refused, reported to the sender, and not shown to the app. */
  radio_driver.blocked = true;
  for (int i = 0; i < 8; i++) board_send(1, "burst " + std::to_string(i));
  board_link.poll();
  static proto_frame_t f;
  proto_parser_t p;
  proto_parser_init(&p);
  int refused = 0;
  for (uint8_t c : HardwareSerial::port(1)->tx)
    if (proto_parser_feed(&p, c, &f) && f.dst == NODE_ESP32_A) {
      CHECK(std::string((char*)f.payload, f.len) == "(not sent: radio busy)");
      refused++;
    }
  HardwareSerial::port(1)->tx.clear();
  HardwareSerial::port(2)->tx.clear();
  CHECK(refused == 4);
  radio_driver.blocked = false;
  run(20000);
  CHECK((sync(phone) == Lines{"me: burst 0", "me: burst 1", "me: burst 2", "me: burst 3"}));
  CHECK(sync(peer_phone).size() == 4);
  clear_all();

  /* Public removed in the app: nothing is sent. */
  phone.to_radio.push_back(std::string("\x20\x00", 2) + std::string(48, '\0'));
  run();
  phone.from_radio.clear();
  int before = radio_driver.sent;
  board_send(2, "no channel");
  run();
  CHECK(radio_driver.sent == before);

  if (failures) printf("companion: %d FAILED\n", failures);
  else printf("companion: all checks passed\n");
  return failures ? 1 : 0;
}
