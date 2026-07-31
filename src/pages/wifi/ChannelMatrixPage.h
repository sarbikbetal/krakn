#pragma once
#include "../../Page.h"
#include "../../WifiChannelScanner.h"

// Wifi category tool: all 14 2.4GHz channels heat-ranked best -> most
// congested by a simple co-channel/adjacent-channel interference score.
// UP/DOWN scroll the ranked list. In a crowded area every channel can end
// up scoring HIGH, which makes the ranking alone pretty useless -- so
// MIDDLE/RIGHT opens a detail view for the selected channel listing exactly
// which nearby APs are contributing to its score (SSID, channel offset,
// RSSI), which is what actually lets you tell "HIGH" channels apart and see
// who's crowding your air. This board's ESP32-S3 radio is 2.4GHz-only, so
// unlike LinSSID/Kismet/inSSIDer there's no 5GHz/6GHz hardware to also
// cover.
class ChannelMatrixPage : public Page {
 public:
  const char *name() const override { return "Channel Matrix"; }
  void onEnter() override;
  void onExit() override;
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;

  // While the detail view is open, LEFT steps back to the ranked list
  // (like MIDDLE/RIGHT) instead of PageManager treating it as "leave this
  // page".
  bool consumesLeft() const override { return detailOpen_; }

 private:
  static constexpr int ROWS_PER_PAGE = 4;
  static constexpr int DETAIL_MAX_LINES = 5;

  void renderList(U8G2 &gfx, const int order[14], const float scores[14],
                  const int apCounts[14]);
  void renderDetail(U8G2 &gfx, int channel, float score, int apCount);

  WifiChannelScanner scanner_;
  int cursor_ = 0;  // channel rank, 0..13
  bool detailOpen_ = false;
  int detailScrollLine_ = 0;

  // Set by renderDetail(), read back by onButton() to clamp scrolling --
  // the interferer list length varies per channel/scan so it can't be a
  // compile-time constant like WifiScannerPage's fixed detail fields.
  int lastDetailTotalLines_ = 0;
};
