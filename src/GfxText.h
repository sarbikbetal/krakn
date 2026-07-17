#pragma once
#include <U8g2lib.h>
#include "gfxfont.h"

// Renders Adafruit-GFX GFXfont glyphs directly onto a U8g2 buffer, so the exact
// GFXfont files (Petme8x8, Picopixel, ...) can be used with our U8g2 display.
// (x, y) is the text baseline, matching Adafruit-GFX cursor semantics for
// custom fonts. `scale` mimics Adafruit's setTextSize().
void drawGfxText(U8G2 &gfx, int16_t x, int16_t y, const char *str,
                 const GFXfont *font, uint8_t scale = 1);

// Total advance width (in pixels) of `str` in `font` at `scale`.
int gfxStrWidth(const GFXfont *font, const char *str, uint8_t scale = 1);
