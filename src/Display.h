#pragma once
#include <U8g2lib.h>
#include <vector>

// Owns the OLED (SH1106/SH1107 128x64 I2C) and shared drawing helpers.
// Pages call gfx() directly plus these helpers so features like word-wrap and
// scrolling are available to any current or future page.
namespace Display {
void begin();
U8G2 &gfx();

// Pushes the current u8g2 buffer to the OLED over I2C, serialized against
// the shared bus (SHT31, the PCF8574 button expander) via g_i2cMutex.
// Pages should call this instead of gfx().sendBuffer() directly: unlike the
// old convention of holding the I2C lock around a whole Page::render() call
// (including the per-tool tick()/scan/sniff work several tools do once per
// render), this only takes the lock for the actual byte transfer -- the
// part that genuinely needs the bus -- so a slow render doesn't starve the
// button-poll task out of the mutex for the whole frame.
void flush();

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
