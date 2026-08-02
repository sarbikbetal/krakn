#include "SignalWaterfallPage.h"
#include <math.h>
#include <string.h>
#include "../../Display.h"

void SignalWaterfallPage::onEnter() {
  watching_ = false;
  hasTracked_ = false;
  historyCount_ = 0;
  lastSampleMs_ = 0;
  scanner_.begin();
  list_.reset(scanner_);
}

void SignalWaterfallPage::onExit() { scanner_.end(); }

void SignalWaterfallPage::onButton(ButtonId btn) {
  if (btn == BTN_MIDDLE || btn == BTN_RIGHT || btn == BTN_LEFT) {
    if (watching_) {
      watching_ = false;  // back to the picker
      return;
    }
    if (btn == BTN_LEFT) return;  // picker view: let PageManager handle LEFT
    int idx = list_.selectedIndex(scanner_);
    if (idx < 0) return;
    trackAp(scanner_.at(idx));
    watching_ = true;
    return;
  }

  if (!watching_) {
    list_.onButton(btn, scanner_);
    return;
  }

  // While watching the chart, UP/DOWN cycle the tracked AP directly
  // (RSSI-sorted, same wraparound as ApListView::onButton) without dropping
  // back to the picker; the picker's own selection is kept in sync so
  // returning to it later doesn't jump to a different AP.
  if (btn == BTN_UP || btn == BTN_DOWN) {
    int count = scanner_.count();
    if (count == 0) return;
    int idx = trackedIndex();
    if (idx < 0) idx = 0;
    idx = (btn == BTN_UP) ? (idx <= 0 ? count - 1 : idx - 1)
                           : (idx >= count - 1 ? 0 : idx + 1);
    trackAp(scanner_.at(idx));
    list_.selectIndex(scanner_, idx);
  }
}

int SignalWaterfallPage::trackedIndex() const {
  if (!hasTracked_) return -1;
  return scanner_.findByBssid(trackedBssid_);
}

void SignalWaterfallPage::trackAp(const ApInfo &ap) {
  if (!hasTracked_ || memcmp(trackedBssid_, ap.bssid, 6) != 0) {
    memcpy(trackedBssid_, ap.bssid, 6);
    hasTracked_ = true;
    historyCount_ = 0;  // restart the 60s window for the newly tracked AP
  }
}

void SignalWaterfallPage::sampleWaterfall() {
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

void SignalWaterfallPage::renderChart(U8G2 &gfx) {
  sampleWaterfall();

  gfx.setFont(u8g2_font_5x7_tf);
  int idx = trackedIndex();
  if (idx < 0) {
    gfx.drawStr(0, 7, "WATERFALL");
    gfx.drawHLine(0, 9, 128);
    gfx.drawStr(14, 34, "AP out of range");
    return;
  }

  const ApInfo &ap = scanner_.at(idx);
  char title[24];
  snprintf(title, sizeof(title), "%s %ddBm", ap.ssid[0] ? ap.ssid : "<hidden>",
           ap.rssi);
  gfx.drawStr(0, 7, title);
  char right[10];
  snprintf(right, sizeof(right), "%d/%d", idx + 1, scanner_.count());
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

void SignalWaterfallPage::render(U8G2 &gfx) {
  scanner_.tick();

  if (!watching_) {
    list_.render(gfx, scanner_);
    return;
  }

  gfx.clearBuffer();
  renderChart(gfx);
  Display::flush();
}
