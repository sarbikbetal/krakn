#include "WifiScannerPage.h"
#include <WiFi.h>
#include <esp_wifi.h>
#include <string.h>
#include <utility>
#include "../AppState.h"
#include "../Display.h"

// Target reconnaissance / AP explorer. Scanning is driven directly through
// the IDF esp_wifi_scan_start() API (rather than the Arduino WiFiScanClass
// wrapper) so we can read per-AP fields it doesn't expose -- notably the WPS
// capability bit and PHY mode flags used by the detail popup.
namespace {
// Both the per-channel scan window and the hold time between hops.
constexpr uint32_t CHANNEL_HOLD_MS = 120;
constexpr uint8_t MIN_CHANNEL = 1;
constexpr uint8_t MAX_CHANNEL = 14;

// Set from the ARDUINO_EVENT_WIFI_SCAN_DONE callback, which fires on the
// network task's event-loop context; the UI task only ever reads/clears it,
// so a plain bool (no mutex) is sufficient here.
volatile bool g_scanDone = false;
bool g_eventRegistered = false;

void onWifiScanEvent(arduino_event_id_t event) {
  if (event == ARDUINO_EVENT_WIFI_SCAN_DONE) g_scanDone = true;
}

ApSecurity classifySecurity(wifi_auth_mode_t auth) {
  switch (auth) {
    case WIFI_AUTH_OPEN:
    case WIFI_AUTH_OWE:
      return SEC_OPEN;
    case WIFI_AUTH_WEP:
      return SEC_WEP;
    case WIFI_AUTH_WPA_PSK:
    case WIFI_AUTH_WPA_ENTERPRISE:
      return SEC_WPA;
    case WIFI_AUTH_WPA3_PSK:
    case WIFI_AUTH_WPA2_WPA3_PSK:
    case WIFI_AUTH_WPA3_ENT_192:
    case WIFI_AUTH_WPA3_ENTERPRISE:
    case WIFI_AUTH_WPA2_WPA3_ENTERPRISE:
    case WIFI_AUTH_WPA3_EXT_PSK:
    case WIFI_AUTH_WPA3_EXT_PSK_MIXED_MODE:
      return SEC_WPA3;
    default:
      return SEC_WPA2;  // WPA2_PSK, WPA_WPA2_PSK, enterprise, WAPI, DPP, ...
  }
}

const char *securityName(ApSecurity s) {
  switch (s) {
    case SEC_OPEN: return "OPEN";
    case SEC_WEP: return "WEP";
    case SEC_WPA: return "WPA";
    case SEC_WPA2: return "WPA2";
    case SEC_WPA3: return "WPA3";
    default: return "?";
  }
}

ApInfo toApInfo(const wifi_ap_record_t &rec) {
  ApInfo info;
  memcpy(info.bssid, rec.bssid, 6);
  strlcpy(info.ssid, rec.ssid[0] ? (const char *)rec.ssid : "<hidden>",
          sizeof(info.ssid));
  info.rssi = rec.rssi;
  info.channel = rec.primary;
  info.security = classifySecurity(rec.authmode);
  info.wps = rec.wps;
  info.phy11b = rec.phy_11b;
  info.phy11g = rec.phy_11g;
  info.phy11n = rec.phy_11n;
  info.lastSeenMs = millis();
  return info;
}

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

  hasSelection_ = apCount_ > 0;
  if (hasSelection_) memcpy(selectedBssid_, aps_[0].bssid, 6);

  if (!g_eventRegistered) {
    WiFi.onEvent(onWifiScanEvent, ARDUINO_EVENT_WIFI_SCAN_DONE);
    g_eventRegistered = true;
  }

  scanChannel_ = MIN_CHANNEL;
  scanning_ = false;
  lastScanStartMs_ = 0;  // force a scan on the first render tick
}

void WifiScannerPage::onExit() {
  if (scanning_) esp_wifi_scan_stop();
  scanning_ = false;
}

int WifiScannerPage::selectedIndex() const {
  if (!hasSelection_) return -1;
  return findByBssid(selectedBssid_);
}

void WifiScannerPage::selectIndex(int idx) {
  if (idx < 0 || idx >= apCount_) return;
  memcpy(selectedBssid_, aps_[idx].bssid, 6);
  hasSelection_ = true;
}

