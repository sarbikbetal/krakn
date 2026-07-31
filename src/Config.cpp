#include "Config.h"
#include <Preferences.h>
#include "Log.h"

Config g_config;

namespace {
constexpr const char *NS = "deskmate";
Preferences prefs;
}  // namespace

void Config::begin() {
  prefs.begin(NS, false);
  wifiSsid_ = prefs.getString("wifi_ssid", "");
  wifiPass_ = prefs.getString("wifi_pass", "");
  locAuto_ = prefs.getString("loc_mode", "auto") == "auto";
  lat_ = prefs.getFloat("loc_lat", 0.0f);
  lon_ = prefs.getFloat("loc_lon", 0.0f);
  serverHost_ = prefs.getString("server_host", DESKMATE_SERVER_HOST);
  vadThreshold_ = prefs.getUShort("vad_thresh", 600);
  toolFavorites_ = prefs.getULong("tool_favs", 0);
  prefs.end();
  Log::info("Config loaded: ssid='%s' loc=%s(%.4f,%.4f) server='%s' vad=%u",
            wifiSsid_.c_str(), locAuto_ ? "auto" : "manual", lat_, lon_,
            serverHost_.c_str(), vadThreshold_);
}

void Config::save() {
  prefs.begin(NS, false);
  prefs.putString("wifi_ssid", wifiSsid_);
  prefs.putString("wifi_pass", wifiPass_);
  prefs.putString("loc_mode", locAuto_ ? "auto" : "manual");
  prefs.putFloat("loc_lat", lat_);
  prefs.putFloat("loc_lon", lon_);
  prefs.putString("server_host", serverHost_);
  prefs.putUShort("vad_thresh", vadThreshold_);
  prefs.putULong("tool_favs", toolFavorites_);
  prefs.end();
  Log::info("Config saved");
}

void Config::reset() {
  prefs.begin(NS, false);
  prefs.clear();
  prefs.end();
  wifiSsid_ = "";
  wifiPass_ = "";
  locAuto_ = true;
  lat_ = 0.0f;
  lon_ = 0.0f;
  serverHost_ = DESKMATE_SERVER_HOST;
  vadThreshold_ = 600;
  toolFavorites_ = 0;
  Log::warn("Config reset to defaults");
}

void Config::setWifi(const String &ssid, const String &pass) {
  wifiSsid_ = ssid;
  wifiPass_ = pass;
  save();
}

void Config::setLocationAuto() {
  locAuto_ = true;
  save();
}

void Config::setLocationManual(float lat, float lon) {
  locAuto_ = false;
  lat_ = lat;
  lon_ = lon;
  save();
}

void Config::setServerHost(const String &host) {
  serverHost_ = host;
  save();
}

void Config::setVadThreshold(uint16_t v) {
  vadThreshold_ = v;
  save();
}

void Config::setToolFavorites(uint32_t mask) {
  toolFavorites_ = mask;
  save();
}
