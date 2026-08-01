#pragma once
#include "../../Page.h"
#include "../../WifiChannelScanner.h"
#include "ApDetailView.h"

// Wifi category tool: a live histogram of all 14 2.4GHz channels, bar
// height driven by the raw count of APs sitting exactly on each channel
// (relative to the busiest channel currently on screen, so channels stay
// visually distinguishable even when every one of them is occupied).
// Three levels deep:
//   Histogram:    LEFT/RIGHT move the channel cursor, MIDDLE drills into
//                 that channel's AP list, UP/DOWN exit to the Nav Menu
//                 (focused on this tool).
//   Channel list: APs whose channel is *exactly* the selected one (RSSI-
//                 sorted). LEFT goes back to the histogram, UP/DOWN move
//                 the cursor, MIDDLE opens the full AP detail.
//   AP detail:    Shared ApDetailView (also used by WifiScannerPage).
//                 LEFT or MIDDLE goes back to the channel list.
// This board's ESP32-S3 radio is 2.4GHz-only, so unlike LinSSID/Kismet/
// inSSIDer there's no 5GHz/6GHz hardware to also cover.
class ChannelHistogramPage : public Page {
 public:
  const char *name() const override { return "Channel Histogram"; }
  void onEnter() override;
  void onExit() override;
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;

  // LEFT always has an in-page meaning here -- cursor-move at the
  // histogram level, "back" at every level below it -- so it's always
  // claimed. RIGHT is cursor-move only and only has meaning at the
  // histogram level. Both need to work the same way regardless of whether
  // this page was reached via the ring or the Nav Menu.
  bool consumesLeft() const override { return true; }
  bool consumesRight() const override { return level_ == LEVEL_HISTOGRAM; }

 private:
  enum Level { LEVEL_HISTOGRAM, LEVEL_CHANNEL_LIST, LEVEL_AP_DETAIL };
  static constexpr int ROWS_PER_PAGE = 4;

  void renderHistogram(U8G2 &gfx, const int counts[14]);
  void renderChannelList(U8G2 &gfx);

  // Indices (into scanner_) of APs whose channel == selectedChannel_, in
  // the scanner's existing RSSI-sorted order. Returns the count.
  int filteredIndices(int out[WifiChannelScanner::MAX_APS]) const;
  // Position of selectedApBssid_ within `filtered`, or -1 if not found /
  // no selection yet.
  int selectedFilteredIndex(const int filtered[], int filteredCount) const;

  WifiChannelScanner scanner_;
  ApDetailView apDetail_;

  Level level_ = LEVEL_HISTOGRAM;
  int cursor_ = 0;           // histogram channel cursor, 0..13
  int selectedChannel_ = 0;  // fixed once LEVEL_CHANNEL_LIST is entered

  // AP-list-for-one-channel selection, tracked by BSSID for the same
  // reason ApListView's selection is: the scanner's table is continuously
  // re-sorted by RSSI as scans complete.
  uint8_t selectedApBssid_[6] = {0};
  bool hasApSelection_ = false;
};
