#pragma once
#include <U8g2lib.h>

// Renders a URL as a QR code on the OLED using ricmoo/QRCode.
namespace QrRender {
// Draws at (originX, originY) with `scale` pixels per module. Version 3
// (29x29 modules) covers a "http://192.168.xxx.xxx/"-length URL at ECC LOW.
// Default scale=2 → 58x58px; place near y=0 on a 128x64 panel (no header).
void draw(U8G2 &gfx, const String &text, int originX, int originY,
          int scale = 2);
}  // namespace QrRender
