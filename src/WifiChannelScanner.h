#pragma once
#include <Arduino.h>

// Security classification derived from the 802.11 auth mode. Order matches
// increasing (rough) strength; ENTERPRISE variants fold into WPA2/WPA3.
enum ApSecurity : uint8_t { SEC_OPEN, SEC_WEP, SEC_WPA, SEC_WPA2, SEC_WPA3 };

const char *ApSecurityName(ApSecurity s);

// Human-readable names for the raw esp_wifi enum values stashed on ApInfo
// below. Defined in the .cpp (which alone pulls in esp_wifi_types.h) so this
// header stays framework-agnostic; callers just pass through the raw byte.
const char *ApAuthModeName(uint8_t authMode);       // e.g. "WPA2-PSK", "WPA3-SAE"
const char *ApAuthMechanismName(uint8_t authMode);  // "PSK", "802.1X", "OWE", ...
const char *ApCipherName(uint8_t cipher);           // "CCMP", "TKIP", "None", ...

// One discovered access point. Kept intentionally compact (fits comfortably
// in the 32-entry table) -- SSID is truncated to fit the list/detail
// layouts pages build around it, not to the full 32-byte 802.11 SSID.
struct ApInfo {
  uint8_t bssid[6] = {0};
  char ssid[17] = {0};  // truncated + NUL-terminated
  int8_t rssi = -127;
  uint8_t channel = 0;
  ApSecurity security = SEC_OPEN;
  // Raw wifi_auth_mode_t/wifi_cipher_type_t values (esp_wifi_types.h), kept
  // as plain bytes so this header doesn't need to include esp_wifi.h; look
  // up display names via ApAuthModeName()/ApAuthMechanismName()/ApCipherName().
  uint8_t authMode = 0;
  uint8_t pairwiseCipher = 0;
  uint8_t groupCipher = 0;
  bool wps = false;
  bool phy11b = false;
  bool phy11g = false;
  bool phy11n = false;
  bool phy11ax = false;
  uint32_t lastSeenMs = 0;
};

// Continuous 802.11 b/g/n channel-hopping scanner (channels 1-14) built
// directly on esp_wifi_scan_start() -- used instead of the Arduino
// WiFiScanClass wrapper so callers can read per-AP fields it doesn't expose
// (the WPS capability bit, PHY mode flags).
//
// Every page that wants live AP data owns its own instance, mirroring the
// onEnter/render/onExit lifecycle: begin() on enter, tick() once per render,
// end() on exit. This board has exactly one 2.4GHz radio and PageManager
// only ever renders one page at a time, so exactly one instance's tick() is
// ever driving a scan -- no cross-page coordination or locking is needed.
class WifiChannelScanner {
 public:
  static constexpr int MAX_APS = 32;
  static constexpr uint8_t MIN_CHANNEL = 1;
  static constexpr uint8_t MAX_CHANNEL = 14;

  void begin();  // call from onEnter(): resets state, hops from channel 1
  void end();    // call from onExit(): stops any scan currently in flight
  void tick();   // call once per render(): drives the non-blocking scan cycle

  int count() const { return apCount_; }
  const ApInfo &at(int i) const { return aps_[i]; }
  int findByBssid(const uint8_t *bssid) const;

  uint8_t currentChannel() const { return scanChannel_; }
  bool isScanning() const { return scanning_; }

 private:
  void mergeResult(const ApInfo &incoming);

  ApInfo aps_[MAX_APS];
  int apCount_ = 0;
  bool scanning_ = false;
  uint8_t scanChannel_ = MIN_CHANNEL;
  uint32_t lastScanStartMs_ = 0;
};
