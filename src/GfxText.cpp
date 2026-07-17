#include "GfxText.h"
#include <Arduino.h>
#include <pgmspace.h>

void drawGfxText(U8G2 &gfx, int16_t x, int16_t y, const char *str,
                 const GFXfont *font, uint8_t scale) {
  if (!font || !str) return;
  uint16_t first = pgm_read_word(&font->first);
  uint16_t last = pgm_read_word(&font->last);
  GFXglyph *glyphs = (GFXglyph *)pgm_read_ptr(&font->glyph);
  uint8_t *bitmap = (uint8_t *)pgm_read_ptr(&font->bitmap);

  int16_t cursorX = x;
  for (const char *p = str; *p; ++p) {
    unsigned char c = (unsigned char)*p;
    if (c < first || c > last) continue;

    GFXglyph *g = &glyphs[c - first];
    uint8_t w = pgm_read_byte(&g->width);
    uint8_t h = pgm_read_byte(&g->height);
    uint8_t xa = pgm_read_byte(&g->xAdvance);
    int8_t xo = (int8_t)pgm_read_byte(&g->xOffset);
    int8_t yo = (int8_t)pgm_read_byte(&g->yOffset);
    uint16_t bo = pgm_read_word(&g->bitmapOffset);

    uint8_t bits = 0, bit = 0;
    for (uint8_t yy = 0; yy < h; yy++) {
      for (uint8_t xx = 0; xx < w; xx++) {
        if ((bit++ & 7) == 0) bits = pgm_read_byte(&bitmap[bo++]);
        if (bits & 0x80) {
          int px = cursorX + (xo + xx) * scale;
          int py = y + (yo + yy) * scale;
          if (scale == 1) {
            gfx.drawPixel(px, py);
          } else {
            gfx.drawBox(px, py, scale, scale);
          }
        }
        bits <<= 1;
      }
    }
    cursorX += (int16_t)xa * scale;
  }
}

int gfxStrWidth(const GFXfont *font, const char *str, uint8_t scale) {
  if (!font || !str) return 0;
  uint16_t first = pgm_read_word(&font->first);
  uint16_t last = pgm_read_word(&font->last);
  GFXglyph *glyphs = (GFXglyph *)pgm_read_ptr(&font->glyph);

  int width = 0;
  for (const char *p = str; *p; ++p) {
    unsigned char c = (unsigned char)*p;
    if (c < first || c > last) continue;
    width += (int)pgm_read_byte(&glyphs[c - first].xAdvance) * scale;
  }
  return width;
}
