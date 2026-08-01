#pragma once
#include "../../Page.h"

// Wifi category tool: a scrolling "pulse" waveform of raw 802.11 traffic,
// built on promiscuous-mode packet capture like a proper sniffer -- hopping
// all 14 2.4GHz channels the same way WifiChannelScanner does, rather than
// sitting on a single fixed channel. That channel-hopping wasn't safely
// possible before: ESP-IDF refuses esp_wifi_set_channel() outright while
// the STA is connected/connecting, and NetManager used to keep this board
// connected to the home network essentially all the time. Now that WiFi is
// off by default and only comes up on demand (see NetManager), this tool
// can freely own the radio's channel like the other Wifi tools do.
// Deauthentication/disassociation management frames -- the signature of a
// deauth-flood attack -- are counted separately per sample and called out
// with an on-screen alert. One-shot view like OverlapChartPage: no
// drilldown, no LEFT/RIGHT cursor, and MIDDLE just pauses/resumes like
// SpectrumPage.
class PacketPulsePage : public Page {
 public:
  const char *name() const override { return "Pulse Monitor"; }
  void onEnter() override;
  void onExit() override;
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;

 private:
  static constexpr uint8_t MIN_CHANNEL = 1;
  static constexpr uint8_t MAX_CHANNEL = 14;
  // Matches WifiChannelScanner's own per-channel dwell time, both for
  // consistency and because it's a reasonable window to catch a burst
  // without spending so long per channel that hopping stops feeling live.
  static constexpr uint32_t CHANNEL_HOLD_MS = 120;
  // How often a new column is pushed onto the timeline -- decoupled from
  // CHANNEL_HOLD_MS so the scroll speed can be tuned independently of how
  // long each channel gets dwelled on (several samples land per dwell).
  static constexpr uint32_t SAMPLE_MS = 40;
  static constexpr int HISTORY_LEN = 128;  // one sample per display column
  // How long a detected deauth/disassoc keeps the on-screen alert lit, so a
  // brief flood isn't missed if the user glances away mid-scroll.
  static constexpr uint32_t ALERT_HOLD_MS = 5000;

  void hop();
  void sample();

  bool paused_ = false;
  uint8_t channel_ = MIN_CHANNEL;
  uint32_t lastHopMs_ = 0;
  uint32_t lastSampleMs_ = 0;
  uint32_t lastPktTotal_ = 0;
  uint32_t lastDeauthTotal_ = 0;
  uint32_t lastDeauthSeenMs_ = 0;  // 0 = none seen yet this session

  uint16_t history_[HISTORY_LEN] = {0};   // packets/sample, scrolls left
  bool deauthAt_[HISTORY_LEN] = {false};  // which columns saw a deauth/disassoc
  int historyCount_ = 0;
};
