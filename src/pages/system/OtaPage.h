#pragma once
#include "../../Page.h"

// System category tool: the one place OTA firmware flashing (`pio run -t
// upload -e deskmate_ota`) is guaranteed to work now that WiFi is off by
// default (see NetManager). Opening this page holds the connection open
// (Net::acquire()) for as long as it's on screen and releases it on exit,
// so leaving the page frees the radio again instead of leaving WiFi
// parked on indefinitely.
class OtaPage : public Page {
 public:
  const char *name() const override { return "OTA Update"; }
  void onEnter() override;
  void onExit() override;
  void render(U8G2 &gfx) override;
};
