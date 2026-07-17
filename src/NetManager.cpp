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
constexpr uint32_t CONNECT_TIMEOUT_MS = 15000;     // per-attempt timeout
constexpr uint32_t SERVER_RESOLVE_INTERVAL_MS = 15000;

constexpr const char *NTP1 = "pool.ntp.org";
constexpr const char *NTP2 = "time.nist.gov";
constexpr long OFFSET_UNSET = LONG_MIN;

bool mdnsStarted = false;
bool otaStarted = false;
bool wasConnected = false;
bool ntpConfigured = false;
long appliedUtcOffset = OFFSET_UNSET;

bool connecting = false;       // an attempt is currently in progress
uint32_t connectStartMs = 0;   // when the current attempt began
uint32_t lastAttemptEndMs = 0; // when the last attempt finished/failed
uint32_t lastServerResolve = 0;

IPAddress cachedServerIp((uint32_t)0);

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

  if (!mdnsStarted) {
    if (MDNS.begin("deskmate")) {
      mdnsStarted = true;
      Log::info("mDNS responder started: deskmate.local");
    } else {
      Log::err("mDNS start failed");
    }
  }

  // ArduinoOTA registers its own "arduino" mDNS service; don't add it manually
  // above or it fails with "Service already exists".
  if (!otaStarted) {
    Ota::begin();
    otaStarted = true;
  }

  if (!ntpConfigured) {
    // Start in UTC; the real timezone offset is applied once the weather task
    // resolves the location (see Net::setUtcOffset).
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
}  // namespace

namespace Net {

void begin() {
  // One-time WiFi setup. persistent(false) avoids flash writes on every
  // begin(); we manage retries ourselves so disable the core auto-reconnect.
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);
  startWifi();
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

  if (!connected) {
    uint32_t now = millis();
    if (connecting) {
      // Wait out the current attempt; abort cleanly on timeout so the next
      // begin() doesn't hit ESP_ERR_WIFI_STATE ("sta is connecting").
      if (now - connectStartMs > CONNECT_TIMEOUT_MS) {
        Log::warn("WiFi attempt timed out; will retry");
        WiFi.disconnect(true);
        connecting = false;
        lastAttemptEndMs = now;
      }
    } else if (now - lastAttemptEndMs > RECONNECT_INTERVAL_MS) {
      startWifi();
    }
    return;
  }

  if (otaStarted) Ota::loop();

  uint32_t now = millis();
  if (cachedServerIp == IPAddress((uint32_t)0) &&
      now - lastServerResolve > SERVER_RESOLVE_INTERVAL_MS) {
    lastServerResolve = now;
    resolveServer();
  }
}

bool isConnected() { return WiFi.status() == WL_CONNECTED; }

IPAddress localIp() { return WiFi.localIP(); }

void reconnect() {
  // Cleanly tear down any in-progress attempt before starting a new one.
  WiFi.disconnect(true);
  connecting = false;
  wasConnected = false;
  lastAttemptEndMs = 0;
  startWifi();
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
