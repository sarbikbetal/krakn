#include "WifiScannerPage.h"
#include <string.h>
#include "../AppState.h"
#include "../Display.h"

namespace {
// A handful of confidently-known Espressif OUI blocks -- this board and many
// nearby IoT devices are ESP-based, so this covers a meaningful slice of
// real scans. Anything else falls back to "Unknown"; MACs with the
// IEEE802-defined locally-administered bit set are flagged as randomized
// (common on modern phones' probe/AP addresses) rather than guessed at.
struct OuiEntry {
  uint8_t oui[3];
  const char *vendor;
};
constexpr OuiEntry kKnownOuis[] = {
    {{0x24, 0x0A, 0xC4}, "Espressif"},
    {{0x24, 0x6F, 0x28}, "Espressif"},
    {{0x30, 0xAE, 0xA4}, "Espressif"},
    {{0x3C, 0x71, 0xBF}, "Espressif"},
    {{0x84, 0x0D, 0x8E}, "Espressif"},
    {{0x84, 0xCC, 0xA8}, "Espressif"},
    {{0x8C, 0xAA, 0xB5}, "Espressif"},
    {{0xA0, 0x20, 0xA6}, "Espressif"},
    {{0xB4, 0xE6, 0x2D}, "Espressif"},
    {{0xEC, 0xFA, 0xBC}, "Espressif"},
};

String vendorForBssid(const uint8_t *bssid) {
  if (bssid[0] & 0x02) return "Randomized MAC";
  for (const OuiEntry &entry : kKnownOuis) {
    if (memcmp(entry.oui, bssid, 3) == 0) return entry.vendor;
  }
  char oui[9];
  snprintf(oui, sizeof(oui), "%02X:%02X:%02X", bssid[0], bssid[1], bssid[2]);
  return "Unknown " + String(oui);
}

void drawStatusBar(U8G2 &gfx, int apCount, int selIdx, uint8_t hopChannel,
                   bool scanning) {
  gfx.setFont(u8g2_font_5x7_tf);
  char left[14];
  snprintf(left, sizeof(left), "%s CH%02u", scanning ? "SCAN" : "HOLD",
           hopChannel);
  gfx.drawStr(0, 7, left);

  // Index of the currently highlighted AP within the full (RSSI-sorted)
  // list, e.g. "4/23"; 0/0 when nothing has been found yet.
  char right[12];
  snprintf(right, sizeof(right), "%d/%d", apCount > 0 ? selIdx + 1 : 0,
           apCount);
  gfx.drawStr(128 - gfx.getStrWidth(right), 7, right);

  gfx.drawHLine(0, 9, 128);
}
}  // namespace

void WifiScannerPage::onEnter() {
  detailOpen_ = false;
  detailScrollLine_ = 0;
  listScrollOffset_ = 0;
  memset(listScrollBssid_, 0, sizeof(listScrollBssid_));
  detailScrollOffset_ = 0;

  hasSelection_ = scanner_.count() > 0;
  if (hasSelection_) memcpy(selectedBssid_, scanner_.at(0).bssid, 6);

  scanner_.begin();
}

void WifiScannerPage::onExit() { scanner_.end(); }

int WifiScannerPage::selectedIndex() const {
  if (!hasSelection_) return -1;
  return scanner_.findByBssid(selectedBssid_);
}

void WifiScannerPage::selectIndex(int idx) {
  if (idx < 0 || idx >= scanner_.count()) return;
  memcpy(selectedBssid_, scanner_.at(idx).bssid, 6);
  hasSelection_ = true;
}

void WifiScannerPage::onButton(ButtonId btn) {
  int apCount = scanner_.count();
  if (btn == BTN_MIDDLE) {
    if (apCount > 0) {
      detailOpen_ = !detailOpen_;
      if (detailOpen_) detailScrollLine_ = 0;
    }
    return;
  }

  if (detailOpen_) {
    // Scroll the detail body; MIDDLE (handled above) is the only way out.
    constexpr int MAX_SCROLL = DETAIL_LINE_COUNT > DETAIL_MAX_LINES
                                    ? DETAIL_LINE_COUNT - DETAIL_MAX_LINES
                                    : 0;
    if (btn == BTN_UP) {
      detailScrollLine_ = max(0, detailScrollLine_ - 1);
    } else if (btn == BTN_DOWN) {
      detailScrollLine_ = min(MAX_SCROLL, detailScrollLine_ + 1);
    }
    return;
  }

  if (apCount == 0) return;
  int idx = selectedIndex();
  if (idx < 0) idx = 0;
  if (btn == BTN_UP) {
    idx = (idx <= 0) ? apCount - 1 : idx - 1;
  } else if (btn == BTN_DOWN) {
    idx = (idx >= apCount - 1) ? 0 : idx + 1;
  } else {
    return;
  }
  selectIndex(idx);
}

