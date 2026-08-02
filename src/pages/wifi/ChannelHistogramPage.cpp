#include "ChannelHistogramPage.h"
#include <math.h>
#include <string.h>
#include "../../NavMenu.h"
#include "../../Display.h"

namespace {
// Raw on-channel AP counts (exact channel match, no adjacent-channel
// bleed-over model) -- this is what drives both the histogram's bar
// heights and "BEST CH", matching the same exact-match counting the
// per-channel AP list already uses.
void computeChannelCounts(const WifiChannelScanner &scanner, int counts[14]) {
  for (int i = 0; i < 14; i++) counts[i] = 0;
  int n = scanner.count();
  for (int i = 0; i < n; i++) {
    const ApInfo &ap = scanner.at(i);
    if (ap.channel < 1 || ap.channel > 14) continue;
    counts[ap.channel - 1]++;
  }
}
}  // namespace

void ChannelHistogramPage::onEnter() {
  level_ = LEVEL_HISTOGRAM;
  cursor_ = 0;
  hasApSelection_ = false;
  scanner_.begin();
}

void ChannelHistogramPage::onExit() { scanner_.end(); }

void ChannelHistogramPage::onButton(ButtonId btn) {
  if (level_ == LEVEL_HISTOGRAM) {
    if (btn == BTN_LEFT) {
      cursor_ = (cursor_ <= 0) ? 13 : cursor_ - 1;
    } else if (btn == BTN_RIGHT) {
      cursor_ = (cursor_ >= 13) ? 0 : cursor_ + 1;
    } else if (btn == BTN_MIDDLE) {
      selectedChannel_ = cursor_ + 1;
      hasApSelection_ = false;
      level_ = LEVEL_CHANNEL_LIST;
    } else if (btn == BTN_UP || btn == BTN_DOWN) {
      // "Exit the view" -- same mechanism PageManager itself uses for a
      // menu-opened tool's LEFT button.
      g_navMenu.openFocusedOn(this);
    }
    return;
  }

  if (level_ == LEVEL_CHANNEL_LIST) {
    if (btn == BTN_LEFT) {
      level_ = LEVEL_HISTOGRAM;
      return;
    }

    int filtered[WifiChannelScanner::MAX_APS];
    int count = filteredIndices(filtered);
    if (count == 0) return;
    int pos = selectedFilteredIndex(filtered, count);
    if (pos < 0) pos = 0;

    if (btn == BTN_UP) {
      pos = (pos <= 0) ? count - 1 : pos - 1;
    } else if (btn == BTN_DOWN) {
      pos = (pos >= count - 1) ? 0 : pos + 1;
    } else if (btn == BTN_MIDDLE) {
      memcpy(selectedApBssid_, scanner_.at(filtered[pos]).bssid, 6);
      hasApSelection_ = true;
      apDetail_.reset();
      level_ = LEVEL_AP_DETAIL;
      return;
    } else {
      return;
    }
    memcpy(selectedApBssid_, scanner_.at(filtered[pos]).bssid, 6);
    hasApSelection_ = true;
    return;
  }

  // LEVEL_AP_DETAIL
  if (btn == BTN_LEFT || btn == BTN_MIDDLE) {
    level_ = LEVEL_CHANNEL_LIST;
    return;
  }
  apDetail_.onButton(btn);
}

int ChannelHistogramPage::filteredIndices(
    int out[WifiChannelScanner::MAX_APS]) const {
  int count = 0;
  int n = scanner_.count();
  for (int i = 0; i < n; i++) {
    if (scanner_.at(i).channel == selectedChannel_) out[count++] = i;
  }
  return count;
}

int ChannelHistogramPage::selectedFilteredIndex(const int filtered[],
                                                 int filteredCount) const {
  if (!hasApSelection_) return -1;
  for (int i = 0; i < filteredCount; i++) {
    if (memcmp(scanner_.at(filtered[i]).bssid, selectedApBssid_, 6) == 0) {
      return i;
    }
  }
  return -1;
}

void ChannelHistogramPage::render(U8G2 &gfx) {
  scanner_.tick();

  if (level_ == LEVEL_AP_DETAIL) {
    int filtered[WifiChannelScanner::MAX_APS];
    int count = filteredIndices(filtered);
    int pos = selectedFilteredIndex(filtered, count);
    if (pos < 0) {
      level_ = LEVEL_CHANNEL_LIST;  // the tracked AP dropped out of range
    } else {
      apDetail_.render(gfx, scanner_.at(filtered[pos]));
      return;
    }
  }

  gfx.clearBuffer();
  if (level_ == LEVEL_CHANNEL_LIST) {
    renderChannelList(gfx);
  } else {
    int counts[14];
    computeChannelCounts(scanner_, counts);
    renderHistogram(gfx, counts);
  }
  Display::flush();
}

