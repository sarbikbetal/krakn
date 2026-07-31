#include "ChannelMatrixPage.h"
#include <math.h>
#include <utility>

namespace {
// Co-channel/adjacent-channel interference model: each AP contributes to
// every channel within +-4 of its own (a 20MHz 802.11 channel spills well
// past its neighbors at 5MHz spacing), weighted by proximity and by how
// strong the AP's signal is here. This is a deliberately simple heuristic
// (not a calibrated noise-floor measurement) good enough to rank "which
// channel should I use" relative to its neighbors.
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

const char *congestionLabel(float score) {
  if (score <= 0.01f) return "CLEAR";
  if (score <= 3.0f) return "LOW";
  if (score <= 8.0f) return "MED";
  return "HIGH";
}
}  // namespace

void ChannelMatrixPage::onEnter() {
  cursor_ = 0;
  scanner_.begin();
}

void ChannelMatrixPage::onExit() { scanner_.end(); }

void ChannelMatrixPage::onButton(ButtonId btn) {
  if (btn == BTN_UP) {
    cursor_ = (cursor_ <= 0) ? 13 : cursor_ - 1;
  } else if (btn == BTN_DOWN) {
    cursor_ = (cursor_ >= 13) ? 0 : cursor_ + 1;
  }
}

void ChannelMatrixPage::render(U8G2 &gfx) {
  scanner_.tick();
  gfx.clearBuffer();

  float scores[14];
  computeChannelScores(scanner_, scores);

  int order[14];
  for (int i = 0; i < 14; i++) order[i] = i;
  // 14 elements: a plain insertion sort is more than cheap enough per frame.
  for (int i = 1; i < 14; i++) {
    int j = i;
    while (j > 0 && scores[order[j - 1]] > scores[order[j]]) {
      std::swap(order[j - 1], order[j]);
      j--;
    }
  }

  gfx.setFont(u8g2_font_5x7_tf);
  gfx.drawStr(0, 7, "MATRIX");
  char right[10];
  snprintf(right, sizeof(right), "%d/14", cursor_ + 1);
  gfx.drawStr(128 - gfx.getStrWidth(right), 7, right);
  gfx.drawHLine(0, 9, 128);

  constexpr int VIEWPORT_TOP = 10;
  constexpr int ROW_HEIGHT = 13;
  int page = cursor_ / ROWS_PER_PAGE;
  int firstRank = page * ROWS_PER_PAGE;
  for (int row = 0; row < ROWS_PER_PAGE; row++) {
    int rank = firstRank + row;
    if (rank >= 14) break;
    int ch = order[rank] + 1;
    float score = scores[order[rank]];

    char bar[9];
    int barLen = (int)constrain(score, 0.0f, 8.0f);
    for (int i = 0; i < 8; i++) bar[i] = (i < barLen) ? '#' : '-';
    bar[8] = '\0';

    int rowTop = VIEWPORT_TOP + row * ROW_HEIGHT;
    int baseline = rowTop + 8;
    char line[32];
    snprintf(line, sizeof(line), "%c%2d CH%02d %s %s",
             rank == cursor_ ? '>' : ' ', rank + 1, ch, bar,
             congestionLabel(score));
    gfx.drawStr(0, baseline, line);
  }

  gfx.sendBuffer();
}
