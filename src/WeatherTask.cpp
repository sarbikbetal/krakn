#include "WeatherTask.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "AppState.h"
#include "Config.h"
#include "Log.h"
#include "NetManager.h"

namespace {
constexpr TickType_t REFRESH_INTERVAL = pdMS_TO_TICKS(10UL * 60UL * 1000UL);
constexpr TickType_t RETRY_INTERVAL = pdMS_TO_TICKS(30UL * 1000UL);
// How long each wake() asks NetManager to stay connected for: comfortably
// covers a worst-case connect (see NetManager's own CONNECT_TIMEOUT_MS)
// plus the geolocate + weather HTTP round-trips, so the connection doesn't
// idle back down mid-fetch. NetManager drops it again shortly after this
// expires since nothing else is holding it open.
constexpr uint32_t WAKE_WINDOW_MS = 30000;
constexpr uint32_t CONNECT_WAIT_MS = 20000;

float g_lat = NAN, g_lon = NAN;
char g_city[40] = {0};

// One-shot IP geolocation via ip-api.com (HTTP, no key).
bool geolocate() {
  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(5000);
  if (!http.begin("http://ip-api.com/json/?fields=status,lat,lon,city")) {
    return false;
  }
  int code = http.GET();
  if (code != 200) {
    Log::warn("ip-api HTTP %d", code);
    http.end();
    return false;
  }
  String payload = http.getString();
  http.end();
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, payload);
  if (err) {
    Log::warn("ip-api JSON parse: %s (len=%u)", err.c_str(),
              (unsigned)payload.length());
    return false;
  }
  if (String(doc["status"] | "") != "success") return false;
  g_lat = doc["lat"] | NAN;
  g_lon = doc["lon"] | NAN;
  strlcpy(g_city, doc["city"] | "", sizeof(g_city));
  Log::info("Geolocated: %s (%.4f, %.4f)", g_city, g_lat, g_lon);
  return !isnan(g_lat) && !isnan(g_lon);
}

bool fetchWeather() {
  if (isnan(g_lat) || isnan(g_lon)) return false;

  WiFiClientSecure client;
  client.setInsecure();  // Open-Meteo over TLS; skip cert pinning for now.

  HTTPClient http;
  http.setConnectTimeout(6000);
  http.setTimeout(6000);
  String url = "https://api.open-meteo.com/v1/forecast?latitude=" +
               String(g_lat, 4) + "&longitude=" + String(g_lon, 4) +
               "&current=temperature_2m,relative_humidity_2m,weather_code,"
               "wind_speed_10m,wind_direction_10m,is_day"
               "&daily=temperature_2m_max,temperature_2m_min,"
               "precipitation_probability_max" +
               "&timezone=auto";
  if (!http.begin(client, url)) return false;

  int code = http.GET();
  if (code != 200) {
    Log::warn("open-meteo HTTP %d", code);
    http.end();
    return false;
  }
  // Read the whole body first; parsing directly from an HTTPS chunked stream
  // can yield InvalidInput.
  String payload = http.getString();
  http.end();
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, payload);
  if (err) {
    Log::warn("open-meteo JSON parse: %s (len=%u)", err.c_str(),
              (unsigned)payload.length());
    return false;
  }

  // Apply the location's timezone offset to the clock (works for both auto and
  // manual locations since Open-Meteo computes it from the coordinates).
  if (doc["utc_offset_seconds"].is<long>()) {
    Net::setUtcOffset(doc["utc_offset_seconds"].as<long>());
  }

  WeatherData w;
  w.tempC = doc["current"]["temperature_2m"] | NAN;
  w.isDay = (doc["current"]["is_day"] | 1) == 1;
  w.humidityPct = doc["current"]["relative_humidity_2m"] | NAN;
  w.windKph = doc["current"]["wind_speed_10m"] | NAN;
  w.windDirectionDeg = doc["current"]["wind_direction_10m"] | NAN;
  w.highC = doc["daily"]["temperature_2m_max"][0] | NAN;
  w.lowC = doc["daily"]["temperature_2m_min"][0] | NAN;
  w.precipProbabilityPct =
      doc["daily"]["precipitation_probability_max"][0] | -1;
  w.weatherCode = doc["current"]["weather_code"] | -1;
  strlcpy(w.city, g_city, sizeof(w.city));
  w.valid = !isnan(w.tempC);
  w.ts = millis();
  if (w.valid) {
    State::setWeather(w);
    Log::info("Weather: %.1fC H%.0f L%.0f hum %.0f%% wind %.1fkph code %d @ %s",
              w.tempC, w.highC, w.lowC, w.humidityPct, w.windKph,
              w.weatherCode, w.city);
  }
  return w.valid;
}

void task(void *) {
  for (;;) {
    // WiFi is off by default (see NetManager) -- wake it for this cycle and
    // wait for the connection before doing anything that needs it.
    Net::wake(WAKE_WINDOW_MS);
    uint32_t waitStart = millis();
    while (!Net::isConnected() && millis() - waitStart < CONNECT_WAIT_MS) {
      vTaskDelay(pdMS_TO_TICKS(200));
    }
    if (!Net::isConnected()) {
      vTaskDelay(RETRY_INTERVAL);
      continue;
    }

    // Resolve location: config override wins, else auto-geolocate once.
    if (!g_config.locationAuto()) {
      g_lat = g_config.lat();
      g_lon = g_config.lon();
      g_city[0] = '\0';
    } else if (isnan(g_lat) || isnan(g_lon)) {
      if (!geolocate()) {
        vTaskDelay(RETRY_INTERVAL);
        continue;
      }
    }

    bool ok = fetchWeather();
    vTaskDelay(ok ? REFRESH_INTERVAL : RETRY_INTERVAL);
  }
}
}  // namespace

namespace WeatherTask {
void start() {
  xTaskCreatePinnedToCore(task, "weather", 8192, nullptr, 2, nullptr, 0);
}
}  // namespace WeatherTask
