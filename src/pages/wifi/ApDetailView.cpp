#include "ApDetailView.h"
#include <string.h>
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

// Human-readable 5-bucket signal quality, following the common RSSI
// conventions used by most OS WiFi UIs (dBm, 2.4GHz).
const char *signalQuality(int8_t rssi) {
  if (rssi >= -50) return "Excellent";
  if (rssi >= -60) return "Good";
  if (rssi >= -70) return "Fair";
  if (rssi >= -80) return "Weak";
  return "Poor";
}
}  // namespace

void ApDetailView::reset() {
  scrollLine_ = 0;
  scrollOffset_ = 0;
  memset(scrollBssid_, 0, sizeof(scrollBssid_));
}

void ApDetailView::onButton(ButtonId btn) {
  constexpr int MAX_SCROLL = LINE_COUNT > MAX_LINES ? LINE_COUNT - MAX_LINES : 0;
  if (btn == BTN_UP) {
    scrollLine_ = max(0, scrollLine_ - 1);
  } else if (btn == BTN_DOWN) {
    scrollLine_ = min(MAX_SCROLL, scrollLine_ + 1);
  }
}

void ApDetailView::render(U8G2 &gfx, const ApInfo &ap) {
  gfx.clearBuffer();
  gfx.setFont(u8g2_font_5x7_tf);

  const char *ssid = ap.ssid[0] ? ap.ssid : "<hidden>";
  constexpr int TITLE_WIDTH = 100;
  int titleWidth = gfx.getStrWidth(ssid);
  if (memcmp(scrollBssid_, ap.bssid, 6) != 0) {
    memcpy(scrollBssid_, ap.bssid, 6);
    scrollOffset_ = 0;
    lastScrollMs_ = millis();
  } else if (titleWidth > TITLE_WIDTH) {
    if (millis() - lastScrollMs_ >= 150) {
      lastScrollMs_ = millis();
      int maxOffset = titleWidth - TITLE_WIDTH;
      scrollOffset_ =
          (scrollOffset_ >= maxOffset) ? 0 : scrollOffset_ + 1;
    }
  } else {
    scrollOffset_ = 0;
  }
  gfx.setClipWindow(0, 0, TITLE_WIDTH, 9);
  gfx.drawStr(-scrollOffset_, 7, ssid);
  gfx.setMaxClipWindow();
  gfx.drawHLine(0, 9, 128);

  char line[32];
  std::vector<String> lines;
  lines.reserve(LINE_COUNT);

  snprintf(line, sizeof(line), "BSSID %02X:%02X:%02X:%02X:%02X:%02X",
           ap.bssid[0], ap.bssid[1], ap.bssid[2], ap.bssid[3], ap.bssid[4],
           ap.bssid[5]);
  lines.push_back(line);

  lines.push_back("Vendor: " + vendorForBssid(ap.bssid));

  // Security breakdown: explicit encryption type, then cipher and auth
  // mechanism each on their own line so neither gets cropped (PSK vs 802.1X
  // is derivable from the auth mode; ciphers come straight off the scan
  // record's RSN/WPA IE parse). Open networks report "None" for both, so
  // skip a line entirely rather than show a useless "Cipher: None".
  snprintf(line, sizeof(line), "Sec: %s", ApAuthModeName(ap.authMode));
  lines.push_back(line);

  snprintf(line, sizeof(line), "RSSI: %ddBm %s CH:%u", ap.rssi,
           signalQuality(ap.rssi), ap.channel);
  lines.push_back(line);

  String cipher = ap.pairwiseCipher == ap.groupCipher
                      ? String(ApCipherName(ap.pairwiseCipher))
                      : String(ApCipherName(ap.pairwiseCipher)) + "/" +
                            ApCipherName(ap.groupCipher);
  if (cipher != "None") lines.push_back("Cipher: " + cipher);

  String authMechanism = ApAuthMechanismName(ap.authMode);
  if (authMechanism != "None") lines.push_back("Auth: " + authMechanism);

  // WPS + capability flags: only on/off is available from a passive scan
  // (no version/lock bit, see WifiChannelScanner.h).
  snprintf(line, sizeof(line), "PHY:%s%s%s%s WPS:%s", ap.phy11b ? "B" : "",
           ap.phy11g ? "G" : "", ap.phy11n ? "N" : "", ap.phy11ax ? "AX" : "",
           ap.wps ? "Yes" : "No");
  lines.push_back(line);

  uint32_t ageMs = millis() - ap.lastSeenMs;
  snprintf(line, sizeof(line), "Seen: %lus ago", ageMs / 1000);
  lines.push_back(line);

  constexpr int BODY_TOP_Y = 19;
  constexpr int LINE_HEIGHT = 9;
  int total = Display::drawWrappedLines(lines, BODY_TOP_Y, LINE_HEIGHT,
                                        MAX_LINES, scrollLine_);
  if (scrollLine_ > 0) gfx.drawStr(122, 17, "^");
  if (total > scrollLine_ + MAX_LINES) {
    gfx.drawStr(122, 63, "v");
  }

  Display::flush();
}