void WifiScannerPage::render(U8G2 &gfx) {
  scanner_.tick();
  gfx.clearBuffer();

  int apCount = scanner_.count();
  int selIdx = selectedIndex();
  if (!hasSelection_ && apCount > 0) {
    selectIndex(0);
    selIdx = 0;
  }

  if (detailOpen_ && selIdx >= 0) {
    const ApInfo &ap = scanner_.at(selIdx);
    gfx.setFont(u8g2_font_5x7_tf);

    const char *ssid = ap.ssid[0] ? ap.ssid : "<hidden>";
    constexpr int TITLE_WIDTH = 100;
    int titleWidth = gfx.getStrWidth(ssid);
    if (titleWidth > TITLE_WIDTH) {
      if (millis() - lastDetailScrollMs_ >= 150) {
        lastDetailScrollMs_ = millis();
        int maxOffset = titleWidth - TITLE_WIDTH;
        detailScrollOffset_ =
            (detailScrollOffset_ >= maxOffset) ? 0 : detailScrollOffset_ + 1;
      }
    } else {
      detailScrollOffset_ = 0;
    }
    gfx.setClipWindow(0, 0, TITLE_WIDTH, 9);
    gfx.drawStr(-detailScrollOffset_, 7, ssid);
    gfx.setMaxClipWindow();
    gfx.drawHLine(0, 9, 128);

    char line[28];
    std::vector<String> lines;
    lines.reserve(DETAIL_LINE_COUNT);

    snprintf(line, sizeof(line), "BSSID %02X:%02X:%02X:%02X:%02X:%02X",
             ap.bssid[0], ap.bssid[1], ap.bssid[2], ap.bssid[3], ap.bssid[4],
             ap.bssid[5]);
    lines.push_back(line);

    lines.push_back("Vendor: " + vendorForBssid(ap.bssid));

    snprintf(line, sizeof(line), "Sec: %s  WPS: %s",
             ApSecurityName(ap.security), ap.wps ? "Yes" : "No");
    lines.push_back(line);

    snprintf(line, sizeof(line), "RSSI: %ddBm  CH: %u", ap.rssi, ap.channel);
    lines.push_back(line);

    snprintf(line, sizeof(line), "PHY: %s%s%s",
             ap.phy11b ? "B" : "", ap.phy11g ? "G" : "", ap.phy11n ? "N" : "");
    lines.push_back(line);

    uint32_t ageMs = millis() - ap.lastSeenMs;
    snprintf(line, sizeof(line), "Seen: %lus ago", ageMs / 1000);
    lines.push_back(line);

    constexpr int BODY_TOP_Y = 19;
    constexpr int LINE_HEIGHT = 9;
    int total = Display::drawWrappedLines(lines, BODY_TOP_Y, LINE_HEIGHT,
                                          DETAIL_MAX_LINES, detailScrollLine_);
    if (detailScrollLine_ > 0) gfx.drawStr(122, 17, "^");
    if (total > detailScrollLine_ + DETAIL_MAX_LINES) gfx.drawStr(122, 63, "v");

    gfx.sendBuffer();
    return;
  }

  drawStatusBar(gfx, apCount, selIdx, scanner_.currentChannel(),
               scanner_.isScanning());

  constexpr int VIEWPORT_TOP = 10;
  constexpr int ROW_HEIGHT = 13;  // 4 rows x 13px fill the 54px below the status bar
  constexpr int SSID_X = 6;
  constexpr int SSID_WIDTH = 46;
  constexpr int SUFFIX_X = SSID_X + SSID_WIDTH + 7;
  gfx.setFont(u8g2_font_5x7_tf);

  if (apCount == 0) {
    gfx.drawStr(18, 34, "Scanning for APs...");
  } else {
    int page = selIdx / APS_PER_PAGE;
    int firstIndex = page * APS_PER_PAGE;
    for (int row = 0; row < APS_PER_PAGE; row++) {
      int idx = firstIndex + row;
      if (idx >= apCount) break;
      const ApInfo &ap = scanner_.at(idx);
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
        if (memcmp(listScrollBssid_, ap.bssid, 6) != 0) {
          memcpy(listScrollBssid_, ap.bssid, 6);
          listScrollOffset_ = 0;
          lastListScrollMs_ = millis();
        } else if (ssidWidth > SSID_WIDTH &&
                   millis() - lastListScrollMs_ >= 150) {
          lastListScrollMs_ = millis();
          int maxOffset = ssidWidth - SSID_WIDTH;
          listScrollOffset_ =
              (listScrollOffset_ >= maxOffset) ? 0 : listScrollOffset_ + 1;
        }
        offset = listScrollOffset_;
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
  }

  gfx.sendBuffer();
}
