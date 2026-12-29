#pragma once
/* Just enough Arduino and board support to compile MeshCore's companion on a computer.
 * Time is simulated: millis() only moves when the test moves it. */
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include "../stubs/Arduino.h"

using std::max;
using std::min;
#define constrain(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))

extern unsigned long sim_ms;
inline unsigned long millis() { return sim_ms; }
inline long random(long lo, long hi) { return lo + rand() % (hi - lo); }
inline void randomSeed(unsigned long s) { srand((unsigned)s); }
inline char* ltoa(long v, char* s, int) { sprintf(s, "%ld", v); return s; }

struct Stream {
  virtual ~Stream() {}
  virtual int available() { return 0; }
  virtual int read() { return -1; }
  virtual size_t readBytes(uint8_t*, size_t) { return 0; }
  virtual size_t write(const uint8_t*, size_t n) { return n; }
  size_t write(uint8_t) { return 1; }
  virtual int read(uint8_t*, size_t) { return 0; }
  template <typename T> size_t print(T) { return 1; }
  template <typename T> size_t print(T, int) { return 1; }
  template <typename T> size_t println(T) { return 1; }
  size_t println() { return 1; }
  void printf(const char*, ...) {}
};
extern Stream Serial;

struct File : Stream {
  operator bool() const { return false; }
  File openNextFile() { return File(); }
  bool isDirectory() { return false; }
  const char* name() { return ""; }
  size_t size() { return 0; }
  void close() {}
};
struct SimFS {
  bool mkdir(const char*) { return true; }
};
