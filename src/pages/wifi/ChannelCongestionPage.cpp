#include "ChannelCongestionPage.h"
#include <math.h>
#include "../../Display.h"

namespace {
// Co-channel/adjacent-channel interference model: each AP contributes to
// every channel within +-4 of its own (a 20MHz 802.11 channel spills well
// past its neighbors at 5MHz spacing), weighted by proximity and by how
// strong the AP's signal is here. Deliberately simple (not a calibrated
// noise-floor measurement) -- good enough to rank "which channel should I
// use" relative to its neighbors, and to surface congestion from a strong
// AP sitting a couple of channels away that a raw on-channel count misses.
void computeChannelScores(const WifiChannelScanner &scanner, float scores[14]) {
  for (int i = 0; i < 14; i++) scores[i] = 0.0f;
  int n = scanner.count();
  for (int i = 0; i < n; i++) {
    const ApInfo &ap = scanner.at(i);
    if (ap.channel < 1 || ap.channel > 14) continue;
    float strength = constrain((ap.rssi + 95) / 65.0f, 0.0f, 1.0f);
    for (int c = 1; c <= 14; c++) {
      int d = abs((int)ap.channel - c);
      if (d > 4) continue;
      scores[c - 1] += (5 - d) * (0.5f + strength);
    }
  }
}
}  // namespace

void ChannelCongestionPage::onEnter() { scanner_.begin(); }

void ChannelCongestionPage::onExit() { scanner_.end(); }

void ChannelCongestionPage::render(U8G2 &gfx) {
  scanner_.tick();
  gfx.clearBuffer();

  float scores[14];
  computeChannelScores(scanner_, scores);

  gfx.setFont(u8g2_font_5x7_tf);
  gfx.drawStr(0, 7, "CONGESTION");

  int best = 0;
  for (int c = 1; c < 14; c++) {
    if (scores[c] < scores[best]) best = c;
  }
  char right[12];
  snprintf(right, sizeof(right), "BEST:%d", best + 1);
  gfx.drawStr(128 - gfx.getStrWidth(right), 7, right);
  gfx.drawHLine(0, 9, 128);

  constexpr int TOP_Y = 12;
  constexpr int BASELINE_Y = 52;
  constexpr int SLOT_W = 8;  // px per channel, 14 channels across 128px
  constexpr int BAR_W = 6;
  constexpr int CHART_LEFT = (128 - 14 * SLOT_W) / 2;  // center the 14 slots

  float maxScore = 0.01f;  // floor avoids a div-by-zero when nothing's seen
  for (int c = 0; c < 14; c++) maxScore = max(maxScore, scores[c]);

  gfx.drawHLine(CHART_LEFT, BASELINE_Y, 14 * SLOT_W);

  // Bar height is relative to the busiest channel currently on screen, so
  // channels stay visually distinguishable even when every one of them is
  // congested.
  for (int c = 0; c < 14; c++) {
    int x = CHART_LEFT + c * SLOT_W + (SLOT_W - BAR_W) / 2;
    int barHeight =
        (int)roundf(scores[c] / maxScore * (BASELINE_Y - TOP_Y));
    if (barHeight > 0) gfx.drawBox(x, BASELINE_Y - barHeight, BAR_W, barHeight);
  }

  // Reference ticks at the classic non-overlapping trio (1/6/11), same
  // convention as OverlapChartPage/ChannelHistogramPage.
  gfx.setFont(u8g2_font_5x7_tr);
  constexpr int kRefChannels[3] = {1, 6, 11};
  for (int k = 0; k < 3; k++) {
    int ch = kRefChannels[k];
    int x = CHART_LEFT + (ch - 1) * SLOT_W + SLOT_W / 2;
    gfx.drawVLine(x, BASELINE_Y, 3);
    char lbl[3];
    snprintf(lbl, sizeof(lbl), "%d", ch);
    gfx.drawStr(x - gfx.getStrWidth(lbl) / 2, 63, lbl);
  }

  Display::flush();
}
