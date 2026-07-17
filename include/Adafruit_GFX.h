// Lightweight shim so Adafruit-GFX GFXfont header files (Petme8x8.h,
// Picopixel.h) that begin with `#include <Adafruit_GFX.h>` compile without the
// full Adafruit GFX library. They only need the GFXglyph/GFXfont definitions
// and PROGMEM. Rendering is done by our U8g2-based GfxText helper.
#pragma once
#include <Arduino.h>
#include "gfxfont.h"
