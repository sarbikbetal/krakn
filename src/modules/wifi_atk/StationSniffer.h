#pragma once
#include <Arduino.h>

// Promiscuous station (client) discovery for one AP: lock onto its channel
// and collect STA MACs seen in infrastructure data / assoc frames that
// actually use the target BSSID (not probes from the neighborhood).
class StationSniffer {
 public:
  static constexpr int MAX_CLIENTS = 24;

  struct Client {
    uint8_t mac[6] = {0};
    int8_t rssi = -127;
    uint32_t lastSeenMs = 0;
    uint32_t frames = 0;
  };

  void begin(const uint8_t *bssid, const char *ssid, uint8_t channel);
  void end();
  void tick();  // drain the promiscuous ring into the client table

  // Raw table (includes one-frame candidates not yet shown in the UI).
  int count() const { return count_; }
  const Client &at(int i) const { return clients_[i]; }

  // Clients confirmed with enough frames to list (filters air noise).
  int listedCount() const;
  const Client *listedAt(int listedIndex) const;

  uint8_t channel() const { return channel_; }
  const char *ssid() const { return ssid_; }
  uint32_t framesSeen() const { return framesSeen_; }

 private:
  void consider(const uint8_t *mac, int8_t rssi);

  bool active_ = false;
  uint8_t bssid_[6] = {0};
  char ssid_[33] = {0};
  uint8_t channel_ = 1;
  Client clients_[MAX_CLIENTS];
  int count_ = 0;
  uint32_t framesSeen_ = 0;
};
