#include "QrRender.h"
#include <qrcode.h>

namespace QrRender {

void draw(U8G2 &gfx, const String &text, int originX, int originY,
          int scale) {
  // Version 3 (29x29 modules) encodes a "http://192.168.xxx.xxx/"-length URL
  // at ECC LOW (~53 byte capacity). At scale=2 that is 58x58 — fits a 128x64
  // panel when drawn near y=0 (no header) with labels in the right column.
  constexpr uint8_t VERSION = 3;
  QRCode qrcode;
  uint8_t data[qrcode_getBufferSize(VERSION)];
  if (qrcode_initText(&qrcode, data, VERSION, ECC_LOW, text.c_str()) != 0) {
    return;
  }

  for (uint8_t y = 0; y < qrcode.size; y++) {
    for (uint8_t x = 0; x < qrcode.size; x++) {
      if (qrcode_getModule(&qrcode, x, y)) {
        gfx.drawBox(originX + x * scale, originY + y * scale, scale, scale);
      }
    }
  }
}

}  // namespace QrRender