void ChannelHistogramPage::renderHistogram(U8G2 &gfx, const int counts[14]) {
  gfx.setFont(u8g2_font_5x7_tf);
  char left[10];
  snprintf(left, sizeof(left), "CH%02d", cursor_ + 1);
  gfx.drawStr(0, 7, left);

  int best = 0;
  for (int c = 1; c < 14; c++) {
    if (counts[c] < counts[best]) best = c;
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

  int maxCount = 1;  // floor avoids a div-by-zero when nothing's seen
  for (int c = 0; c < 14; c++) maxCount = max(maxCount, counts[c]);

  gfx.drawHLine(CHART_LEFT, BASELINE_Y, 14 * SLOT_W);

  // Bar height is relative to the busiest channel currently on screen, so
  // channels stay visually distinguishable even when every one of them is
  // occupied.
  for (int c = 0; c < 14; c++) {
    int x = CHART_LEFT + c * SLOT_W + (SLOT_W - BAR_W) / 2;
    int barHeight = (int)roundf((float)counts[c] / maxCount *
                                (BASELINE_Y - TOP_Y));
    if (barHeight > 0) gfx.drawBox(x, BASELINE_Y - barHeight, BAR_W, barHeight);
  }

  // Outline the cursor's full column so LEFT/RIGHT movement is obvious
  // even on a near-empty (short-bar) channel.
  int cursorX = CHART_LEFT + cursor_ * SLOT_W + (SLOT_W - BAR_W) / 2;
  gfx.drawFrame(cursorX - 1, TOP_Y - 1, BAR_W + 2, BASELINE_Y - TOP_Y + 2);

  // Reference ticks at the classic non-overlapping trio (1/6/11) for a
  // frame of reference, same convention as OverlapChartPage.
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
}

void ChannelHistogramPage::renderChannelList(U8G2 &gfx) {
  gfx.setFont(u8g2_font_5x7_tf);
  char left[10];
  snprintf(left, sizeof(left), "CH%02d", selectedChannel_);
  gfx.drawStr(0, 7, left);

  int filtered[WifiChannelScanner::MAX_APS];
  int count = filteredIndices(filtered);
  char right[10];
  snprintf(right, sizeof(right), "%dap", count);
  gfx.drawStr(128 - gfx.getStrWidth(right), 7, right);
  gfx.drawHLine(0, 9, 128);

  if (count == 0) {
    gfx.drawStr(6, 34, "No APs on this channel");
    return;
  }

  int selPos = selectedFilteredIndex(filtered, count);
  if (selPos < 0) {
    // Self-heal, same as ApListView::render(): default to the first match
    // instead of showing nothing selected.
    selPos = 0;
    memcpy(selectedApBssid_, scanner_.at(filtered[0]).bssid, 6);
    hasApSelection_ = true;
  }

  constexpr int VIEWPORT_TOP = 10;
  constexpr int ROW_HEIGHT = 13;
  constexpr int SSID_X = 6;
  constexpr int SSID_WIDTH = 70;
  constexpr int SUFFIX_X = SSID_X + SSID_WIDTH + 4;

  int page = selPos / ROWS_PER_PAGE;
  int firstPos = page * ROWS_PER_PAGE;
  for (int row = 0; row < ROWS_PER_PAGE; row++) {
    int pos = firstPos + row;
    if (pos >= count) break;
    const ApInfo &ap = scanner_.at(filtered[pos]);
    int rowTop = VIEWPORT_TOP + row * ROW_HEIGHT;
    int baseline = rowTop + 8;

    gfx.drawStr(0, baseline, pos == selPos ? ">" : " ");

    const char *ssid = ap.ssid[0] ? ap.ssid : "<hidden>";
    gfx.setClipWindow(SSID_X, rowTop, SSID_X + SSID_WIDTH, rowTop + ROW_HEIGHT);
    gfx.drawStr(SSID_X, baseline, ssid);
    gfx.setMaxClipWindow();

    char suffix[16];
    snprintf(suffix, sizeof(suffix), "%d %s", ap.rssi,
             ApSecurityName(ap.security));
    gfx.setClipWindow(SUFFIX_X, rowTop, 128, rowTop + ROW_HEIGHT);
    gfx.drawStr(SUFFIX_X, baseline, suffix);
    gfx.setMaxClipWindow();
  }
}
