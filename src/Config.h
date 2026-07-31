#pragma once
#include <Arduino.h>

// Default companion-server mDNS hostname. Set at build time via
// -DDESKMATE_SERVER_HOST in platformio.ini; falls back if undefined.
#ifndef DESKMATE_SERVER_HOST
#define DESKMATE_SERVER_HOST "darksaber"
#endif

// Persistent configuration stored in NVS (Preferences, namespace "deskmate").
// All values are settable over the serial console for now; a BLE writer can be
// added later that simply calls the same setters.
class Config {
 public:
  void begin();     // load from NVS (or defaults)
  void save();      // persist current values to NVS
  void reset();     // wipe NVS and restore defaults

  // WiFi
  String wifiSsid() const { return wifiSsid_; }
  String wifiPass() const { return wifiPass_; }
  void setWifi(const String &ssid, const String &pass);

  // Location: "auto" => geolocate via ip-api.com; "manual" => use lat/lon.
  bool locationAuto() const { return locAuto_; }
  float lat() const { return lat_; }
  float lon() const { return lon_; }
  void setLocationAuto();
  void setLocationManual(float lat, float lon);

  // Companion server mDNS hostname (without .local suffix).
  String serverHost() const { return serverHost_; }
  void setServerHost(const String &host);

  // VAD RMS threshold for end-of-speech detection (tunable via serial).
  uint16_t vadThreshold() const { return vadThreshold_; }
  void setVadThreshold(uint16_t v);

  // Nav Menu favorites: one bit per tool, indexed by its flattened position
  // in the ToolCatalog (category order, then tool order within category).
  // Plenty of headroom -- the catalog currently has well under 32 tools.
  uint32_t toolFavorites() const { return toolFavorites_; }
  void setToolFavorites(uint32_t mask);

 private:
  String wifiSsid_;
  String wifiPass_;
  bool locAuto_ = true;
  float lat_ = 0.0f;
  float lon_ = 0.0f;
  String serverHost_ = DESKMATE_SERVER_HOST;
  uint16_t vadThreshold_ = 600;
  uint32_t toolFavorites_ = 0;
};

extern Config g_config;
