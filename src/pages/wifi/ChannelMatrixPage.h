#pragma once
#include "../../Page.h"
#include "../../WifiChannelScanner.h"

// Wifi category tool: all 14 2.4GHz channels heat-ranked best -> most
// congested by a simple co-channel/adjacent-channel interference score.
// UP/DOWN scroll the ranked list. This board's ESP32-S3 radio is
// 2.4GHz-only, so unlike LinSSID/Kismet/inSSIDer there's no 5GHz/6GHz
// hardware to also cover.
class ChannelMatrixPage : public Page {
 public:
  const char *name() const override { return "Channel Matrix"; }
  void onEnter() override;
  void onExit() override;
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;

 private:
  static constexpr int ROWS_PER_PAGE = 4;

  WifiChannelScanner scanner_;
  int cursor_ = 0;  // channel rank, 0..13
};
