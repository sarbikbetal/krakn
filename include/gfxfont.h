// Adafruit-GFX font structures. This matches Adafruit_GFX's gfxfont.h so that
// standard GFXfont header files (e.g. Petme8x8.h, Picopixel.h) can be included
// and rendered onto the U8g2 buffer via GfxText.
#ifndef _GFXFONT_H_
#define _GFXFONT_H_

#include <stdint.h>

typedef struct {
  uint16_t bitmapOffset;  // pointer into GFXfont->bitmap
  uint8_t width;          // bitmap dimensions in pixels
  uint8_t height;
  uint8_t xAdvance;       // distance to advance cursor (x axis)
  int8_t xOffset;         // x dist from cursor pos to UL corner
  int8_t yOffset;         // y dist from cursor pos to UL corner
} GFXglyph;

typedef struct {
  uint8_t *bitmap;   // glyph bitmaps, concatenated
  GFXglyph *glyph;   // glyph array
  uint16_t first;    // ASCII extents (first char)
  uint16_t last;     // ASCII extents (last char)
  uint8_t yAdvance;  // newline distance (y axis)
} GFXfont;

#endif  // _GFXFONT_H_
