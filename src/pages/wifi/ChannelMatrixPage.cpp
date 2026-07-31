#include "ChannelMatrixPage.h"
#include <math.h>
#include <utility>
#include "../../Display.h"

namespace {
// Co-channel/adjacent-channel interference model: an AP contributes to
// every channel within +-4 of its own (a 20MHz 802.11 channel spills well
// past its neighbors at 5MHz spacing), weighted by proximity and by how
// strong the AP's signal is here. This is a deliberately simple heuristic
// (not a calibrated noise-floor measurement) good enough to rank "which
// channel should I use" relative to its neighbors -- and, per-AP, to explain
// *why* a channel scored the way it did.
float contribution(uint8_t apChannel, int8_t rssi, int channel) {
  int d = abs((int)apChannel - channel);
  if (d > 4) return 0.0f;
  float strength = constrain((rssi + 95) / 65.0f, 0.0f, 1.0f);
  return (5 - d) * (0.5f + strength);
}

void computeChannelStats(const WifiChannelScanner &scanner, float scores[14],
                          int apCounts[14]) {
  for (int i = 0; i < 14; i++) {
    scores[i] = 0.0f;
    apCounts[i] = 0;
  }
  int n = scanner.count();
  for (int i = 0; i < n; i++) {
    const ApInfo &ap = scanner.at(i);
    if (ap.channel < 1 || ap.channel > 14) continue;
    apCounts[ap.channel - 1]++;
    for (int c = 1; c <= 14; c++) {
      scores[c - 1] += contribution(ap.channel, ap.rssi, c);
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
  detailOpen_ = false;
  detailScrollLine_ = 0;
  scanner_.begin();
}

void ChannelMatrixPage::onExit() { scanner_.end(); }

void ChannelMatrixPage::onButton(ButtonId btn) {
  if (btn == BTN_MIDDLE || btn == BTN_RIGHT ||
      (btn == BTN_LEFT && detailOpen_)) {
    detailOpen_ = !detailOpen_;
    if (detailOpen_) detailScrollLine_ = 0;
    return;
  }

  if (detailOpen_) {
    int maxScroll = max(0, lastDetailTotalLines_ - DETAIL_MAX_LINES);
    if (btn == BTN_UP) {
      detailScrollLine_ = max(0, detailScrollLine_ - 1);
    } else if (btn == BTN_DOWN) {
      detailScrollLine_ = min(maxScroll, detailScrollLine_ + 1);
    }
    return;
  }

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
  int apCounts[14];
  computeChannelStats(scanner_, scores, apCounts);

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

  if (detailOpen_) {
    int ch = order[cursor_] + 1;
    renderDetail(gfx, ch, scores[order[cursor_]], apCounts[order[cursor_]]);
  } else {
    renderList(gfx, order, scores, apCounts);
  }

  gfx.sendBuffer();
}

void ChannelMatrixPage::renderList(U8G2 &gfx, const int order[14],
                                    const float scores[14],
                                    const int apCounts[14]) {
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
    int apCount = apCounts[order[rank]];

    int rowTop = VIEWPORT_TOP + row * ROW_HEIGHT;
    int baseline = rowTop + 8;
    // Exact on-channel AP count + the raw numeric score alongside the
    // coarse label -- when every channel is "HIGH" the label alone can't
    // tell them apart, but the count/score usually still can.
    char line[32];
    snprintf(line, sizeof(line), "%cCH%02d %2dap %3.0f %-4s",
             rank == cursor_ ? '>' : ' ', ch, apCount, score,
             congestionLabel(score));
    gfx.drawStr(0, baseline, line);
  }
}

void ChannelMatrixPage::renderDetail(U8G2 &gfx, int channel, float score,
                                      int apCount) {
  gfx.setFont(u8g2_font_5x7_tf);
  char title[12];
  snprintf(title, sizeof(title), "CH%02d %s", channel, congestionLabel(score));
  gfx.drawStr(0, 7, title);
  char right[14];
  snprintf(right, sizeof(right), "%dap %.0f", apCount, score);
  gfx.drawStr(128 - gfx.getStrWidth(right), 7, right);
  gfx.drawHLine(0, 9, 128);

  // Every AP within +-4 channels contributes to this channel's score (same
  // model as computeChannelStats); list them strongest-contributor-first so
  // it's obvious *who* is actually crowding this channel, not just that it's
  // crowded.
  struct Entry {
    int index;
    float contrib;
  };
  Entry entries[WifiChannelScanner::MAX_APS];
  int entryCount = 0;
  int n = scanner_.count();
  for (int i = 0; i < n; i++) {
    const ApInfo &ap = scanner_.at(i);
    float c = contribution(ap.channel, ap.rssi, channel);
    if (c <= 0.0f) continue;
    entries[entryCount++] = {i, c};
  }
  for (int i = 1; i < entryCount; i++) {
    int j = i;
    while (j > 0 && entries[j - 1].contrib < entries[j].contrib) {
      std::swap(entries[j - 1], entries[j]);
      j--;
    }
  }

  std::vector<String> lines;
  lines.reserve(entryCount);
  for (int i = 0; i < entryCount; i++) {
    const ApInfo &ap = scanner_.at(entries[i].index);
    int offset = (int)ap.channel - channel;
    char line[40];
    snprintf(line, sizeof(line), "CH%02d %+d %ddBm %s", ap.channel, offset,
             ap.rssi, ap.ssid[0] ? ap.ssid : "<hidden>");
    lines.push_back(line);
  }
  if (lines.empty()) lines.push_back("No interfering APs");

  constexpr int BODY_TOP_Y = 19;
  constexpr int LINE_HEIGHT = 9;
  lastDetailTotalLines_ = Display::drawWrappedLines(
      lines, BODY_TOP_Y, LINE_HEIGHT, DETAIL_MAX_LINES, detailScrollLine_);
  if (detailScrollLine_ > 0) gfx.drawStr(122, 17, "^");
  if (lastDetailTotalLines_ > detailScrollLine_ + DETAIL_MAX_LINES) {
    gfx.drawStr(122, 63, "v");
  }
}
