#pragma once
#include "../../Page.h"
#include "../../WifiChannelScanner.h"
#include "../../modules/pwnagotchi/HandshakeSniffer.h"
#include "../../modules/pwnagotchi/LootSniffer.h"
#include "../../modules/pwnagotchi/PcapStore.h"
#include "../../modules/wifi_atk/DeauthFlood.h"
#include "../../modules/wifi_atk/StationSniffer.h"
#include "ApDetailView.h"
#include "ApListView.h"

// Wifi category tool: AP explorer with an attack menu reachable from the
// per-AP detail popup (SET). Attack modes:
//   - Deauth Flood: continuous mgmt-frame flood against that BSSID
//   - Brucegotchi: HandshakeSniffer locked onto that one AP; on stop with
//     >=1 handshake, reuses the main Brucegotchi exfil path (SD /loot or
//     PSRAM + HTTP loot server with QR)
//   - Station Scan: promiscuous client discovery; SET opens Deauth client /
//     Capture HS against the selected STA
// RESET pauses list scanning; SET resumes it (when not in detail/attack).
class WifiScannerPage : public Page {
 public:
  const char *name() const override { return "WiFi Scan"; }
  void onEnter() override;
  void onExit() override;
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;
  // Attack / exfil sub-views own LEFT as "back", not ring/menu navigation.
  bool consumesLeft() const override;

 private:
  enum View {
    VIEW_LIST,
    VIEW_DETAIL,
    VIEW_ATTACK_MENU,
    VIEW_DEAUTH_FLOOD,
    VIEW_BRUCEGOTCHI,
    VIEW_BRUCE_SD_DONE,
    VIEW_BRUCE_EXFIL_WAIT,
    VIEW_BRUCE_EXFIL_READY,
    VIEW_STATION_SCAN,
    VIEW_STATION_ACTION,
  };

  static constexpr int OPT_DEAUTH_FLOOD = 0;
  static constexpr int OPT_BRUCEGOTCHI = 1;
  static constexpr int OPT_STATION_SCAN = 2;
  static constexpr int OPT_COUNT = 3;

  static constexpr int STA_ACT_DEAUTH = 0;
  static constexpr int STA_ACT_CAPTURE = 1;
  static constexpr int STA_ACT_COUNT = 2;

  static constexpr uint32_t STA_WAIT_TIMEOUT_MS = 12000;

  void stopAttacks();
  void startSelectedAttack();
  bool copySelectedAp(ApInfo &out);
  void startStationAction();

  // Stop targeted Brucegotchi: if HS>=1, keep loot and enter SD/exfil UI;
  // otherwise discard and return to AP detail.
  void stopBruceAndMaybeExfil();
  void startBruceLootSoftAp();
  void teardownBruceExfil();
  void leaveBruceExfil();  // teardown + back to detail (PSRAM kept for Hotspot)

  void renderAttackMenu(U8G2 &gfx, const ApInfo &ap);
  void renderDeauthFlood(U8G2 &gfx);
  void renderBrucegotchi(U8G2 &gfx);
  void renderBruceSdDone(U8G2 &gfx);
  void renderBruceExfilWait(U8G2 &gfx);
  void renderBruceExfilReady(U8G2 &gfx);
  void renderStationScan(U8G2 &gfx);
  void renderStationAction(U8G2 &gfx);

  WifiChannelScanner scanner_;
  ApListView list_;
  ApDetailView apDetail_;
  View view_ = VIEW_LIST;
  bool paused_ = false;

  int attackCursor_ = 0;
  ApInfo attackAp_;  // snapshot of the AP under attack

  int stationCursor_ = 0;
  int stationActionCursor_ = 0;
  uint8_t selectedStaMac_[6] = {0};

  DeauthFlood deauthFlood_;
  StationSniffer stationSniffer_;
  // Shared with Brucegotchi + System Hotspot so PSRAM loot stays downloadable.
  HandshakeSniffer &sniffer_ = LootSniffer::get();
  PcapStore::Backend bruceBackend_ = PcapStore::BACKEND_NONE;

  bool netAcquired_ = false;
  bool softApActive_ = false;
  uint32_t exfilStartMs_ = 0;
  String ipStr_;
};
