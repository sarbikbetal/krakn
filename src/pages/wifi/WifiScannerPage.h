#pragma once
#include "../../Page.h"
#include "../../WifiChannelScanner.h"
#include "ApDetailView.h"
#include "ApListView.h"

// Wifi category tool: target reconnaissance / AP explorer. Continuously
// channel-hops 802.11 b/g/n scans (channels 1-14) via WifiChannelScanner,
// browsing the RSSI-sorted table of nearby APs with a shared ApListView.
// MIDDLE/RIGHT toggles a scrollable full-screen detail popup (ApDetailView,
// shared with ChannelHistogramPage) for the selected AP.
class WifiScannerPage : public Page {
 public:
  const char *name() const override { return "WiFi Scan"; }
  void onEnter() override;
  void onExit() override;
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;

 private:
  WifiChannelScanner scanner_;
  ApListView list_;
  ApDetailView apDetail_;
  bool detailOpen_ = false;
};
