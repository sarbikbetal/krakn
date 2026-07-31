#pragma once
#include "../../Page.h"
#include "../../WifiChannelScanner.h"

// Wifi category tool: a continuous bell-curve chart of RSSI vs. channel for
// the strongest nearby APs, visualizing how the ~20MHz-wide 802.11 b/g/n
// channels (1-14, 2.4GHz only -- this board's ESP32-S3 radio has no 5GHz/
// 6GHz hardware) bleed into their neighbors. In the spirit of LinSSID/
// Kismet/inSSIDer's spectrum views.
class OverlapChartPage : public Page {
 public:
  const char *name() const override { return "Overlap Chart"; }
  void onEnter() override;
  void onExit() override;
  void render(U8G2 &gfx) override;

 private:
  static constexpr int MAX_OVERLAP_APS = 8;  // strongest N, to avoid clutter

  WifiChannelScanner scanner_;
};
