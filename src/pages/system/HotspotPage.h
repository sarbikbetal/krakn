#pragma once
#include "../../Page.h"

// System tool: SoftAP "DeskMate" + HTTP loot server over PSRAM captures
// and SD /loot (same SoftApHost / LootServer / LootSniffer path as
// Brucegotchi exfil).
class HotspotPage : public Page {
 public:
  const char *name() const override { return "WiFi Hotspot"; }
  void onEnter() override;
  void onExit() override;
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;

 private:
  String ipStr_;
};
