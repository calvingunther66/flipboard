#pragma once
#include <helpers/radiolib/CustomSX1262Wrapper.h>

/* MeshCore radio wrapper. Announces on both ESP32 links before the SX1262 transmits,
 * including acknowledgements, adverts, and forwards that MeshCore starts itself. */
class CoordSX1262Wrapper : public CustomSX1262Wrapper {
public:
  CoordSX1262Wrapper(CustomSX1262& radio, mesh::MainBoard& board)
      : CustomSX1262Wrapper(radio, board) {}

  bool startSendRaw(const uint8_t* bytes, int len) override;
  void onSendFinished() override;
};
