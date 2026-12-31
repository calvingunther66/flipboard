#pragma once
#include <stdint.h>
struct DateTime {
  DateTime(uint32_t = 0) {}
  int year() const { return 0; } int month() const { return 0; } int day() const { return 0; }
  int hour() const { return 0; } int minute() const { return 0; } int second() const { return 0; }
};
