#pragma once
#include "../../Page.h"
#include "../../WifiChannelScanner.h"
#include "ApListView.h"

// Wifi category tool: a 60-second scrolling RSSI history line for one
// tracked AP. Opens on the same network list ApListView (shared with
// WifiScannerPage) so the user can pick which AP to watch; MIDDLE/RIGHT
// toggles between picking (list) and watching (chart) just like
// WifiScannerPage's detail popup.
class SignalWaterfallPage : public Page {
 public:
  const char *name() const override { return "Signal Waterfall"; }
  void onEnter() override;
  void onExit() override;
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;

  // While watching the chart, LEFT should step back to the AP picker (like
  // MIDDLE/RIGHT) instead of PageManager treating it as "leave this page".
  bool consumesLeft() const override { return watching_; }

 private:
  static constexpr int HISTORY_LEN = 60;  // 60s @ 1 sample/sec

  // Tracked-AP identity resolved by BSSID for the same reason ApListView's
  // selection is (see its header comment): the scanner's table is
  // continuously re-sorted by RSSI.
  int trackedIndex() const;
  void trackAp(const ApInfo &ap);
  void sampleWaterfall();
  void renderChart(U8G2 &gfx);

  WifiChannelScanner scanner_;
  ApListView list_;
  bool watching_ = false;  // false: picking from list_; true: showing the chart

  uint8_t trackedBssid_[6] = {0};
  bool hasTracked_ = false;
  int8_t history_[HISTORY_LEN] = {0};
  int historyCount_ = 0;
  uint32_t lastSampleMs_ = 0;
};
