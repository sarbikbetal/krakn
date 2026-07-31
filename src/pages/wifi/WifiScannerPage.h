#pragma once
#include "../../Page.h"
#include "../../WifiChannelScanner.h"
#include "ApListView.h"

// Wifi category tool: target reconnaissance / AP explorer. Continuously
// channel-hops 802.11 b/g/n scans (channels 1-14) via WifiChannelScanner,
// browsing the RSSI-sorted table of nearby APs with a shared ApListView.
// MIDDLE/RIGHT toggles a scrollable full-screen detail popup for the
// selected AP.
class WifiScannerPage : public Page {
 public:
  const char *name() const override { return "WiFi Scan"; }
  void onEnter() override;
  void onExit() override;
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;

 private:
  // Detail popup body: fixed set of fields, more than fit on screen at once.
  static constexpr int DETAIL_LINE_COUNT = 6;
  static constexpr int DETAIL_MAX_LINES = 5;

  WifiChannelScanner scanner_;
  ApListView list_;
  bool detailOpen_ = false;
  int detailScrollLine_ = 0;

  // Horizontal auto-scroll offset for a long SSID in the detail title,
  // keyed by BSSID (mirrors ApListView's own row scroller).
  uint32_t lastDetailScrollMs_ = 0;
  int detailScrollOffset_ = 0;
};
