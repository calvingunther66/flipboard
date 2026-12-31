#pragma once
/* Just enough Arduino for the board_link host test. Each HardwareSerial is reachable
 * by UART number so the test can play the part of ESP32-S3 A (1) and B (2). */
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <deque>
#include <vector>

#define SERIAL_8N1 0
#define pdMS_TO_TICKS(x) (x)

struct HardwareSerial {
  static HardwareSerial*& port(int n) { static HardwareSerial* p[3]; return p[n]; }
  std::deque<uint8_t> rx;
  std::vector<uint8_t> tx;
  int rx_pin = -1, tx_pin = -1;
  unsigned long baud = 0;

  explicit HardwareSerial(int n) { port(n) = this; }
  void setRxBufferSize(size_t) {}
  void setTxBufferSize(size_t) {}
  void begin(unsigned long b, int, int r, int t) { baud = b; rx_pin = r; tx_pin = t; }
  int available() { return (int)rx.size(); }
  int read() { uint8_t b = rx.front(); rx.pop_front(); return b; }
  size_t write(const uint8_t* d, size_t n) { tx.insert(tx.end(), d, d + n); return n; }
};

extern int delayed_ms;
inline void delay(int ms) { delayed_ms += ms; }
