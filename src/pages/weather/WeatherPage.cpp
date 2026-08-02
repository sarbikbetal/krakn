#include "WeatherPage.h"
#include <pgmspace.h>
#include "../../AppState.h"
#include "../../Display.h"
#include "../../GfxText.h"
#include "../../NetManager.h"
#include "../../WeatherIcons.h"
#include "Picopixel.h"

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
    case 57: return "Frz drizzle";
    case 61:
    case 63:
    case 65: return "Rain";
    case 66:
    case 67: return "Frz rain";
    case 71:
    case 73:
    case 75: return "Snow";
    case 77: return "Snow";
    case 80:
    case 81:
    case 82: return "Rain showers";
    case 85:
    case 86: return "Snow showers";
    case 95: return "Storm";
    case 96:
    case 99: return "Storm + hail";
    default: return "--";
  }
}

// Lopaka-derived compact layout assets, in Adafruit-GFX's MSB-first bitmap
// format. Draw them manually so the page remains on the U8g2 renderer.
const unsigned char PROGMEM kArrowDown[] = {0x20, 0x20, 0x20, 0x20,
                                             0xa8, 0x70, 0x20};
const unsigned char PROGMEM kArrowUp[] = {0x20, 0x70, 0xa8, 0x20,
                                           0x20, 0x20, 0x20};
void drawBitmap(U8G2 &gfx, int x, int y, const unsigned char *bitmap, int w,
                int h) {
  int rowBytes = (w + 7) / 8;
  for (int row = 0; row < h; row++) {
    for (int col = 0; col < w; col++) {
      uint8_t b = pgm_read_byte(bitmap + row * rowBytes + (col >> 3));
      if (b & (0x80 >> (col & 7))) gfx.drawPixel(x + col, y + row);
    }
  }
}

// Exact bitmap data from Adafruit-GFX's built-in, fixed-width 5x7 font.
// U8g2's 5x7 font has different glyphs and baseline semantics.
const uint8_t PROGMEM kAdafruitDigits[10][5] = {
    {0x3e, 0x51, 0x49, 0x45, 0x3e}, {0x00, 0x42, 0x7f, 0x40, 0x00},
    {0x72, 0x49, 0x49, 0x49, 0x46}, {0x21, 0x41, 0x49, 0x4d, 0x33},
    {0x18, 0x14, 0x12, 0x7f, 0x10}, {0x27, 0x45, 0x45, 0x45, 0x39},
    {0x3c, 0x4a, 0x49, 0x49, 0x31}, {0x41, 0x21, 0x11, 0x09, 0x07},
    {0x36, 0x49, 0x49, 0x49, 0x36}, {0x46, 0x49, 0x49, 0x29, 0x1e},
};
const uint8_t PROGMEM kAdafruitUpper[26][5] = {
    {0x7c,0x12,0x11,0x12,0x7c},{0x7f,0x49,0x49,0x49,0x36},
    {0x3e,0x41,0x41,0x41,0x22},{0x7f,0x41,0x41,0x41,0x3e},
    {0x7f,0x49,0x49,0x49,0x41},{0x7f,0x09,0x09,0x09,0x01},
    {0x3e,0x41,0x41,0x51,0x73},{0x7f,0x08,0x08,0x08,0x7f},
    {0x00,0x41,0x7f,0x41,0x00},{0x20,0x40,0x41,0x3f,0x01},
    {0x7f,0x08,0x14,0x22,0x41},{0x7f,0x40,0x40,0x40,0x40},
    {0x7f,0x02,0x1c,0x02,0x7f},{0x7f,0x04,0x08,0x10,0x7f},
    {0x3e,0x41,0x41,0x41,0x3e},{0x7f,0x09,0x09,0x09,0x06},
    {0x3e,0x41,0x51,0x21,0x5e},{0x7f,0x09,0x19,0x29,0x46},
    {0x26,0x49,0x49,0x49,0x32},{0x03,0x01,0x7f,0x01,0x03},
    {0x3f,0x40,0x40,0x40,0x3f},{0x1f,0x20,0x40,0x20,0x1f},
    {0x3f,0x40,0x38,0x40,0x3f},{0x63,0x14,0x08,0x14,0x63},
    {0x03,0x04,0x78,0x04,0x03},{0x61,0x59,0x49,0x4d,0x43},
};
const uint8_t PROGMEM kAdafruitLower[26][5] = {
    {0x20,0x54,0x54,0x78,0x40},{0x7f,0x28,0x44,0x44,0x38},
    {0x38,0x44,0x44,0x44,0x28},{0x38,0x44,0x44,0x28,0x7f},
    {0x38,0x54,0x54,0x54,0x18},{0x00,0x08,0x7e,0x09,0x02},
    {0x18,0xa4,0xa4,0x9c,0x78},{0x7f,0x08,0x04,0x04,0x78},
    {0x00,0x44,0x7d,0x40,0x00},{0x20,0x40,0x40,0x3d,0x00},
    {0x7f,0x10,0x28,0x44,0x00},{0x00,0x41,0x7f,0x40,0x00},
    {0x7c,0x04,0x78,0x04,0x78},{0x7c,0x08,0x04,0x04,0x78},
    {0x38,0x44,0x44,0x44,0x38},{0xfc,0x18,0x24,0x24,0x18},
    {0x18,0x24,0x24,0x18,0xfc},{0x7c,0x08,0x04,0x04,0x08},
    {0x48,0x54,0x54,0x54,0x24},{0x04,0x04,0x3f,0x44,0x24},
    {0x3c,0x40,0x40,0x20,0x7c},{0x1c,0x20,0x40,0x20,0x1c},
    {0x3c,0x40,0x30,0x40,0x3c},{0x44,0x28,0x10,0x28,0x44},
    {0x4c,0x90,0x90,0x90,0x7c},{0x44,0x64,0x54,0x4c,0x44},
};

