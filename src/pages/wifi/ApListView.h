#pragma once
#include <U8g2lib.h>
#include "../../AppState.h"
#include "../../WifiChannelScanner.h"

// Reusable "pick one AP from the RSSI-sorted scan table" list UI -- the same
// browsing experience WifiScannerPage's main list uses (status bar showing
// scan/hold + channel and N/total, up to 4 auto-paged rows with fixed
// SSID/suffix columns, and a per-row horizontal auto-scroller for long
// SSIDs). Shared by any Wifi tool that needs the user to choose an AP, e.g.
// WifiScannerPage itself and SignalWaterfallPage.
//
// Selection is tracked by BSSID identity, not array index: the scanner's
// table is continuously re-sorted by RSSI as scans complete, so an index
// captured before a merge can silently point at a different AP afterwards.
// Looking the index up fresh (via scanner.findByBssid()) whenever it's
// needed sidesteps that entirely.
class ApListView {
 public:
  void reset(const WifiChannelScanner &scanner);  // call from onEnter()
  void onButton(ButtonId btn, const WifiChannelScanner &scanner);
  // `paused` swaps the status-bar SCAN/HOLD label for PAUS so the user can
  // tell a frozen list apart from a brief inter-channel HOLD.
  void render(U8G2 &gfx, const WifiChannelScanner &scanner,
              bool paused = false);

  int selectedIndex(const WifiChannelScanner &scanner) const;
  bool hasSelection() const { return hasSelection_; }

  // Lets a caller that tracks its own index (e.g. SignalWaterfallPage
  // cycling APs from its chart view) keep this view's selection in sync, so
  // returning to the picker doesn't jump to a different AP.
  void selectIndex(const WifiChannelScanner &scanner, int idx);

 private:
  static constexpr int APS_PER_PAGE = 4;

  uint8_t selectedBssid_[6] = {0};
  bool hasSelection_ = false;

  uint32_t lastScrollMs_ = 0;
  int scrollOffset_ = 0;
  uint8_t scrollBssid_[6] = {0};
};
