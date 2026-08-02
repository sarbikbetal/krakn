#pragma once
#include "../../Page.h"
#include "../../modules/pwnagotchi/HandshakeSniffer.h"
#include "../../modules/pwnagotchi/LootSniffer.h"
#include "../../modules/pwnagotchi/PcapStore.h"
#include "../../modules/pwnagotchi/PwnFace.h"

// Wifi category tool: Brucegotchi-style handshake capture (Bruce's
// Brucegotchi, SRC_SUMMARY.md #14), adapted to this board's single radio
// and OLED. Storage path is decided once per session at onEnter(), based on
// SD card presence:
//   - SD present: handshakes are written straight to /loot/*.pcap as
//     they're captured; SET just stops the radio and shows a summary.
//   - No SD: handshakes accumulate in a PSRAM-backed PcapStore per target;
//     SET stops the radio and serves loot over HTTP (saved STA WiFi via
//     Net::acquire so weather wake cannot idle-disconnect; SoftAP fallback
//     if STA fails) with an on-screen QR.
class PwnagotchiPage : public Page {
 public:
  const char *name() const override { return "Brucegotchi"; }
  void onEnter() override;
  void onExit() override;
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;

 private:
  enum ViewState {
    VIEW_CAPTURING,
    VIEW_SD_DONE,
    VIEW_EXFIL_STA_WAIT,
    VIEW_EXFIL_READY,
  };

  void startSession();
  void stopCaptureAndExfil();
  void startLootSoftAp();
  void teardownExfil();

  void renderCapturing(U8G2 &gfx);
  void renderSdDone(U8G2 &gfx);
  void renderExfilWait(U8G2 &gfx);
  void renderExfilReady(U8G2 &gfx);
  PwnFace::Mood currentMood();

  HandshakeSniffer &sniffer_ = LootSniffer::get();
  PcapStore::Backend backend_ = PcapStore::BACKEND_NONE;
  ViewState state_ = VIEW_CAPTURING;

  // Edge-detects a WAIT->RECON transition so a brief "got it"/"nothing"
  // face flash can be shown, since HandshakeSniffer itself only exposes
  // steady-state phase/counts, not transition events.
  HandshakeSniffer::Phase prevPhase_ = HandshakeSniffer::RECON;
  int prevHandshakeCount_ = 0;
  uint32_t resultFlashUntil_ = 0;
  bool resultGood_ = false;

  bool netAcquired_ = false;
  bool softApActive_ = false;
  uint32_t exfilStartMs_ = 0;
  String ipStr_;

  static constexpr uint32_t STA_WAIT_TIMEOUT_MS = 12000;
};