const uint8_t *adafruitGlyph(char c) {
  if (c >= '0' && c <= '9') return kAdafruitDigits[c - '0'];
  if (c >= 'A' && c <= 'Z') return kAdafruitUpper[c - 'A'];
  if (c >= 'a' && c <= 'z') return kAdafruitLower[c - 'a'];
  static const uint8_t PROGMEM punctuation[][5] = {
      {0, 0, 0, 0, 0},           // space
      {0x08, 0x08, 0x08, 0x08, 0x08},  // -
      {0x00, 0x60, 0x60, 0x00, 0x00},  // .
      {0x00, 0x36, 0x36, 0x00, 0x00},  // :
      {0x20, 0x10, 0x08, 0x04, 0x02},  // /
      {0x23, 0x13, 0x08, 0x64, 0x62},  // %
  };
  switch (c) {
    case ' ': return punctuation[0];
    case '-': return punctuation[1];
    case '.': return punctuation[2];
    case ':': return punctuation[3];
    case '/': return punctuation[4];
    case '%': return punctuation[5];
    default: return punctuation[0];
  }
}

void drawAdafruitText(U8G2 &gfx, int x, int y, const char *text,
                      uint8_t scale = 1, int clipLeft = 0,
                      int clipRight = 128) {
  for (const char *p = text; *p; p++) {
    const uint8_t *glyph = adafruitGlyph(*p);
    for (int row = 0; row < 7; row++) {
      for (int col = 0; col < 5; col++) {
        if (pgm_read_byte(glyph + col) & (1 << row)) {
          int pixelX = x + col * scale;
          if (pixelX >= clipLeft && pixelX + scale <= clipRight)
            gfx.drawBox(pixelX, y + row * scale, scale, scale);
        }
      }
    }
    x += 6 * scale;
  }
}

const WeatherIcons::Icon &iconForWeatherCode(int code, bool isDay) {
  using namespace WeatherIcons;
  if (code == 0) return isDay ? kSun : kMoon;
  if (code == 1) return isDay ? kCloudSunny : kMoon;
  if (code == 2) return isDay ? kCloudSunny : kCloud;
  if (code == 3 || code == 45 || code == 48) return kCloud;
  if (code == 56 || code == 57 || code == 66 || code == 67) return kCloudRain;
  if ((code >= 71 && code <= 77) || (code >= 85 && code <= 86))
    return kCloudSnow;
  if (code >= 95) return kCloudLightning;
  return kCloudRain;  // WMO drizzle, rain, and rain-showers codes.
}

// Supplied icons are MSB-first 17x16 bitmaps, except the 15x16 sun and moon.
// Center the smaller icons in the original 17x16 Lopaka icon slot.
void drawConditionIcon(U8G2 &gfx, int code, bool isDay, int x, int y) {
  const WeatherIcons::Icon &icon = iconForWeatherCode(code, isDay);
  int sourceRowBytes = (icon.width + 7) / 8;
  x += (17 - icon.width) / 2;

  for (int dy = 0; dy < icon.height; dy++) {
    for (int dx = 0; dx < icon.width; dx++) {
      uint8_t bits = pgm_read_byte(icon.bits + dy * sourceRowBytes + dx / 8);
      if (bits & (0x80 >> (dx & 7))) gfx.drawPixel(x + dx, y + dy);
    }
  }
}

