#include "ApListView.h"
#include <string.h>
#include "../../Display.h"

namespace {
void drawStatusBar(U8G2 &gfx, int apCount, int selIdx, uint8_t hopChannel,
                   bool scanning, bool paused) {
  gfx.setFont(u8g2_font_5x7_tf);
  char left[14];
  const char *mode = paused ? "PAUS" : (scanning ? "SCAN" : "HOLD");
  snprintf(left, sizeof(left), "%s CH%02u", mode, hopChannel);
  gfx.drawStr(0, 7, left);

  // Index of the currently highlighted AP within the full (RSSI-sorted,
  // strongest first) list, e.g. "4/23"; 0/0 when nothing has been found yet.
  char right[12];
  snprintf(right, sizeof(right), "%d/%d", apCount > 0 ? selIdx + 1 : 0,
           apCount);
  gfx.drawStr(128 - gfx.getStrWidth(right), 7, right);

  gfx.drawHLine(0, 9, 128);
}
}  // namespace

void ApListView::reset(const WifiChannelScanner &scanner) {
  scrollOffset_ = 0;
  memset(scrollBssid_, 0, sizeof(scrollBssid_));

  hasSelection_ = scanner.count() > 0;
  if (hasSelection_) memcpy(selectedBssid_, scanner.at(0).bssid, 6);
}

int ApListView::selectedIndex(const WifiChannelScanner &scanner) const {
  if (!hasSelection_) return -1;
  return scanner.findByBssid(selectedBssid_);
}

void ApListView::selectIndex(const WifiChannelScanner &scanner, int idx) {
  if (idx < 0 || idx >= scanner.count()) return;
  memcpy(selectedBssid_, scanner.at(idx).bssid, 6);
  hasSelection_ = true;
}

void ApListView::onButton(ButtonId btn, const WifiChannelScanner &scanner) {
  int apCount = scanner.count();
  if (apCount == 0) return;
  int idx = selectedIndex(scanner);
  if (idx < 0) idx = 0;
  if (btn == BTN_UP) {
    idx = (idx <= 0) ? apCount - 1 : idx - 1;
  } else if (btn == BTN_DOWN) {
    idx = (idx >= apCount - 1) ? 0 : idx + 1;
  } else {
    return;
  }
  selectIndex(scanner, idx);
}

void ApListView::render(U8G2 &gfx, const WifiChannelScanner &scanner,
                        bool paused) {
  gfx.clearBuffer();

  int apCount = scanner.count();
  int selIdx = selectedIndex(scanner);
  if (!hasSelection_ && apCount > 0) {
    selectIndex(scanner, 0);
    selIdx = 0;
  }

  drawStatusBar(gfx, apCount, selIdx, scanner.currentChannel(),
                scanner.isScanning(), paused);

  constexpr int VIEWPORT_TOP = 10;
  constexpr int ROW_HEIGHT = 13;  // 4 rows x 13px fill the 54px below the status bar
  constexpr int SSID_X = 6;
  constexpr int SSID_WIDTH = 46;
  constexpr int SUFFIX_X = SSID_X + SSID_WIDTH + 7;
  gfx.setFont(u8g2_font_5x7_tf);

  if (apCount == 0) {
    gfx.drawStr(18, 34, "Scanning for APs...");
    Display::flush();
    return;
  }

  int page = selIdx / APS_PER_PAGE;
  int firstIndex = page * APS_PER_PAGE;
  for (int row = 0; row < APS_PER_PAGE; row++) {
    int idx = firstIndex + row;
    if (idx >= apCount) break;
    const ApInfo &ap = scanner.at(idx);
    int rowTop = VIEWPORT_TOP + row * ROW_HEIGHT;
    int baseline = rowTop + 8;

    gfx.drawStr(0, baseline, idx == selIdx ? ">" : " ");

    const char *ssid = ap.ssid[0] ? ap.ssid : "<hidden>";
    int ssidWidth = gfx.getStrWidth(ssid);
    int offset = 0;
    if (idx == selIdx) {
      // Only auto-scroll the highlighted row so the rest of the list stays
      // calm and readable while browsing (see WeatherPage's condition
      // scroller for the same fixed-width/auto-scroll pattern). Keyed by
      // BSSID so a resort mid-scroll doesn't reset progress on this AP.
      if (memcmp(scrollBssid_, ap.bssid, 6) != 0) {
        memcpy(scrollBssid_, ap.bssid, 6);
        scrollOffset_ = 0;
        lastScrollMs_ = millis();
      } else if (ssidWidth > SSID_WIDTH &&
                 millis() - lastScrollMs_ >= 150) {
        lastScrollMs_ = millis();
        int maxOffset = ssidWidth - SSID_WIDTH;
        scrollOffset_ = (scrollOffset_ >= maxOffset) ? 0 : scrollOffset_ + 1;
      }
      offset = scrollOffset_;
    }
    gfx.setClipWindow(SSID_X, rowTop, SSID_X + SSID_WIDTH, rowTop + ROW_HEIGHT);
    gfx.drawStr(SSID_X - offset, baseline, ssid);
    gfx.setMaxClipWindow();

    char suffix[24];
    snprintf(suffix, sizeof(suffix), "CH%02u %d %s", ap.channel, ap.rssi,
             ApSecurityName(ap.security));
    gfx.setClipWindow(SUFFIX_X, rowTop, 128, rowTop + ROW_HEIGHT);
    gfx.drawStr(SUFFIX_X, baseline, suffix);
    gfx.setMaxClipWindow();
  }

  Display::flush();
}
