#include "Display.h"
#include <Wire.h>
#include <string.h>
#include "AppState.h"
#include "Log.h"

// 1.3" 128x64 modules are almost always SH1106; some are SH1107. Swap the
// constructor below if your panel is SH1107. Both are supported by U8g2.
namespace {
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
// Monospace 6x10 body font: ~21 chars/line at 128px wide.
#define BODY_FONT u8g2_font_6x10_tf
}  // namespace

namespace Display {

void setBodyFont() { u8g2.setFont(BODY_FONT); }

void begin() {
  u8g2.setI2CAddress(0x3C << 1);
  u8g2.begin();
  u8g2.setBusClock(400000);
  u8g2.setFontMode(1);
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.clearBuffer();
  u8g2.sendBuffer();
  Log::info("Display initialized (SH1106 128x64)");
}

U8G2 &gfx() { return u8g2; }

void flush() {
  // SH1106 128x64 full-buffer is 1024 bytes. Skipping an unchanged frame
  // frees the shared I2C bus for the PCF8574 poller (~20 fps of identical
  // clock/menu frames was occupying the bus half the time).
  const size_t n = (size_t)u8g2.getBufferTileWidth() *
                   (size_t)u8g2.getBufferTileHeight() * 8;
  uint8_t *buf = u8g2.getBufferPtr();
  static uint8_t prev[1024];
  static size_t prevN = 0;
  if (buf && n <= sizeof(prev) && prevN == n && memcmp(buf, prev, n) == 0) {
    return;
  }
  if (buf && n <= sizeof(prev)) {
    memcpy(prev, buf, n);
    prevN = n;
  } else {
    prevN = 0;
  }
  i2cLock();
  u8g2.sendBuffer();
  i2cUnlock();
}

int width() { return u8g2.getDisplayWidth(); }
int height() { return u8g2.getDisplayHeight(); }

std::vector<String> wrapText(const String &text, int maxWidth) {
  std::vector<String> lines;

  // Measure with the body font so wrapping is independent of whatever font the
  // caller last set, and guard against a bad width.
  u8g2.setFont(BODY_FONT);
  if (maxWidth <= 0) maxWidth = u8g2.getDisplayWidth();

  // Split into paragraphs on explicit newlines, then word-wrap each.
  int paraStart = 0;
  int n = text.length();
  while (paraStart <= n) {
    int nl = text.indexOf('\n', paraStart);
    int paraEnd = (nl < 0) ? n : nl;
    String para = text.substring(paraStart, paraEnd);
    paraStart = paraEnd + 1;

    if (para.isEmpty()) {
      lines.push_back("");  // preserve blank line
      if (nl < 0) break;
      continue;
    }

    String line;
    int start = 0;
    int pn = para.length();
    while (start < pn) {
      int sp = para.indexOf(' ', start);
      String word =
          (sp < 0) ? para.substring(start) : para.substring(start, sp);
      start = (sp < 0) ? pn : sp + 1;
      if (word.isEmpty()) continue;

      String candidate = line.isEmpty() ? word : line + " " + word;
      if (u8g2.getStrWidth(candidate.c_str()) <= maxWidth) {
        line = candidate;
        continue;
      }

      if (!line.isEmpty()) {
        lines.push_back(line);
        line = "";
      }
      // Hard-split a single word that is too long for one line.
      while (u8g2.getStrWidth(word.c_str()) > maxWidth && word.length() > 1) {
        int cut = word.length();
        while (cut > 1 &&
               u8g2.getStrWidth(word.substring(0, cut).c_str()) > maxWidth) {
          cut--;
        }
        lines.push_back(word.substring(0, cut));
        word = word.substring(cut);
      }
      line = word;
    }
    if (!line.isEmpty()) lines.push_back(line);

    if (nl < 0) break;
  }
  return lines;
}

int drawWrappedLines(const std::vector<String> &lines, int topY, int lineHeight,
                     int maxLines, int scrollLine) {
  int total = (int)lines.size();
  if (scrollLine < 0) scrollLine = 0;
  if (scrollLine > total - 1) scrollLine = (total > 0) ? total - 1 : 0;

  int y = topY;
  for (int i = 0; i < maxLines; i++) {
    int idx = scrollLine + i;
    if (idx >= total) break;
    u8g2.drawStr(0, y, lines[idx].c_str());
    y += lineHeight;
  }
  return total;
}

void drawHeader(const String &title) {
  int w = u8g2.getStrWidth(title.c_str());
  int x = (u8g2.getDisplayWidth() - w) / 2;
  u8g2.drawStr(x, 8, title.c_str());
  u8g2.drawHLine(0, 11, u8g2.getDisplayWidth());
}

}  // namespace Display
