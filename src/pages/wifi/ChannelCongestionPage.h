#pragma once
#include "../../Page.h"
#include "../../WifiChannelScanner.h"

// Wifi category tool: a one-shot live histogram of channel *congestion*
// across all 14 2.4GHz channels -- unlike ChannelHistogramPage's raw
// on-channel AP count, each AP here contributes to every channel within
// its adjacent-channel bleed radius, weighted by signal strength, so a
// single very strong AP two channels over still shows up as congestion.
// No drilldown and no LEFT/RIGHT cursor -- just a glanceable chart, same
// button behavior as OverlapChartPage (LEFT/RIGHT cycle the favorites
// ring / go back, MIDDLE has no in-page meaning).
class ChannelCongestionPage : public Page {
 public:
  const char *name() const override { return "Channel Congestion"; }
  void onEnter() override;
  void onExit() override;
  void render(U8G2 &gfx) override;

 private:
  WifiChannelScanner scanner_;
};
