#pragma once
#include <Arduino.h>

// Continuous deauth/disassoc flood against one AP. Locks the radio onto
// `channel` and sprays bidirectional management frames (AP↔STA when dest
// is unicast; AP→broadcast otherwise). Requires the WSL bypass
// (WslBypass.cpp). Optional destMac targets one client; nullptr = broadcast.
class DeauthFlood {
 public:
  void begin(const uint8_t *bssid, const char *ssid, uint8_t channel,
             const uint8_t *destMac = nullptr);
  void end();
  void tick();  // call once per render while active

  bool active() const { return active_; }
  uint32_t framesSent() const { return framesSent_; }
  uint8_t channel() const { return channel_; }
  const char *ssid() const { return ssid_; }
  const uint8_t *dest() const { return dest_; }
  bool destIsBroadcast() const;

 private:
  void sendBurst();

  bool active_ = false;
  uint8_t bssid_[6] = {0};
  uint8_t dest_[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  char ssid_[33] = {0};
  uint8_t channel_ = 1;
  uint32_t framesSent_ = 0;
  uint32_t lastTxMs_ = 0;
};
