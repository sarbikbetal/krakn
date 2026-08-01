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
  info.authMode = (uint8_t)rec.authmode;
  info.pairwiseCipher = (uint8_t)rec.pairwise_cipher;
  info.groupCipher = (uint8_t)rec.group_cipher;
  info.wps = rec.wps;
  info.phy11b = rec.phy_11b;
  info.phy11g = rec.phy_11g;
  info.phy11n = rec.phy_11n;
  info.phy11ax = rec.phy_11ax;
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

const char *ApAuthModeName(uint8_t authMode) {
  switch ((wifi_auth_mode_t)authMode) {
    case WIFI_AUTH_OPEN: return "OPEN";
    case WIFI_AUTH_WEP: return "WEP";
    case WIFI_AUTH_WPA_PSK: return "WPA-PSK";
    case WIFI_AUTH_WPA2_PSK: return "WPA2-PSK";
    case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2-PSK";
    case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2-Enterprise";
    case WIFI_AUTH_WPA3_PSK: return "WPA3-SAE";
    case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA2/WPA3-SAE";
    case WIFI_AUTH_WAPI_PSK: return "WAPI-PSK";
    case WIFI_AUTH_OWE: return "OWE";
    case WIFI_AUTH_WPA3_ENT_192: return "WPA3-Ent-192";
#ifdef WIFI_AUTH_WPA3_EXT_PSK
    case WIFI_AUTH_WPA3_EXT_PSK: return "WPA3-Ext-PSK";
#endif
#ifdef WIFI_AUTH_WPA3_EXT_PSK_MIXED_MODE
    case WIFI_AUTH_WPA3_EXT_PSK_MIXED_MODE: return "WPA3-Ext-Mixed";
#endif
#ifdef WIFI_AUTH_DPP
    case WIFI_AUTH_DPP: return "DPP";
#endif
#ifdef WIFI_AUTH_WPA3_ENTERPRISE
    case WIFI_AUTH_WPA3_ENTERPRISE: return "WPA3-Enterprise";
#endif
#ifdef WIFI_AUTH_WPA2_WPA3_ENTERPRISE
    case WIFI_AUTH_WPA2_WPA3_ENTERPRISE: return "WPA2/3-Enterprise";
#endif
#ifdef WIFI_AUTH_WPA_ENTERPRISE
    case WIFI_AUTH_WPA_ENTERPRISE: return "WPA-Enterprise";
#endif
    default: return "?";
  }
}

const char *ApAuthMechanismName(uint8_t authMode) {
  switch ((wifi_auth_mode_t)authMode) {
    case WIFI_AUTH_OPEN: return "None";
    case WIFI_AUTH_WEP: return "WEP key";
    case WIFI_AUTH_OWE: return "OWE";
#ifdef WIFI_AUTH_DPP
    case WIFI_AUTH_DPP: return "DPP";
#endif
    case WIFI_AUTH_WAPI_PSK: return "WAPI-PSK";
    case WIFI_AUTH_WPA_PSK:
    case WIFI_AUTH_WPA2_PSK:
    case WIFI_AUTH_WPA_WPA2_PSK:
    case WIFI_AUTH_WPA3_PSK:
    case WIFI_AUTH_WPA2_WPA3_PSK:
#ifdef WIFI_AUTH_WPA3_EXT_PSK
    case WIFI_AUTH_WPA3_EXT_PSK:
#endif
#ifdef WIFI_AUTH_WPA3_EXT_PSK_MIXED_MODE
    case WIFI_AUTH_WPA3_EXT_PSK_MIXED_MODE:
#endif
      return "PSK";
    case WIFI_AUTH_WPA2_ENTERPRISE:
    case WIFI_AUTH_WPA3_ENT_192:
#ifdef WIFI_AUTH_WPA3_ENTERPRISE
    case WIFI_AUTH_WPA3_ENTERPRISE:
#endif
#ifdef WIFI_AUTH_WPA2_WPA3_ENTERPRISE
    case WIFI_AUTH_WPA2_WPA3_ENTERPRISE:
#endif
#ifdef WIFI_AUTH_WPA_ENTERPRISE
    case WIFI_AUTH_WPA_ENTERPRISE:
#endif
      return "802.1X";
    default: return "?";
  }
}

const char *ApCipherName(uint8_t cipher) {
  switch ((wifi_cipher_type_t)cipher) {
    case WIFI_CIPHER_TYPE_NONE: return "None";
    case WIFI_CIPHER_TYPE_WEP40: return "WEP40";
    case WIFI_CIPHER_TYPE_WEP104: return "WEP104";
    case WIFI_CIPHER_TYPE_TKIP: return "TKIP";
    case WIFI_CIPHER_TYPE_CCMP: return "CCMP";
    case WIFI_CIPHER_TYPE_TKIP_CCMP: return "TKIP+CCMP";
#ifdef WIFI_CIPHER_TYPE_AES_CMAC128
    case WIFI_CIPHER_TYPE_AES_CMAC128: return "AES-CMAC128";
#endif
#ifdef WIFI_CIPHER_TYPE_SMS4
    case WIFI_CIPHER_TYPE_SMS4: return "SMS4";
#endif
#ifdef WIFI_CIPHER_TYPE_GCMP
    case WIFI_CIPHER_TYPE_GCMP: return "GCMP";
#endif
#ifdef WIFI_CIPHER_TYPE_GCMP256
    case WIFI_CIPHER_TYPE_GCMP256: return "GCMP256";
#endif
#ifdef WIFI_CIPHER_TYPE_AES_GMAC128
    case WIFI_CIPHER_TYPE_AES_GMAC128: return "AES-GMAC128";
#endif
#ifdef WIFI_CIPHER_TYPE_AES_GMAC256
    case WIFI_CIPHER_TYPE_AES_GMAC256: return "AES-GMAC256";
#endif
    default: return "Unknown";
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
