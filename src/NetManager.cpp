#include "NetManager.h"
#include <ESPmDNS.h>
#include <WiFi.h>
#include <limits.h>
#include <time.h>
#include "Config.h"
#include "Log.h"
#include "OtaManager.h"

namespace {
constexpr uint16_t SERVER_PORT = 8000;
constexpr uint32_t RECONNECT_INTERVAL_MS = 10000;  // gap between attempts
constexpr uint32_t CONNECT_TIMEOUT_MS = 15000;      // per-attempt timeout
constexpr uint32_t SERVER_RESOLVE_INTERVAL_MS = 15000;
constexpr uint32_t RECONNECT_CMD_WAKE_MS = 60000;   // window after a manual WIFI cmd

constexpr const char *NTP1 = "pool.ntp.org";
constexpr const char *NTP2 = "time.nist.gov";
constexpr long OFFSET_UNSET = LONG_MIN;

bool mdnsStarted = false;
bool wasConnected = false;
bool ntpConfigured = false;
long appliedUtcOffset = OFFSET_UNSET;

bool connecting = false;       // an attempt is currently in progress
uint32_t connectStartMs = 0;   // when the current attempt began
// "Long enough ago" (via unsigned wraparound) so the very first wake()
// after boot can connect immediately instead of waiting out one cooldown.
uint32_t lastAttemptEndMs = 0 - (RECONNECT_INTERVAL_MS + 1);
uint32_t lastServerResolve = 0;

// holds/wakeUntilMs are touched from both the network task (loop(), same
// core/task that owns every other variable here) and whichever task calls
// acquire()/release()/wake() (AssistantTask, OtaPage, WeatherTask -- all on
// other tasks/cores). Each is a single scalar mutated in small, self-
// contained steps (+-1, or "set to at least X"), so an occasional lost
// update in a race just means WiFi idles down a tick earlier/later than
// ideal, not a corrupted state -- the same tolerance this codebase already
// applies to other lightweight cross-task counters (e.g. WifiChannelScanner's
// g_scanDone). Not worth a mutex for that.
volatile int holds = 0;
volatile uint32_t wakeUntilMs = 0;
// Attack/sniff tools hold this >0 so WeatherTask wake() cannot reconnect
// and lock the channel mid-capture (see parkRadio()).
volatile int radioParkHolds = 0;

IPAddress cachedServerIp((uint32_t)0);

bool wantConnected() {
  if (radioParkHolds > 0) return false;
  if (holds > 0) return true;
  return (int32_t)(wakeUntilMs - millis()) > 0;
}

// Begin a single connection attempt. Safe to call only when not already
// connecting (the caller enforces this to avoid ESP_ERR_WIFI_STATE).
void startWifi() {
  String ssid = g_config.wifiSsid();
  if (ssid.isEmpty()) {
    Log::warn("No WiFi SSID configured. Use: WIFI <ssid> <password>");
    lastAttemptEndMs = millis();
    return;
  }
  Log::info("WiFi connecting to '%s'...", ssid.c_str());
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(ssid.c_str(), g_config.wifiPass().c_str());
  connecting = true;
  connectStartMs = millis();
}

void onConnected() {
  Log::info("WiFi connected: %s", WiFi.localIP().toString().c_str());

  // mDNS's responder is bound to the STA interface, which gets a fresh
  // IP every time we reconnect -- restart it each time rather than only
  // once ever, or it silently stops answering after the first cycle.
  if (mdnsStarted) MDNS.end();
  if (MDNS.begin("deskmate")) {
    mdnsStarted = true;
    Log::info("mDNS responder started: deskmate.local");
  } else {
    mdnsStarted = false;
    Log::err("mDNS start failed");
  }

  // ArduinoOTA's UDP listener doesn't survive a WiFi disconnect either;
  // re-init it on every connect (safe/idempotent to call repeatedly).
  Ota::begin();

  if (!ntpConfigured) {
    // Start in UTC; the real timezone offset is applied once the weather task
    // resolves the location (see Net::setUtcOffset). lwIP's SNTP client
    // keeps itself in sync in the background from here on, including across
    // later disconnect/reconnect cycles, so this only needs to run once.
    configTime(0, 0, NTP1, NTP2);
    ntpConfigured = true;
    Log::info("NTP sync requested (UTC until location resolves)");
  }

  cachedServerIp = IPAddress((uint32_t)0);
  lastServerResolve = 0;  // force immediate resolve
}

void resolveServer() {
  String host = g_config.serverHost();
  IPAddress ip = MDNS.queryHost(host);
  if (ip != IPAddress((uint32_t)0)) {
    if (ip != cachedServerIp) {
      Log::info("Server '%s.local' -> %s", host.c_str(), ip.toString().c_str());
    }
    cachedServerIp = ip;
  } else {
    Log::warn("Could not resolve server '%s.local'", host.c_str());
  }
}

// Tear down the connection and any per-connection state that doesn't
// survive it, so the next connect starts clean. Deliberately
// WiFi.disconnect(false), NOT (true): the `true` (wifioff) form powers the
// whole radio driver down (esp_wifi_stop()), which then makes every other
// Wifi tool's esp_wifi_scan_start()/esp_wifi_set_promiscuous()/
// esp_wifi_set_channel() calls fail outright. We only want off the AP, not
// off the radio -- the STA driver needs to stay up for those tools to use.
void disconnectNow() {
  if (mdnsStarted) {
    MDNS.end();
    mdnsStarted = false;
  }
  WiFi.disconnect(false);
  wasConnected = false;
  connecting = false;
  lastAttemptEndMs = millis();
  cachedServerIp = IPAddress((uint32_t)0);
}
}  // namespace

