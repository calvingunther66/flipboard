#include "coord_radio.h"
#include "board_link.h"

bool CoordSX1262Wrapper::startSendRaw(const uint8_t* bytes, int len) {
  uint32_t air = getEstAirtimeFor(len);
  uint32_t hold = air + 250;
  if (hold < 500) hold = 500;
  if (hold > 8000) hold = 8000;
  board_link.announceTransmit((uint16_t)hold);
  bool ok = CustomSX1262Wrapper::startSendRaw(bytes, len);
  if (!ok) board_link.announceTransmitDone();
  return ok;
}

void CoordSX1262Wrapper::onSendFinished() {
  CustomSX1262Wrapper::onSendFinished();
  board_link.announceTransmitDone();
}
