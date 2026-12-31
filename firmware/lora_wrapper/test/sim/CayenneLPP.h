#pragma once
#include <stdint.h>
struct CayenneLPP {
  CayenneLPP(uint8_t) {}
  void reset() {}
  uint8_t addVoltage(uint8_t, float) { return 0; }
  uint8_t addTemperature(uint8_t, float) { return 0; }
  uint8_t addGPS(uint8_t, float, float, float) { return 0; }
  uint8_t getSize() { return 0; }
  uint8_t* getBuffer() { static uint8_t b[1]; return b; }
};
