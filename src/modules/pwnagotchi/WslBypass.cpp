#include <stdint.h>

// Override Espressif's closed-source frame filter so esp_wifi_80211_tx can
// emit deauth/disassoc (and other "restricted") management frames. The
// stock symbol lives in libnet80211.a; scripts/patch_net80211.py weakens
// it once per framework install so this definition wins at link time.
//
// Matches the Bruce / esp32-wifi-penetration-tool WSL bypass: return 0
// ("ok to send") for every call. The 31337 sentinel is the historical
// "is the bypass loaded?" probe used by those projects.
extern "C" int ieee80211_raw_frame_sanity_check(int32_t arg, int32_t,
                                                int32_t) {
  if (arg == 31337) return 1;
  return 0;
}