void WifiScannerPage::onButton(ButtonId btn) {
  if (btn == BTN_MIDDLE) {
    if (apCount_ > 0) {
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

  if (apCount_ == 0) return;
  int idx = selectedIndex();
  if (idx < 0) idx = 0;
  if (btn == BTN_UP) {
    idx = (idx <= 0) ? apCount_ - 1 : idx - 1;
  } else if (btn == BTN_DOWN) {
    idx = (idx >= apCount_ - 1) ? 0 : idx + 1;
  } else {
    return;
  }
  selectIndex(idx);
}

int WifiScannerPage::findByBssid(const uint8_t *bssid) const {
  for (int i = 0; i < apCount_; i++) {
    if (memcmp(aps_[i].bssid, bssid, 6) == 0) return i;
  }
  return -1;
}

void WifiScannerPage::mergeResult(const ApInfo &incoming) {
  int slot = findByBssid(incoming.bssid);
  if (slot < 0) {
    if (apCount_ < MAX_APS) {
      slot = apCount_++;
    } else {
      // Table full: only displace the weakest entry if this AP is stronger.
      int weakest = 0;
      for (int i = 1; i < apCount_; i++) {
        if (aps_[i].rssi < aps_[weakest].rssi) weakest = i;
      }
      if (incoming.rssi <= aps_[weakest].rssi) return;
      slot = weakest;
    }
  }
  aps_[slot] = incoming;

  // Bubble into RSSI-descending sorted position (insertion sort step; the
  // rest of the array is already sorted so this settles in O(n) worst case).
  // Selection is tracked by BSSID (see selectedIndex()/selectIndex()), so
  // this reordering never disturbs what's currently selected.
  while (slot > 0 && aps_[slot - 1].rssi < aps_[slot].rssi) {
    std::swap(aps_[slot - 1], aps_[slot]);
    slot--;
  }
  while (slot < apCount_ - 1 && aps_[slot].rssi < aps_[slot + 1].rssi) {
    std::swap(aps_[slot], aps_[slot + 1]);
    slot++;
  }

  if (!hasSelection_) selectIndex(0);
}

void WifiScannerPage::driveScanCycle() {
  if (scanning_) {
    if (!g_scanDone) return;  // still in flight
    g_scanDone = false;
    scanning_ = false;

    uint16_t num = 0;
    esp_wifi_scan_get_ap_num(&num);
    if (num > 0) {
      if (num > MAX_APS) num = MAX_APS;
      wifi_ap_record_t records[MAX_APS];
      if (esp_wifi_scan_get_ap_records(&num, records) == ESP_OK) {
        for (uint16_t i = 0; i < num; i++) mergeResult(toApInfo(records[i]));
      }
    } else {
      esp_wifi_clear_ap_list();  // release driver-side scan memory
    }
  }

  if (millis() - lastScanStartMs_ < CHANNEL_HOLD_MS) return;

  wifi_scan_config_t config = {};
  config.channel = scanChannel_;
  config.show_hidden = true;
  config.scan_type = WIFI_SCAN_TYPE_ACTIVE;
  config.scan_time.active.min = CHANNEL_HOLD_MS;
  config.scan_time.active.max = CHANNEL_HOLD_MS;

  g_scanDone = false;
  lastScanStartMs_ = millis();
  // ESP_ERR_WIFI_STATE ("still connecting") is expected occasionally while
  // NetManager retries the uplink; just retry the next channel next cycle.
  scanning_ = esp_wifi_scan_start(&config, false) == ESP_OK;
  scanChannel_ = (scanChannel_ >= MAX_CHANNEL) ? MIN_CHANNEL : scanChannel_ + 1;
}

void WifiScannerPage::render(U8G2 &gfx) {
  driveScanCycle();
  gfx.clearBuffer();

  int selIdx = selectedIndex();

  if (detailOpen_ && selIdx >= 0) {
    const ApInfo &ap = aps_[selIdx];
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

    snprintf(line, sizeof(line), "Sec: %s  WPS: %s", securityName(ap.security),
             ap.wps ? "Yes" : "No");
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

  drawStatusBar(gfx, apCount_, selIdx, scanChannel_, scanning_);

  constexpr int VIEWPORT_TOP = 10;
  constexpr int ROW_HEIGHT = 13;  // 4 rows x 13px fill the 54px below the status bar
  constexpr int SSID_X = 6;
  constexpr int SSID_WIDTH = 46;
  constexpr int SUFFIX_X = SSID_X + SSID_WIDTH + 7;
  gfx.setFont(u8g2_font_5x7_tf);

  if (apCount_ == 0) {
    gfx.drawStr(18, 34, "Scanning for APs...");
  } else {
    int page = selIdx / APS_PER_PAGE;
    int firstIndex = page * APS_PER_PAGE;
    for (int row = 0; row < APS_PER_PAGE; row++) {
      int idx = firstIndex + row;
      if (idx >= apCount_) break;
      const ApInfo &ap = aps_[idx];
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
               securityName(ap.security));
      gfx.setClipWindow(SUFFIX_X, rowTop, 128, rowTop + ROW_HEIGHT);
      gfx.drawStr(SUFFIX_X, baseline, suffix);
      gfx.setMaxClipWindow();
    }
  }

  gfx.sendBuffer();
}
