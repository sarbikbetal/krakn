#pragma once
#include <U8g2lib.h>
#include <vector>

// Owns the OLED (SH1106/SH1107 128x64 I2C) and shared drawing helpers.
// Pages call gfx() directly plus these helpers so features like word-wrap and
// scrolling are available to any current or future page.
namespace Display {
void begin();
U8G2 &gfx();

int width();
int height();

// Select the standard body font used for wrapped text.
void setBodyFont();

// Word-wrap `text` to the current font so each line fits within `maxWidth`
// pixels. Splits on spaces; hard-splits words longer than a line.
std::vector<String> wrapText(const String &text, int maxWidth);

// Draw wrapped `lines` starting at pixel y=`topY`, showing at most
// `maxLines` beginning at `scrollLine`. Returns the total number of lines
// (so callers can clamp scroll offsets).
int drawWrappedLines(const std::vector<String> &lines, int topY, int lineHeight,
                     int maxLines, int scrollLine);

// Centered single-line header text at the top; returns baseline y used.
void drawHeader(const String &title);
}  // namespace Display