const char *windDirection(float degrees) {
  if (isnan(degrees)) return "--";
  static constexpr const char *DIRECTIONS[] = {"N",  "NE", "E",  "SE",
                                                "S",  "SW", "W",  "NW"};
  return DIRECTIONS[((int)roundf(degrees / 45.0f)) % 8];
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
    Display::flush();
    return;
  }

  // Match the supplied Lopaka layout: fixed 5x7 labels and a Picopixel
  // degree glyph at the prescribed coordinates.
  String title = strlen(w.city) ? String(w.city) : String("Weather");
  // 17 fixed-width glyphs fit before the 17px icon at x=106.
  if (title.length() > 17) title = title.substring(0, 14) + "...";
  drawAdafruitText(gfx, 1, 1, title.c_str());
  // The dynamic icon replaces Lopaka's fixed bitmap in its 16x16 slot.
  drawConditionIcon(gfx, w.weatherCode, w.isDay, 106, 3);

  // Size and placement correspond to the source's default 5x7 font at 2x.
  char tnum[8];
  snprintf(tnum, sizeof(tnum), "%.0f", w.tempC);
  drawAdafruitText(gfx, 4, 16, tnum, 2);
  drawGfxText(gfx, 31, 21, "o", &Picopixel, 2);
  drawAdafruitText(gfx, 40, 18, "C");

  // Scroll a long condition through its fixed 51px display area.
  String condition = codeToText(w.weatherCode);
  constexpr int CONDITION_X = 77;
  constexpr int CONDITION_WIDTH = 51;
  constexpr uint32_t CONDITION_SCROLL_INTERVAL_MS = 100;
  int conditionWidth = condition.length() * 6;
  if (conditionCode_ != w.weatherCode || conditionWidth <= CONDITION_WIDTH) {
    conditionCode_ = w.weatherCode;
    conditionScrollOffset_ = 0;
  } else if (millis() - lastConditionScrollMs_ >=
             CONDITION_SCROLL_INTERVAL_MS) {
    lastConditionScrollMs_ = millis();
    int maxOffset = conditionWidth - CONDITION_WIDTH;
    conditionScrollOffset_ =
        (conditionScrollOffset_ >= maxOffset) ? 0 : conditionScrollOffset_ + 1;
  }
  drawAdafruitText(gfx, CONDITION_X - conditionScrollOffset_, 23,
                   condition.c_str(), 1, CONDITION_X,
                   CONDITION_X + CONDITION_WIDTH);

  char highLow[12], humidity[8], wind[14], precip[8];
  if (!isnan(w.highC) && !isnan(w.lowC)) {
    snprintf(highLow, sizeof(highLow), "%.0f/%.0f", w.highC, w.lowC);
  } else {
    strlcpy(highLow, "--/--", sizeof(highLow));
  }
  if (!isnan(w.humidityPct)) {
    snprintf(humidity, sizeof(humidity), "%.0f%%", w.humidityPct);
  } else {
    strlcpy(humidity, "--%", sizeof(humidity));
  }
  if (!isnan(w.windKph)) {
    snprintf(wind, sizeof(wind), "W:%.0fk %s", w.windKph,
             windDirection(w.windDirectionDeg));
  } else {
    strlcpy(wind, "W:--k --", sizeof(wind));
  }
  if (w.precipProbabilityPct > 0) {
    snprintf(precip, sizeof(precip), "P:%d%%", w.precipProbabilityPct);
  } else {
    precip[0] = '\0';
  }

  drawBitmap(gfx, 1, 40, kArrowUp, 5, 7);
  drawAdafruitText(gfx, 9, 40, highLow);
  drawBitmap(gfx, 41, 40, kArrowDown, 5, 7);
  char humidityLine[12];
  snprintf(humidityLine, sizeof(humidityLine), "H:%s", humidity);
  drawAdafruitText(gfx, 98, 41, humidityLine);
  drawAdafruitText(gfx, 1, 53, wind);
  if (precip[0]) drawAdafruitText(gfx, 98, 53, precip);

  Display::flush();
}
