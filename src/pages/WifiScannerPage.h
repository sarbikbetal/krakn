#pragma once
#include "../Page.h"

// Security classification shown in the AP list/detail view. Order matches
// increasing (rough) strength; ENTERPRISE variants fold into WPA2/WPA3.
enum ApSecurity : uint8_t { SEC_OPEN, SEC_WEP, SEC_WPA, SEC_WPA2, SEC_WPA3 };

// One discovered access point. Kept intentionally compact (fits comfortably
// in the 32-entry table) -- SSID is truncated to fit the list/detail layout,
// not to the full 32-byte 802.11 SSID.
struct ApInfo {
  uint8_t bssid[6] = {0};
  char ssid[17] = {0};  // truncated + NUL-terminated
  int8_t rssi = -127;
  uint8_t channel = 0;
  ApSecurity security = SEC_OPEN;
  bool wps = false;
  bool phy11b = false;
  bool phy11g = false;
  bool phy11n = false;
  uint32_t lastSeenMs = 0;
};

// Page 5: target reconnaissance / AP explorer. Continuously channel-hops
// 802.11 b/g/n scans (channels 1-14) via esp_wifi_scan_start(), maintaining
// an RSSI-sorted table of nearby APs. UP/DOWN move the selection (auto-
// paging 3 APs at a time); MIDDLE toggles a scrollable full-screen detail
// popup for the selected AP.
class WifiScannerPage : public Page {
 public:
  const char *name() const override { return "WiFi Scan"; }
  void onEnter() override;
  void onExit() override;
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;

 private:
  static constexpr int MAX_APS = 32;
  // With the bottom nav guide gone, the status bar's 10px is the only
  // fixed overhead; 4 rows at 13px each fill the remaining 54px without
  // feeling cramped at the 5x7 font used for the list.
  static constexpr int APS_PER_PAGE = 4;
  // Detail popup body: fixed set of fields, more than fit on screen at once.
  static constexpr int DETAIL_LINE_COUNT = 6;
  static constexpr int DETAIL_MAX_LINES = 5;

  void driveScanCycle();
  void mergeResult(const ApInfo &incoming);
  int findByBssid(const uint8_t *bssid) const;

  // Selection is tracked by BSSID identity, not array index: the table is
  // continuously re-sorted by RSSI as scans complete, so an index captured
  // before a merge can silently point at a different AP afterwards. Looking
  // the index up fresh (via findByBssid) whenever it's needed sidesteps that
  // entirely -- mergeResult() never has to reason about "who is selected".
  int selectedIndex() const;
  void selectIndex(int idx);

  ApInfo aps_[MAX_APS];
  int apCount_ = 0;
  uint8_t selectedBssid_[6] = {0};
  bool hasSelection_ = false;
  bool detailOpen_ = false;
  int detailScrollLine_ = 0;

  bool scanning_ = false;
  uint8_t scanChannel_ = 1;      // channel of the in-flight/most recent scan
  uint32_t lastScanStartMs_ = 0;

  // Horizontal auto-scroll offsets for long SSIDs, keyed by BSSID (mirrors
  // WeatherPage's condition-text scroller, but resets when the *identity* of
  // the highlighted/detailed AP changes rather than its list position).
  uint32_t lastListScrollMs_ = 0;
  int listScrollOffset_ = 0;
  uint8_t listScrollBssid_[6] = {0};
  uint32_t lastDetailScrollMs_ = 0;
  int detailScrollOffset_ = 0;
};
