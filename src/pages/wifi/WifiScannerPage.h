#pragma once
#include "../Page.h"
#include "../WifiChannelScanner.h"

// Page 5: target reconnaissance / AP explorer. Continuously channel-hops
// 802.11 b/g/n scans (channels 1-14) via WifiChannelScanner, maintaining an
// RSSI-sorted table of nearby APs. UP/DOWN move the selection (auto-paging
// APs a few at a time); MIDDLE toggles a scrollable full-screen detail
// popup for the selected AP.
class WifiScannerPage : public Page {
 public:
  const char *name() const override { return "WiFi Scan"; }
  void onEnter() override;
  void onExit() override;
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;

 private:
  // With the bottom nav guide gone, the status bar's 10px is the only
  // fixed overhead; 4 rows at 13px each fill the remaining 54px without
  // feeling cramped at the 5x7 font used for the list.
  static constexpr int APS_PER_PAGE = 4;
  // Detail popup body: fixed set of fields, more than fit on screen at once.
  static constexpr int DETAIL_LINE_COUNT = 6;
  static constexpr int DETAIL_MAX_LINES = 5;

  // Selection is tracked by BSSID identity, not array index: the scanner's
  // table is continuously re-sorted by RSSI as scans complete, so an index
  // captured before a merge can silently point at a different AP
  // afterwards. Looking the index up fresh (via scanner_.findByBssid())
  // whenever it's needed sidesteps that entirely.
  int selectedIndex() const;
  void selectIndex(int idx);

  WifiChannelScanner scanner_;
  uint8_t selectedBssid_[6] = {0};
  bool hasSelection_ = false;
  bool detailOpen_ = false;
  int detailScrollLine_ = 0;

  // Horizontal auto-scroll offsets for long SSIDs, keyed by BSSID (mirrors
  // WeatherPage's condition-text scroller, but resets when the *identity* of
  // the highlighted/detailed AP changes rather than its list position).
  uint32_t lastListScrollMs_ = 0;
  int listScrollOffset_ = 0;
  uint8_t listScrollBssid_[6] = {0};
  uint32_t lastDetailScrollMs_ = 0;
  int detailScrollOffset_ = 0;
};
