#include "ChannelCongestionPage.h"
#include <math.h>
#include <string.h>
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

void ChannelCongestionPage::onEnter() {
  mode_ = MODE_OVERLAP;
  matrixCursor_ = 0;
  hasTracked_ = false;
  historyCount_ = 0;
  lastSampleMs_ = 0;
  scanner_.begin();
}

void ChannelCongestionPage::onExit() { scanner_.end(); }

void ChannelCongestionPage::onButton(ButtonId btn) {
  if (btn == BTN_MIDDLE) {
    mode_ = (Mode)(((int)mode_ + 1) % MODE_COUNT);
    return;
  }
  if (btn != BTN_UP && btn != BTN_DOWN) return;

  switch (mode_) {
    case MODE_MATRIX:
      if (btn == BTN_UP) {
        matrixCursor_ = (matrixCursor_ <= 0) ? 13 : matrixCursor_ - 1;
      } else {
        matrixCursor_ = (matrixCursor_ >= 13) ? 0 : matrixCursor_ + 1;
      }
      break;
    case MODE_WATERFALL: {
      int n = scanner_.count();
      if (n == 0) return;
      int idx = trackedIndex();
      if (idx < 0) idx = 0;
      if (btn == BTN_UP) {
        idx = (idx <= 0) ? n - 1 : idx - 1;
      } else {
        idx = (idx >= n - 1) ? 0 : idx + 1;
      }
      trackIndex(idx);
      break;
    }
    default:
      break;  // the overlap chart shows every channel at once; nothing to scroll
  }
}

int ChannelCongestionPage::trackedIndex() const {
  if (!hasTracked_) return -1;
  return scanner_.findByBssid(trackedBssid_);
}

void ChannelCongestionPage::trackIndex(int idx) {
  int n = scanner_.count();
  if (idx < 0 || idx >= n) return;
  const ApInfo &ap = scanner_.at(idx);
  if (hasTracked_ && memcmp(trackedBssid_, ap.bssid, 6) == 0) return;
  memcpy(trackedBssid_, ap.bssid, 6);
  hasTracked_ = true;
  historyCount_ = 0;  // restart the 60s window for the newly tracked AP
}

void ChannelCongestionPage::sampleWaterfall() {
  if (millis() - lastSampleMs_ < 1000) return;
  lastSampleMs_ = millis();

  int idx = trackedIndex();
  if (idx < 0) return;  // nothing tracked, or the tracked AP has dropped out
  int8_t rssi = scanner_.at(idx).rssi;
  if (historyCount_ < HISTORY_LEN) {
    history_[historyCount_++] = rssi;
  } else {
    memmove(history_, history_ + 1, (HISTORY_LEN - 1) * sizeof(history_[0]));
    history_[HISTORY_LEN - 1] = rssi;
  }
}

void ChannelCongestionPage::renderOverlap(U8G2 &gfx) {
  gfx.setFont(u8g2_font_5x7_tf);
  gfx.drawStr(0, 7, "OVERLAP");
  char right[10];
  snprintf(right, sizeof(right), "CH%02u", scanner_.currentChannel());
  gfx.drawStr(128 - gfx.getStrWidth(right), 7, right);
  gfx.drawHLine(0, 9, 128);

  int n = scanner_.count();
  if (n == 0) {
    gfx.drawStr(18, 34, "Scanning for APs...");
    return;
  }

  constexpr int BASELINE_Y = 58;
  constexpr int TOP_Y = 12;
  constexpr float MARGIN = 5.0f;
  constexpr float STEP = (128.0f - 2 * MARGIN) / 13.0f;  // px per channel

  gfx.drawHLine(0, BASELINE_Y, 128);

  // Reference ticks at the classic non-overlapping trio (1/6/11) so the
  // bell curves below have a frame of reference.
  gfx.setFont(u8g2_font_4x6_tr);
  constexpr int kRefChannels[3] = {1, 6, 11};
  for (int k = 0; k < 3; k++) {
    int ch = kRefChannels[k];
    int x = (int)(MARGIN + (ch - 1) * STEP);
    gfx.drawVLine(x, BASELINE_Y, 2);
    char lbl[3];
    snprintf(lbl, sizeof(lbl), "%d", ch);
    gfx.drawStr(x - 2, 63, lbl);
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
}

void ChannelCongestionPage::renderMatrix(U8G2 &gfx) {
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
  snprintf(right, sizeof(right), "%d/14", matrixCursor_ + 1);
  gfx.drawStr(128 - gfx.getStrWidth(right), 7, right);
  gfx.drawHLine(0, 9, 128);

  constexpr int VIEWPORT_TOP = 10;
  constexpr int ROW_HEIGHT = 13;
  int page = matrixCursor_ / MATRIX_ROWS_PER_PAGE;
  int firstRank = page * MATRIX_ROWS_PER_PAGE;
  for (int row = 0; row < MATRIX_ROWS_PER_PAGE; row++) {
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
             rank == matrixCursor_ ? '>' : ' ', rank + 1, ch, bar,
             congestionLabel(score));
    gfx.drawStr(0, baseline, line);
  }
}

