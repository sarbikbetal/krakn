#include "PwnagotchiPage.h"
#include <WiFi.h>
#include "../../Config.h"
#include "../../Display.h"
#include "../../NetManager.h"
#include "../../modules/pwnagotchi/LootServer.h"
#include "../../modules/pwnagotchi/QrRender.h"
#include "../../modules/pwnagotchi/SdStore.h"

void PwnagotchiPage::startSession() {
  teardownExfil();
  bool sdOk = SdStore::begin();
  backend_ = sdOk ? PcapStore::BACKEND_SD : PcapStore::BACKEND_PSRAM;
  sniffer_.begin(backend_);
  state_ = VIEW_CAPTURING;
  prevPhase_ = HandshakeSniffer::RECON;
  prevHandshakeCount_ = 0;
  resultFlashUntil_ = 0;
}

void PwnagotchiPage::startLootSoftAp() {
  if (netAcquired_) {
    Net::release();
    netAcquired_ = false;
  }
  // Park so WeatherTask wake()/STA retries cannot tear SoftAP down.
  Net::parkRadio();
  WiFi.mode(WIFI_AP);
  WiFi.softAP("DeskMate-Loot", "loot1234");
  ipStr_ = WiFi.softAPIP().toString();
  softApActive_ = true;
  LootServer::begin(PcapStore::BACKEND_PSRAM, &sniffer_);
  state_ = VIEW_EXFIL_READY;
}

void PwnagotchiPage::stopCaptureAndExfil() {
  sniffer_.end();
  if (backend_ == PcapStore::BACKEND_SD) {
    state_ = VIEW_SD_DONE;
    return;
  }
  // Prefer saved STA WiFi. Net::acquire() holds the link for the whole loot
  // session so weather/time wake expiry cannot idle-disconnect mid-download.
  if (g_config.wifiSsid().isEmpty()) {
    startLootSoftAp();
    return;
  }
  state_ = VIEW_EXFIL_STA_WAIT;
  exfilStartMs_ = millis();
  Net::acquire();
  netAcquired_ = true;
}

void PwnagotchiPage::teardownExfil() {
  LootServer::end();
  if (netAcquired_) {
    Net::release();
    netAcquired_ = false;
  }
  if (softApActive_) {
    // softAPdisconnect alone leaves the radio in WIFI_AP mode, which then
    // makes every subsequent Wifi tool's esp_wifi_set_channel()/promiscuous
    // calls fail or stall -- restore STA so NetManager and the scanners
    // see the same mode they started the session in.
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    softApActive_ = false;
    Net::unparkRadio();
  }
}

void PwnagotchiPage::onEnter() { startSession(); }

void PwnagotchiPage::onExit() {
  if (state_ == VIEW_CAPTURING) sniffer_.end();
  teardownExfil();
  SdStore::end();
  // Free any PSRAM loot left behind once the page is gone -- nothing can
  // serve it anymore. begin() also resets on the next session, but skipping
  // this would leave up to PSRAM_BUDGET spoken for until then.
  sniffer_.releaseLoot();
}

void PwnagotchiPage::onButton(ButtonId btn) {
  if (btn == BTN_SET) {
    if (state_ == VIEW_CAPTURING) stopCaptureAndExfil();
  } else if (btn == BTN_RESET) {
    if (state_ == VIEW_CAPTURING) sniffer_.end();
    startSession();
  } else if (btn == BTN_MIDDLE) {
    if (state_ == VIEW_CAPTURING) {
      sniffer_.setDeauthEnabled(!sniffer_.deauthEnabled());
    }
  }
}

PwnFace::Mood PwnagotchiPage::currentMood() {
  if (millis() < resultFlashUntil_) {
    return resultGood_ ? PwnFace::MOOD_COOL : PwnFace::MOOD_SAD;
  }
  if (!sniffer_.deauthEnabled() && sniffer_.phase() == HandshakeSniffer::RECON) {
    return PwnFace::MOOD_SLEEP;
  }
  switch (sniffer_.phase()) {
    case HandshakeSniffer::RECON:
      if (sniffer_.targetCount() == 0) return PwnFace::MOOD_AWAKE;
      return (millis() / 2000) % 2 == 0 ? PwnFace::MOOD_LOOK_L
                                        : PwnFace::MOOD_LOOK_R;
    case HandshakeSniffer::INTERACT:
    case HandshakeSniffer::WAIT:
    default:
      return PwnFace::MOOD_EXCITED;
  }
}

