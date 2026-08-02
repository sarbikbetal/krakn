#include "OverlapChartPage.h"
#include <math.h>
#include "../../Display.h"

void OverlapChartPage::onEnter() { scanner_.begin(); }

void OverlapChartPage::onExit() { scanner_.end(); }

void OverlapChartPage::render(U8G2 &gfx) {
  scanner_.tick();
  gfx.clearBuffer();

  gfx.setFont(u8g2_font_5x7_tf);
  gfx.drawStr(0, 7, "OVERLAP");
  char right[10];
  snprintf(right, sizeof(right), "CH%02u", scanner_.currentChannel());
  gfx.drawStr(128 - gfx.getStrWidth(right), 7, right);
  gfx.drawHLine(0, 9, 128);

  int n = scanner_.count();
  if (n == 0) {
    gfx.drawStr(18, 34, "Scanning for APs...");
    Display::flush();
    return;
  }

  constexpr int BASELINE_Y = 52;  // leaves room below for the channel labels
  constexpr int TOP_Y = 12;
  // Wide enough that even a full-height bell curve centered on channel 1
  // (whose peak extends 2 channel-widths either side of center) fits inside
  // the screen instead of getting clipped flush against the left edge.
  constexpr float MARGIN = 16.0f;
  constexpr float STEP = (128.0f - 2 * MARGIN) / 13.0f;  // px per channel

  gfx.drawHLine(0, BASELINE_Y, 128);

  // Reference ticks at the classic non-overlapping trio (1/6/11) so the
  // bell curves below have a frame of reference.
  gfx.setFont(u8g2_font_5x7_tr);
  constexpr int kRefChannels[3] = {1, 6, 11};
  for (int k = 0; k < 3; k++) {
    int ch = kRefChannels[k];
    int x = (int)(MARGIN + (ch - 1) * STEP);
    gfx.drawVLine(x, BASELINE_Y, 3);
    char lbl[3];
    snprintf(lbl, sizeof(lbl), "%d", ch);
    gfx.drawStr(x - gfx.getStrWidth(lbl) / 2, 63, lbl);
  }

  // Strongest-first (the table is already RSSI-sorted): cap how many curves
  // get drawn so the chart stays readable instead of turning into a mess.
  int shown = n < MAX_OVERLAP_APS ? n : MAX_OVERLAP_APS;
  for (int i = 0; i < shown; i++) {
    const ApInfo &ap = scanner_.at(i);
    if (ap.channel < 1 || ap.channel > 14) continue;
    float centerX = MARGIN + (ap.channel - 1) * STEP;
    float strength = constrain((ap.rssi + 95) / 65.0f, 0.05f, 1.0f);
    float peakHeight = strength * (BASELINE_Y - TOP_Y);

    int prevX = -1, prevY = -1;
    for (float dx = -2.0f; dx <= 2.0f; dx += 0.25f) {
      float factor = cosf(dx / 2.0f * (PI / 2.0f));
      if (factor < 0) factor = 0;
      int x = (int)roundf(centerX + dx * STEP);
      if (x < 0 || x > 127) continue;
      int y = BASELINE_Y - (int)roundf(peakHeight * factor);
      if (prevX >= 0) gfx.drawLine(prevX, prevY, x, y);
      prevX = x;
      prevY = y;
    }
  }

  Display::flush();
}