namespace Net {

void begin() {
  // One-time WiFi setup. persistent(false) avoids flash writes on every
  // begin(); we manage retries ourselves so disable the core auto-reconnect.
  // Deliberately doesn't connect yet -- see the header comment. The first
  // wake() (WeatherTask's initial cycle) brings it up.
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);
}

void loop() {
  bool connected = WiFi.status() == WL_CONNECTED;

  if (connected && !wasConnected) {
    connecting = false;
    onConnected();
  } else if (!connected && wasConnected) {
    Log::warn("WiFi connection lost");
    cachedServerIp = IPAddress((uint32_t)0);
  }
  wasConnected = connected;

  bool want = wantConnected();

  if (!connected) {
    if (!want) {
      connecting = false;  // nothing needs a connection right now; stay idle
      return;
    }
    uint32_t now = millis();
    if (connecting) {
      // Wait out the current attempt; abort cleanly on timeout so the next
      // begin() doesn't hit ESP_ERR_WIFI_STATE ("sta is connecting").
      if (now - connectStartMs > CONNECT_TIMEOUT_MS) {
        Log::warn("WiFi attempt timed out; will retry");
        WiFi.disconnect(false);  // keep the radio driver up; see disconnectNow()
        connecting = false;
        lastAttemptEndMs = now;
      }
    } else if (now - lastAttemptEndMs > RECONNECT_INTERVAL_MS) {
      startWifi();
    }
    return;
  }

  Ota::loop();

  uint32_t now = millis();
  if (cachedServerIp == IPAddress((uint32_t)0) &&
      now - lastServerResolve > SERVER_RESOLVE_INTERVAL_MS) {
    lastServerResolve = now;
    resolveServer();
  }

  if (!want) {
    Log::info("WiFi idle; disconnecting to free the radio");
    disconnectNow();
  }
}

void acquire() { holds = holds + 1; }

void release() {
  if (holds > 0) holds = holds - 1;
}

void wake(uint32_t forMs) {
  uint32_t until = millis() + forMs;
  if ((int32_t)(until - wakeUntilMs) > 0) wakeUntilMs = until;
}

void parkRadio() {
  radioParkHolds = radioParkHolds + 1;
  if (radioParkHolds == 1) {
    // Drop any STA association immediately so set_channel / 80211_tx work.
    disconnectNow();
    Log::info("Net: radio parked (Wifi tool)");
  }
}

void unparkRadio() {
  if (radioParkHolds > 0) radioParkHolds = radioParkHolds - 1;
  if (radioParkHolds == 0) {
    Log::info("Net: radio unparked");
  }
}

bool isConnected() { return WiFi.status() == WL_CONNECTED; }

IPAddress localIp() { return WiFi.localIP(); }

void reconnect() {
  // Cleanly tear down any in-progress attempt before starting a new one.
  disconnectNow();
  lastAttemptEndMs = 0;  // don't wait out the usual retry cooldown
  wake(RECONNECT_CMD_WAKE_MS);
}

IPAddress serverIp() { return cachedServerIp; }

String serverBaseUrl() {
  if (cachedServerIp == IPAddress((uint32_t)0)) return String();
  return "http://" + cachedServerIp.toString() + ":" + String(SERVER_PORT);
}

bool timeValid() {
  time_t now = time(nullptr);
  return now > 1700000000;  // ~Nov 2023, sane lower bound once NTP has synced
}

void setUtcOffset(long offsetSeconds) {
  if (offsetSeconds == appliedUtcOffset) return;
  appliedUtcOffset = offsetSeconds;
  // gmtOffset carries the full local offset (DST already included by the
  // source), so pass 0 for the separate daylight offset.
  configTime(offsetSeconds, 0, NTP1, NTP2);
  Log::info("Local time offset applied: %+ld min", offsetSeconds / 60);
}

}  // namespace Net
