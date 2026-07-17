#include "ClockPage.h"
#include <pgmspace.h>
#include <time.h>
#include "../AppState.h"
#include "../GfxText.h"
#include "../NetManager.h"
#include "gfxfont.h"

// Use the exact Adafruit-GFX fonts from the mockup when their headers are
// available (drop Petme8x8.h and Picopixel.h into the include/ folder).
#if defined(__has_include)
#if __has_include("Petme8x8.h") && __has_include("Picopixel.h")
#include "Petme8x8.h"
#include "Picopixel.h"
#define HAVE_GFX_FONTS 1
#endif
#endif

namespace {
// Icon bitmaps in Adafruit-GFX format (MSB-first, row-padded to whole bytes).
const unsigned char PROGMEM kTempIcon[] = {
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x02, 0x80, 0x02, 0x80, 0x02,
    0x80, 0x02, 0x80, 0x02, 0x80, 0x02, 0x80, 0x04, 0x40, 0x07, 0xc0,
    0x07, 0xc0, 0x03, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};  // 16x16
const unsigned char PROGMEM kHumidityIcon[] = {
    0x10, 0x00, 0x18, 0x00, 0x38, 0x00, 0x3c, 0x00, 0x7e, 0x00, 0x7e, 0x00, 0xfb,
    0x00, 0xfd, 0x00, 0xfd, 0x80, 0xff, 0x80, 0x7f, 0x00, 0x7e, 0x00, 0x1c,
    0x00};  // 9x13

// Draw an Adafruit-GFX style bitmap (bit 7 = leftmost pixel) via U8g2 pixels.
void drawGfxBitmap(U8G2 &gfx, int x, int y, const unsigned char *bmp, int w,
                   int h) {
  int rowBytes = (w + 7) / 8;
  for (int j = 0; j < h; j++) {
    for (int i = 0; i < w; i++) {
      uint8_t b = pgm_read_byte(bmp + j * rowBytes + (i >> 3));
      if (b & (0x80 >> (i & 7))) gfx.drawPixel(x + i, y + j);
    }
  }
}

// WiFi glyph: lower-left triangle of increasing width (4x4), from the mockup.
void drawWifi(U8G2 &gfx, int x, int y) {
  for (int row = 0; row < 4; row++)
    for (int col = 0; col < 4; col++)
      if (col >= 3 - row) gfx.drawPixel(x + col, y + row);
}

void formatTime(char *timeStr, size_t tn, char *ampm, size_t an, char *dateStr,
                size_t dn) {
  strcpy(timeStr, "--:--");
  ampm[0] = '\0';
  strcpy(dateStr, "Syncing...");
  if (!Net::timeValid()) return;

  time_t now = time(nullptr);
  struct tm tmv;
  localtime_r(&now, &tmv);

  int hour12 = tmv.tm_hour % 12;
  if (hour12 == 0) hour12 = 12;
  snprintf(timeStr, tn, "%d:%02d", hour12, tmv.tm_min);
  strlcpy(ampm, tmv.tm_hour < 12 ? "AM" : "PM", an);

  char wd[8], mo[8], yr[4];
  strftime(wd, sizeof(wd), "%a", &tmv);
  strftime(mo, sizeof(mo), "%b", &tmv);
  strftime(yr, sizeof(yr), "%y", &tmv);
  snprintf(dateStr, dn, "%s, %d %s '%s", wd, tmv.tm_mday, mo, yr);
}
}  // namespace

void ClockPage::render(U8G2 &gfx) {
  gfx.clearBuffer();

  char timeStr[8], ampm[3], dateStr[28];
  formatTime(timeStr, sizeof(timeStr), ampm, sizeof(ampm), dateStr,
             sizeof(dateStr));
  SensorReading r = State::sensor();

  char tempStr[6] = "--";
  char humStr[6] = "--";
  if (r.valid) {
    snprintf(tempStr, sizeof(tempStr), "%.0f", r.tempC);
    snprintf(humStr, sizeof(humStr), "%.0f%%", r.humidity);
  }

#ifdef HAVE_GFX_FONTS
  // Exact layout from the mockup, using Petme8x8 + Picopixel (baseline coords).
  drawGfxText(gfx, 1, 5, "DeskMate", &Picopixel);
  if (Net::isConnected()) drawWifi(gfx, 123, 1);

  // Date: Adafruit default 6x8 font -> nearest U8g2 built-in, centered.
  gfx.setFont(u8g2_font_6x10_tf);
  gfx.drawStr((gfx.getDisplayWidth() - gfx.getStrWidth(dateStr)) / 2, 19,
              dateStr);

  // Big time (Petme8x8 @ 2x) + AM/PM.
  drawGfxText(gfx, 8, 45, timeStr, &Petme8x8, 2);
  if (ampm[0]) {
    int px = 8 + gfxStrWidth(&Petme8x8, timeStr, 2) + 6;
    drawGfxText(gfx, px, 45, ampm, &Petme8x8, 2);
  }

  // Sensors.
  drawGfxBitmap(gfx, 0, 48, kTempIcon, 16, 16);
  drawGfxBitmap(gfx, 90, 49, kHumidityIcon, 9, 13);
  drawGfxText(gfx, 16, 60, tempStr, &Petme8x8);
  int degX = 16 + gfxStrWidth(&Petme8x8, tempStr);
  drawGfxText(gfx, degX, 52, "o", &Picopixel);  // degree symbol
  drawGfxText(gfx, degX + 4, 60, "C", &Petme8x8);
  drawGfxText(gfx, 103, 60, humStr, &Petme8x8);
#else
  // Fallback layout using built-in U8g2 fonts (no external font files present).
  gfx.setFont(u8g2_font_5x7_tf);
  gfx.drawStr(0, 6, "DeskMate");
  if (Net::isConnected()) drawWifi(gfx, 123, 1);

  gfx.setFont(u8g2_font_6x10_tf);
  gfx.drawStr((gfx.getDisplayWidth() - gfx.getStrWidth(dateStr)) / 2, 18,
              dateStr);

  gfx.setFont(u8g2_font_logisoso28_tn);
  int wt = gfx.getStrWidth(timeStr);
  gfx.setFont(u8g2_font_9x15B_tr);
  int wa = ampm[0] ? gfx.getStrWidth(ampm) : 0;
  int total = wt + (wa ? 3 + wa : 0);
  int x0 = (gfx.getDisplayWidth() - total) / 2;
  gfx.setFont(u8g2_font_logisoso28_tn);
  gfx.drawStr(x0, 46, timeStr);
  if (wa) {
    gfx.setFont(u8g2_font_9x15B_tr);
    gfx.drawStr(x0 + wt + 3, 34, ampm);
  }

  drawGfxBitmap(gfx, 0, 49, kTempIcon, 16, 16);
  drawGfxBitmap(gfx, 80, 51, kHumidityIcon, 9, 13);
  gfx.setFont(u8g2_font_8x13B_tf);
  gfx.drawStr(18, 63, tempStr);
  if (r.valid) {
    int cx = 18 + gfx.getStrWidth(tempStr) + 3;
    gfx.drawCircle(cx, 53, 2, U8G2_DRAW_ALL);
    gfx.drawStr(cx + 4, 63, "C");
  }
  gfx.drawStr(93, 63, humStr);
#endif

  gfx.sendBuffer();
}
