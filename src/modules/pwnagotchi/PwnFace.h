#pragma once
#include <U8g2lib.h>

// Pwnagotchi-style animated face (mood eyes/mouth). Status text is owned by
// HandshakeSniffer's live log ring and rendered by PwnagotchiPage -- not
// flavor phrases.
namespace PwnFace {
enum Mood {
  MOOD_AWAKE,    // RECON, nothing interesting nearby yet
  MOOD_LOOK_L,   // RECON, a target spotted (biases the "look" left/right)
  MOOD_LOOK_R,
  MOOD_EXCITED,  // INTERACT/WAIT, actively going for a target
  MOOD_COOL,     // WAIT succeeded -- handshake captured
  MOOD_SAD,      // WAIT timed out with nothing
  MOOD_SLEEP,    // deauth disabled / idle
};

// Draws eyes + mouth centered around (cx, cy), with a periodic blink driven
// off millis() (so callers don't need their own blink timer).
void drawFace(U8G2 &gfx, Mood mood, int cx, int cy);
}  // namespace PwnFace
