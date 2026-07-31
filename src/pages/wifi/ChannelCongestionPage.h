#pragma once
#include "../Page.h"
#include "../WifiChannelScanner.h"

// Page 6: Spectrum & Channel Congestion Dashboard, in the spirit of
// LinSSID/Kismet/inSSIDer. This board's ESP32-S3 radio is 2.4GHz-only, so
// unlike those desktop tools there is no 5GHz/6GHz hardware to visualize --
// everything here covers the 802.11 b/g/n band (channels 1-14).
//
// Three views, cycled with MIDDLE (UP/DOWN is reused per-view below since
// each view has its own scrolling/selection need):
//  - Overlap: a bell-curve chart of RSSI vs. channel for the strongest APs,
//    visualizing how nearby ~20MHz-wide channels bleed into each other.
//  - Matrix: all 14 channels heat-ranked best -> most congested by a simple
//    co-channel/adjacent-channel interference score. UP/DOWN scroll.
//  - Waterfall: a 60-second scrolling RSSI history line for one tracked AP.
//    UP/DOWN cycle which AP (by signal rank) is tracked.
class ChannelCongestionPage : public Page {
 public:
  const char *name() const override { return "RF Scan"; }
  void onEnter() override;
  void onExit() override;
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;

 private:
  enum Mode : uint8_t { MODE_OVERLAP, MODE_MATRIX, MODE_WATERFALL, MODE_COUNT };

  static constexpr int MATRIX_ROWS_PER_PAGE = 4;
  static constexpr int HISTORY_LEN = 60;      // 60s @ 1 sample/sec
  static constexpr int MAX_OVERLAP_APS = 8;   // strongest N, to avoid clutter

  void renderOverlap(U8G2 &gfx);
  void renderMatrix(U8G2 &gfx);
  void renderWaterfall(U8G2 &gfx);
  void sampleWaterfall();

  // Tracked-AP identity for the waterfall, resolved by BSSID for the same
  // reason WifiScannerPage's selection is (see its header comment): the
  // scanner's table is continuously re-sorted by RSSI.
  int trackedIndex() const;
  void trackIndex(int idx);

  WifiChannelScanner scanner_;
  Mode mode_ = MODE_OVERLAP;

  int matrixCursor_ = 0;  // channel-1, 0..13

  uint8_t trackedBssid_[6] = {0};
  bool hasTracked_ = false;
  int8_t history_[HISTORY_LEN] = {0};
  int historyCount_ = 0;
  uint32_t lastSampleMs_ = 0;
};
