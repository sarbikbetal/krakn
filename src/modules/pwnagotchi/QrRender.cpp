#include "QrRender.h"
#include <qrcode.h>

namespace QrRender {

void draw(U8G2 &gfx, const String &text, int originX, int originY,
          int scale) {
  // Version 3 (29x29 modules) comfortably encodes a
  // "http://192.168.xxx.xxx/"-length URL at ECC LOW (~53 byte capacity) and,
  // at scale=2, fits within the 128x64 panel alongside a couple of text
  // lines.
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
