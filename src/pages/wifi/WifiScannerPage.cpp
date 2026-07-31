#include "WifiScannerPage.h"
#include <string.h>
#include "../../AppState.h"
#include "../../Display.h"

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
}  // namespace

void WifiScannerPage::onEnter() {
  detailOpen_ = false;
  detailScrollLine_ = 0;
  detailScrollOffset_ = 0;
  scanner_.begin();
  list_.reset(scanner_);
}

void WifiScannerPage::onExit() { scanner_.end(); }

void WifiScannerPage::onButton(ButtonId btn) {
  if (btn == BTN_MIDDLE || btn == BTN_RIGHT) {
    if (scanner_.count() > 0) {
      detailOpen_ = !detailOpen_;
      if (detailOpen_) detailScrollLine_ = 0;
    }
    return;
  }

  if (detailOpen_) {
    // Scroll the detail body; MIDDLE/RIGHT (handled above) is the only way
    // out.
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

  list_.onButton(btn, scanner_);
}

void WifiScannerPage::render(U8G2 &gfx) {
  scanner_.tick();

  if (detailOpen_) {
    int selIdx = list_.selectedIndex(scanner_);
    if (selIdx < 0) {
      detailOpen_ = false;
    } else {
      const ApInfo &ap = scanner_.at(selIdx);
      gfx.clearBuffer();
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
               ap.bssid[0], ap.bssid[1], ap.bssid[2], ap.bssid[3],
               ap.bssid[4], ap.bssid[5]);
      lines.push_back(line);

      lines.push_back("Vendor: " + vendorForBssid(ap.bssid));

      snprintf(line, sizeof(line), "Sec: %s  WPS: %s",
               ApSecurityName(ap.security), ap.wps ? "Yes" : "No");
      lines.push_back(line);

      snprintf(line, sizeof(line), "RSSI: %ddBm  CH: %u", ap.rssi,
               ap.channel);
      lines.push_back(line);

      snprintf(line, sizeof(line), "PHY: %s%s%s", ap.phy11b ? "B" : "",
               ap.phy11g ? "G" : "", ap.phy11n ? "N" : "");
      lines.push_back(line);

      uint32_t ageMs = millis() - ap.lastSeenMs;
      snprintf(line, sizeof(line), "Seen: %lus ago", ageMs / 1000);
      lines.push_back(line);

      constexpr int BODY_TOP_Y = 19;
      constexpr int LINE_HEIGHT = 9;
      int total = Display::drawWrappedLines(lines, BODY_TOP_Y, LINE_HEIGHT,
                                            DETAIL_MAX_LINES,
                                            detailScrollLine_);
      if (detailScrollLine_ > 0) gfx.drawStr(122, 17, "^");
      if (total > detailScrollLine_ + DETAIL_MAX_LINES) {
        gfx.drawStr(122, 63, "v");
      }

      gfx.sendBuffer();
      return;
    }
  }

  list_.render(gfx, scanner_);
}
