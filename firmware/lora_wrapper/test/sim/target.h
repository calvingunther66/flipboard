#pragma once
#include <Arduino.h>
#include <Mesh.h>
#include <helpers/SensorManager.h>
#include <helpers/KeyValueStore.h>
#include <vector>

struct SimBoard : mesh::MainBoard {
  uint16_t getBattMilliVolts() override { return 4000; }
  const char* getManufacturerName() const override { return "sim"; }
  void reboot() override {}
  uint8_t getStartupReason() const override { return 0; }
  void attachDynamicPrefs(KeyValueStore*) {}
};

/* A radio that hears everything its peer transmits. */
struct SimRadio : mesh::Radio {
  SimRadio* peer = NULL;
  bool blocked = false;                    /* transmits never finish */
  std::vector<std::vector<uint8_t>> inbox;
  int sent = 0;
  bool sending = false;

  int recvRaw(uint8_t* b, int sz) override {
    if (inbox.empty()) return 0;
    int n = std::min((int)inbox[0].size(), sz);
    memcpy(b, inbox[0].data(), n);
    inbox.erase(inbox.begin());
    return n;
  }
  uint32_t getEstAirtimeFor(int len) override { return 50 + len; }
  float packetScore(float, int) override { return 1; }
  bool startSendRaw(const uint8_t* b, int len) override {
    peer->inbox.emplace_back(b, b + len);
    sent++;
    return sending = true;
  }
  bool isSendComplete() override { return sending && !blocked; }
  void onSendFinished() override { sending = false; }
  bool isInRecvMode() const override { return !sending; }

  void setParams(float, float, uint8_t, uint8_t) {}
  void setTxPower(int8_t) {}
  bool setRxBoostedGainMode(bool) { return true; }
  bool getRxBoostedGainMode() const { return true; }
  uint32_t getPacketsRecv() const { return 0; }
  uint32_t getPacketsSent() const { return 0; }
  uint32_t getPacketsRecvErrors() const { return 0; }
};

extern SimBoard board;
extern SimRadio radio_driver;
extern SensorManager sensors;
mesh::LocalIdentity radio_new_identity();
