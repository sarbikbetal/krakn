#include "WeatherPage.h"
#include "../AppState.h"
#include "../Display.h"
#include "../NetManager.h"

namespace {
// Condensed WMO weather-code -> text mapping (Open-Meteo `weather_code`).
const char *codeToText(int code) {
  switch (code) {
    case 0: return "Clear sky";
    case 1: return "Mainly clear";
    case 2: return "Partly cloudy";
    case 3: return "Overcast";
    case 45:
    case 48: return "Fog";
    case 51:
    case 53:
    case 55: return "Drizzle";
    case 56:
    case 57: return "Freezing drizzle";
    case 61:
    case 63:
    case 65: return "Rain";
    case 66:
    case 67: return "Freezing rain";
    case 71:
    case 73:
    case 75: return "Snow";
    case 77: return "Snow grains";
    case 80:
    case 81:
    case 82: return "Rain showers";
    case 85:
    case 86: return "Snow showers";
    case 95: return "Thunderstorm";
    case 96:
    case 99: return "Thunderstorm+hail";
    default: return "--";
  }
}
}  // namespace

void WeatherPage::render(U8G2 &gfx) {
  gfx.clearBuffer();
  gfx.setFont(u8g2_font_6x10_tf);

  WeatherData w = State::weather();

  if (!w.valid) {
    Display::drawHeader("Weather");
    const char *msg =
        Net::isConnected() ? "Fetching..." : "No WiFi";
    gfx.drawStr((gfx.getDisplayWidth() - gfx.getStrWidth(msg)) / 2, 40, msg);
    gfx.sendBuffer();
    return;
  }

  String title = strlen(w.city) ? String(w.city) : String("Weather");
  Display::drawHeader(title);

  // Big temperature number, with a small "C" unit to its right.
  char tnum[8];
  snprintf(tnum, sizeof(tnum), "%.0f", w.tempC);
  gfx.setFont(u8g2_font_logisoso24_tn);
  gfx.drawStr(4, 40, tnum);
  int unitX = 4 + gfx.getStrWidth(tnum) + 4;
  gfx.setFont(u8g2_font_6x10_tf);
  gfx.drawStr(unitX, 24, "C");

  // Condition + wind.
  const char *cond = codeToText(w.weatherCode);
  gfx.drawStr(0, 54, cond);
  char windStr[20];
  snprintf(windStr, sizeof(windStr), "Wind %.0f kph", w.windKph);
  gfx.drawStr(0, 64, windStr);

  gfx.sendBuffer();
}
