#include "PwnFace.h"

namespace {
constexpr int EYE_R = 9;
constexpr int EYE_DX = 18;

bool blinking() {
  uint32_t t = millis() % 3200;
  return t > 3050;  // a brief close near the end of each 3.2s cycle
}

void drawEye(U8G2 &gfx, int ex, int ey, PwnFace::Mood mood, bool blink) {
  using namespace PwnFace;
  if (mood == MOOD_SLEEP || blink) {
    gfx.drawHLine(ex - EYE_R, ey, EYE_R * 2);
    return;
  }
  switch (mood) {
    case MOOD_EXCITED:
      gfx.drawLine(ex - EYE_R, ey + 3, ex, ey - 5);
      gfx.drawLine(ex, ey - 5, ex + EYE_R, ey + 3);
      break;
    case MOOD_SAD:
      gfx.drawCircle(ex, ey, EYE_R);
      gfx.drawDisc(ex, ey + 3, 2);
      break;
    case MOOD_COOL:
      gfx.drawBox(ex - EYE_R, ey - 4, EYE_R * 2, 8);
      break;
    case MOOD_LOOK_L:
      gfx.drawCircle(ex, ey, EYE_R);
      gfx.drawDisc(ex - 3, ey, 3);
      break;
    case MOOD_LOOK_R:
      gfx.drawCircle(ex, ey, EYE_R);
      gfx.drawDisc(ex + 3, ey, 3);
      break;
    default:  // MOOD_AWAKE
      gfx.drawCircle(ex, ey, EYE_R);
      gfx.drawDisc(ex, ey, 3);
      break;
  }
}

void drawMouth(U8G2 &gfx, int cx, int cy, PwnFace::Mood mood) {
  using namespace PwnFace;
  switch (mood) {
    case MOOD_EXCITED:
      gfx.drawLine(cx - 12, cy, cx, cy + 6);
      gfx.drawLine(cx, cy + 6, cx + 12, cy);
      break;
    case MOOD_SAD:
      gfx.drawLine(cx - 10, cy + 3, cx, cy - 2);
      gfx.drawLine(cx, cy - 2, cx + 10, cy + 3);
      break;
    case MOOD_SLEEP:
      gfx.drawStr(cx - 8, cy + 4, "zzz");
      break;
    default:
      gfx.drawHLine(cx - 10, cy, 20);
      break;
  }
}
}  // namespace

namespace PwnFace {

void drawFace(U8G2 &gfx, Mood mood, int cx, int cy) {
  bool blink = blinking();
  drawEye(gfx, cx - EYE_DX, cy, mood, blink);
  drawEye(gfx, cx + EYE_DX, cy, mood, blink);
  drawMouth(gfx, cx, cy + 14, mood);
}

}  // namespace PwnFace