void ChannelCongestionPage::renderWaterfall(U8G2 &gfx) {
  int n = scanner_.count();
  if (n > 0 && !hasTracked_) trackIndex(0);
  sampleWaterfall();

  gfx.setFont(u8g2_font_5x7_tf);
  int idx = trackedIndex();
  if (idx < 0) {
    gfx.drawStr(0, 7, "WATERFALL");
    gfx.drawHLine(0, 9, 128);
    gfx.drawStr(14, 34, n == 0 ? "Scanning for APs..." : "No AP tracked");
    return;
  }

  const ApInfo &ap = scanner_.at(idx);
  char title[24];
  snprintf(title, sizeof(title), "%s %ddBm", ap.ssid[0] ? ap.ssid : "<hidden>",
           ap.rssi);
  gfx.drawStr(0, 7, title);
  char right[10];
  snprintf(right, sizeof(right), "%d/%d", idx + 1, n);
  gfx.drawStr(128 - gfx.getStrWidth(right), 7, right);
  gfx.drawHLine(0, 9, 128);

  if (historyCount_ < 2) {
    gfx.drawStr(18, 34, "Sampling...");
    return;
  }

  int minR = history_[0], maxR = history_[0];
  for (int i = 1; i < historyCount_; i++) {
    minR = min(minR, (int)history_[i]);
    maxR = max(maxR, (int)history_[i]);
  }
  if (maxR - minR < 6) {
    int center = (maxR + minR) / 2;
    minR = center - 3;
    maxR = center + 3;
  }
  int pad = (maxR - minR) / 8;
  minR -= pad;
  maxR += pad;

  constexpr int TOP = 18;
  constexpr int BOTTOM = 58;
  constexpr int AXIS_X = 18;
  constexpr int CHART_W = 128 - AXIS_X;

  gfx.setFont(u8g2_font_4x6_tr);
  char lbl[8];
  snprintf(lbl, sizeof(lbl), "%d", maxR);
  gfx.drawStr(0, TOP + 5, lbl);
  snprintf(lbl, sizeof(lbl), "%d", minR);
  gfx.drawStr(0, 63, lbl);
  gfx.drawHLine(AXIS_X, BOTTOM, CHART_W);

  int prevY = -1;
  for (int x = 0; x < CHART_W; x++) {
    int i = x * (historyCount_ - 1) / max(1, CHART_W - 1);
    int y = BOTTOM - (int)roundf((float)(history_[i] - minR) / (maxR - minR) *
                                  (BOTTOM - TOP));
    int px = AXIS_X + x;
    if (prevY >= 0) gfx.drawLine(px - 1, prevY, px, y);
    prevY = y;
  }
}

void ChannelCongestionPage::render(U8G2 &gfx) {
  scanner_.tick();
  gfx.clearBuffer();
  switch (mode_) {
    case MODE_OVERLAP:
      renderOverlap(gfx);
      break;
    case MODE_MATRIX:
      renderMatrix(gfx);
      break;
    case MODE_WATERFALL:
      renderWaterfall(gfx);
      break;
    default:
      break;
  }
  gfx.sendBuffer();
}
