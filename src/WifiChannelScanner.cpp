#include "WifiChannelScanner.h"
#include <WiFi.h>
#include <esp_wifi.h>
#include <string.h>
#include <utility>

namespace {
// Both the per-channel scan window and the hold time between hops.
constexpr uint32_t CHANNEL_HOLD_MS = 120;

// Set from the ARDUINO_EVENT_WIFI_SCAN_DONE callback, which fires on the
// network task's event-loop context; the UI task only ever reads/clears it,
// so a plain bool (no mutex) is sufficient here. Shared process-wide because
// only one WifiChannelScanner instance is ever mid-scan at a time (see the
// class-level comment in the header).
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
}  // namespace

const char *ApSecurityName(ApSecurity s) {
  switch (s) {
    case SEC_OPEN: return "OPEN";
    case SEC_WEP: return "WEP";
    case SEC_WPA: return "WPA";
    case SEC_WPA2: return "WPA2";
    case SEC_WPA3: return "WPA3";
    default: return "?";
  }
}

void WifiChannelScanner::begin() {
  if (!g_eventRegistered) {
    WiFi.onEvent(onWifiScanEvent, ARDUINO_EVENT_WIFI_SCAN_DONE);
    g_eventRegistered = true;
  }
  apCount_ = 0;  // drop the previous session's APs; they may be stale/gone
  scanChannel_ = MIN_CHANNEL;
  scanning_ = false;
  lastScanStartMs_ = 0;  // force a scan on the first tick()
}

void WifiChannelScanner::end() {
  if (scanning_) esp_wifi_scan_stop();
  scanning_ = false;
}

int WifiChannelScanner::findByBssid(const uint8_t *bssid) const {
  for (int i = 0; i < apCount_; i++) {
    if (memcmp(aps_[i].bssid, bssid, 6) == 0) return i;
  }
  return -1;
}

void WifiChannelScanner::mergeResult(const ApInfo &incoming) {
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
  // Callers must track "which AP is selected" by BSSID, not index, since
  // this reordering can move any entry (see findByBssid()).
  while (slot > 0 && aps_[slot - 1].rssi < aps_[slot].rssi) {
    std::swap(aps_[slot - 1], aps_[slot]);
    slot--;
  }
  while (slot < apCount_ - 1 && aps_[slot].rssi < aps_[slot + 1].rssi) {
    std::swap(aps_[slot], aps_[slot + 1]);
    slot++;
  }
}

void WifiChannelScanner::tick() {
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
