#include "SoftApHost.h"
#include <WiFi.h>
#include "../../NetManager.h"
#include "QrRender.h"

namespace {
bool g_active = false;
}  // namespace

namespace SoftApHost {

void start() {
  if (g_active) return;
  Net::parkRadio();
  WiFi.mode(WIFI_AP);
  WiFi.softAP(SSID, PASS);
  g_active = true;
}

void stop() {
  if (!g_active) return;
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  g_active = false;
  Net::unparkRadio();
}

bool active() { return g_active; }

String ip() { return WiFi.softAPIP().toString(); }

void renderReady(U8G2 &gfx, const String &ipStr, int handshakeCount,
                 bool softAp, const char *doneHint) {
  // QR is 58x58 at scale=2; y=3 centers it on 64px height (no header).
  QrRender::draw(gfx, "http://" + ipStr + "/", 0, 3, 2);

  constexpr int TX = 62;
  gfx.setFont(u8g2_font_4x6_tr);
  if (softAp) {
    gfx.drawStr(TX, 10, "AP: DeskMate");
    gfx.drawStr(TX, 20, "pass: loot1234");
  } else {
    gfx.drawStr(TX, 10, "STA loot");
  }
  gfx.drawStr(TX, 32, ipStr.c_str());
  char hs[24];
  snprintf(hs, sizeof(hs), "%d HS", handshakeCount);
  gfx.drawStr(TX, 42, hs);
  if (doneHint && doneHint[0]) gfx.drawStr(TX, 58, doneHint);
}

}  // namespace SoftApHost
