#include "HotspotPage.h"
#include "../../Display.h"
#include "../../modules/pwnagotchi/LootServer.h"
#include "../../modules/pwnagotchi/LootSniffer.h"
#include "../../modules/pwnagotchi/PcapStore.h"
#include "../../modules/pwnagotchi/SdStore.h"
#include "../../modules/pwnagotchi/SoftApHost.h"

void HotspotPage::onEnter() {
  SoftApHost::start();
  ipStr_ = SoftApHost::ip();
  LootServer::begin(PcapStore::BACKEND_PSRAM, &LootSniffer::get());
}

void HotspotPage::onExit() {
  LootServer::end();
  SoftApHost::stop();
  SdStore::end();
  // Leave PSRAM loot resident so a later Hotspot / exfil session can
  // serve it; a new capture begin() clears targets.
}

void HotspotPage::onButton(ButtonId btn) {
  // RESET clears resident PSRAM loot (frees budget) without leaving.
  if (btn == BTN_RESET) {
    LootSniffer::get().releaseLoot();
  }
}

void HotspotPage::render(U8G2 &gfx) {
  LootServer::loop();
  gfx.clearBuffer();
  SoftApHost::renderReady(gfx, ipStr_, LootSniffer::get().lootCount(), true,
                          "RESET clear");
  Display::flush();
}
