#include "OtaPage.h"
#include "../../Config.h"
#include "../../NetManager.h"
#include "../../Display.h"

namespace {
// A little longer than most WiFi-idle grace windows so briefly glancing
// away and back doesn't force a full reconnect.
constexpr uint32_t LINGER_MS = 5000;
}  // namespace

void OtaPage::onEnter() { Net::acquire(); }

void OtaPage::onExit() {
  Net::wake(LINGER_MS);
  Net::release();
}

void OtaPage::render(U8G2 &gfx) {
  gfx.clearBuffer();
  gfx.setFont(u8g2_font_5x7_tf);
  gfx.drawStr(0, 7, "OTA UPDATE");
  gfx.drawHLine(0, 9, 128);

  if (g_config.wifiSsid().isEmpty()) {
    gfx.drawStr(4, 30, "No WiFi configured");
    gfx.drawStr(4, 40, "Use serial: WIFI");
    gfx.drawStr(4, 50, "<ssid> <password>");
    Display::flush();
    return;
  }

  if (!Net::isConnected()) {
    gfx.drawStr(4, 28, "Connecting to");
    gfx.drawStr(4, 38, g_config.wifiSsid().c_str());
    gfx.drawStr(4, 55, "...");
    Display::flush();
    return;
  }

  char line[32];
  gfx.drawStr(4, 24, "Connected:");
  snprintf(line, sizeof(line), "%s", g_config.wifiSsid().c_str());
  gfx.drawStr(4, 34, line);
  gfx.drawStr(4, 46, Net::localIp().toString().c_str());
  gfx.drawStr(4, 58, "Ready: deskmate.local");
  Display::flush();
}