void PwnagotchiPage::renderCapturing(U8G2 &gfx) {
  sniffer_.tick();

  // Edge-detect WAIT -> RECON to flash a result face for a moment.
  HandshakeSniffer::Phase ph = sniffer_.phase();
  if (prevPhase_ == HandshakeSniffer::WAIT && ph == HandshakeSniffer::RECON) {
    resultGood_ = sniffer_.handshakeCount() > prevHandshakeCount_;
    resultFlashUntil_ = millis() + 1500;
  }
  prevPhase_ = ph;
  prevHandshakeCount_ = sniffer_.handshakeCount();

  gfx.setFont(u8g2_font_5x7_tf);
  const char *backendLabel =
      backend_ == PcapStore::BACKEND_SD ? "SD" : "PSRAM";
  char left[24];
  snprintf(left, sizeof(left), "BRUCEGOTCHI [%s]", backendLabel);
  gfx.drawStr(0, 7, left);
  char right[10];
  snprintf(right, sizeof(right), "CH%02d", sniffer_.currentChannel());
  gfx.drawStr(128 - gfx.getStrWidth(right), 7, right);
  gfx.drawHLine(0, 9, 128);

  PwnFace::Mood mood = currentMood();
  // Face sits higher so two live status lines fit between it and the stats
  // footer -- same events as Serial, truncated for the 128px OLED.
  PwnFace::drawFace(gfx, mood, 64, 20);

  gfx.setFont(u8g2_font_4x6_tr);
  int n = sniffer_.statusLineCount();
  for (int i = 0; i < n; i++) {
    gfx.drawStr(0, 46 + i * 7, sniffer_.statusLine(i));
  }

  char stats[44];
  const char *modeLabel = sniffer_.deauthEnabled() ? "ATK" : "PAS";
  const char *phaseLabel =
      sniffer_.phase() == HandshakeSniffer::RECON      ? "REKI"
      : sniffer_.phase() == HandshakeSniffer::INTERACT ? "INTR"
                                                       : "WAIT";
  snprintf(stats, sizeof(stats), "AP:%d HS:%d RX:%lu %s %s",
           sniffer_.targetCount(), sniffer_.handshakeCount(),
           (unsigned long)sniffer_.framesSeen(), modeLabel, phaseLabel);
  gfx.drawStr(0, 63, stats);
}

void PwnagotchiPage::renderSdDone(U8G2 &gfx) {
  gfx.setFont(u8g2_font_5x7_tf);
  gfx.drawStr(0, 7, "BRUCEGOTCHI - STOPPED");
  gfx.drawHLine(0, 9, 128);
  PwnFace::drawFace(gfx, PwnFace::MOOD_COOL, 64, 20);
  char line[40];
  snprintf(line, sizeof(line), "Saved %d handshake(s)", sniffer_.handshakeCount());
  gfx.setFont(u8g2_font_4x6_tr);
  gfx.drawStr(64 - gfx.getStrWidth(line) / 2, 46, line);
  gfx.drawStr(0, 58, "to SD /loot");
  gfx.drawStr(0, 63, "RESET to start a new session");
}

void PwnagotchiPage::renderExfilWait(U8G2 &gfx) {
  if (Net::isConnected()) {
    ipStr_ = Net::localIp().toString();
    softApActive_ = false;
    LootServer::begin(PcapStore::BACKEND_PSRAM, &sniffer_);
    // Keep netAcquired_ held until teardownExfil -- that is what stops
    // weather/time wake expiry from idle-disconnecting the loot server.
    state_ = VIEW_EXFIL_READY;
    return;
  }
  if (millis() - exfilStartMs_ > STA_WAIT_TIMEOUT_MS) {
    startLootSoftAp();
    return;
  }

  gfx.setFont(u8g2_font_5x7_tf);
  gfx.drawStr(0, 7, "BRUCEGOTCHI - EXFIL");
  gfx.drawHLine(0, 9, 128);
  PwnFace::drawFace(gfx, PwnFace::MOOD_AWAKE, 64, 22);
  gfx.setFont(u8g2_font_4x6_tr);
  gfx.drawStr(10, 51, "Joining saved WiFi...");
}

void PwnagotchiPage::renderExfilReady(U8G2 &gfx) {
  LootServer::loop();

  gfx.setFont(u8g2_font_5x7_tf);
  gfx.drawStr(0, 7, softApActive_ ? "AP: DeskMate-Loot" : "STA loot server");
  gfx.drawHLine(0, 9, 128);

  // QR on the left; all labels in the right column (x>=64).
  QrRender::draw(gfx, "http://" + ipStr_ + "/", 0, 11, 2);

  constexpr int TX = 64;
  gfx.setFont(u8g2_font_4x6_tr);
  gfx.drawStr(TX, 18, "Scan / visit:");
  gfx.drawStr(TX, 28, ipStr_.c_str());
  char hs[24];
  snprintf(hs, sizeof(hs), "%d HS", sniffer_.handshakeCount());
  gfx.drawStr(TX, 38, hs);
  if (softApActive_) gfx.drawStr(TX, 50, "pass: loot1234");
  gfx.drawStr(TX, 63, "RESET done");
}

void PwnagotchiPage::render(U8G2 &gfx) {
  gfx.clearBuffer();
  switch (state_) {
    case VIEW_CAPTURING:
      renderCapturing(gfx);
      break;
    case VIEW_SD_DONE:
      renderSdDone(gfx);
      break;
    case VIEW_EXFIL_STA_WAIT:
      renderExfilWait(gfx);
      break;
    case VIEW_EXFIL_READY:
      renderExfilReady(gfx);
      break;
  }
  Display::flush();
}
