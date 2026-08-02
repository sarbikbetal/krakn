#pragma once
#include <U8g2lib.h>
#include "../../AppState.h"
#include "../../WifiChannelScanner.h"

// Reusable full-screen "everything we know about this AP" popup: BSSID,
// best-guess vendor (from a known Espressif OUI table plus the locally-
// administered/randomized-MAC bit), security/WPS, RSSI/channel, PHY mode
// flags, and how long ago it was last seen. Auto-scrolls a long SSID title
// and lets the caller scroll the body if it doesn't fit on one screen.
// Shared by any Wifi tool that needs a per-AP detail view, e.g.
// WifiScannerPage and ChannelHistogramPage's per-channel AP list.
class ApDetailView {
 public:
  void reset();                // call when opening the popup
  void onButton(ButtonId btn);  // UP/DOWN scroll the body
  void render(U8G2 &gfx, const ApInfo &ap);  // owns clearBuffer()/Display::flush()

 private:
  // Body: fixed set of fields, more than fit on screen at once. Cipher and
  // Auth are each conditional (skipped for open networks), so the max is 8
  // lines (BSSID, Vendor, Sec, Cipher, Auth, RSSI, PHY, Seen) even though
  // fewer are pushed for an open AP.
  static constexpr int LINE_COUNT = 8;
  static constexpr int MAX_LINES = 5;

  int scrollLine_ = 0;

  // Horizontal auto-scroll offset for a long SSID in the title, keyed by
  // BSSID (mirrors ApListView's own row scroller).
  uint32_t lastScrollMs_ = 0;
  int scrollOffset_ = 0;
  uint8_t scrollBssid_[6] = {0};
};
