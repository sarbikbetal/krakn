#include "WifiScannerPage.h"
#include <WiFi.h>
#include <string.h>
#include "../../Config.h"
#include "../../Display.h"
#include "../../NetManager.h"
#include "../../modules/pwnagotchi/LootServer.h"
#include "../../modules/pwnagotchi/QrRender.h"
#include "../../modules/pwnagotchi/SdStore.h"

namespace {
const char *kAttackLabels[] = {
    "Deauth Flood",
    "Brucegotchi",
    "Station Scan",
};
}  // namespace

void WifiScannerPage::onEnter() {
  stopAttacks();
  teardownBruceExfil();
  view_ = VIEW_LIST;
  paused_ = false;
  attackCursor_ = 0;
  scanner_.begin();
  list_.reset(scanner_);
}

void WifiScannerPage::onExit() {
  stopAttacks();
  teardownBruceExfil();
  sniffer_.releaseLoot();
  scanner_.end();
  SdStore::end();
}

bool WifiScannerPage::consumesLeft() const {
  return view_ == VIEW_DEAUTH_FLOOD || view_ == VIEW_BRUCEGOTCHI ||
         view_ == VIEW_BRUCE_SD_DONE || view_ == VIEW_BRUCE_EXFIL_WAIT ||
         view_ == VIEW_BRUCE_EXFIL_READY || view_ == VIEW_STATION_SCAN ||
         view_ == VIEW_ATTACK_MENU || view_ == VIEW_DETAIL;
}

void WifiScannerPage::stopAttacks() {
  deauthFlood_.end();
  stationSniffer_.end();
  sniffer_.end();
  // Do not releaseLoot here -- stopBruceAndMaybeExfil keeps PSRAM for the
  // HTTP server. Loot is freed in leaveBruceExfil / onExit / fresh start.
}

void WifiScannerPage::startBruceLootSoftAp() {
  if (netAcquired_) {
    Net::release();
    netAcquired_ = false;
  }
  Net::parkRadio();
  WiFi.mode(WIFI_AP);
  WiFi.softAP("DeskMate-Loot", "loot1234");
  ipStr_ = WiFi.softAPIP().toString();
  softApActive_ = true;
  LootServer::begin(PcapStore::BACKEND_PSRAM, &sniffer_);
  view_ = VIEW_BRUCE_EXFIL_READY;
}

void WifiScannerPage::stopBruceAndMaybeExfil() {
  int hs = sniffer_.handshakeCount();
  sniffer_.end();  // unparks radio; keeps PSRAM loot resident
  if (hs < 1) {
    sniffer_.releaseLoot();
    SdStore::end();
    bruceBackend_ = PcapStore::BACKEND_NONE;
    view_ = VIEW_DETAIL;
    return;
  }
  if (bruceBackend_ == PcapStore::BACKEND_SD) {
    view_ = VIEW_BRUCE_SD_DONE;
    return;
  }
  // Prefer saved STA WiFi with Net::acquire() held for the whole loot
  // session (weather wake expiry must not idle-disconnect). SoftAP fallback.
  if (g_config.wifiSsid().isEmpty()) {
    startBruceLootSoftAp();
    return;
  }
  view_ = VIEW_BRUCE_EXFIL_WAIT;
  exfilStartMs_ = millis();
  Net::acquire();
  netAcquired_ = true;
}

void WifiScannerPage::teardownBruceExfil() {
  LootServer::end();
  if (netAcquired_) {
    Net::release();
    netAcquired_ = false;
  }
  if (softApActive_) {
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    softApActive_ = false;
    Net::unparkRadio();
  }
}

void WifiScannerPage::leaveBruceExfil() {
  teardownBruceExfil();
  sniffer_.releaseLoot();
  SdStore::end();
  bruceBackend_ = PcapStore::BACKEND_NONE;
  view_ = VIEW_DETAIL;
}

bool WifiScannerPage::copySelectedAp(ApInfo &out) {
  int selIdx = list_.selectedIndex(scanner_);
  if (selIdx < 0) return false;
  out = scanner_.at(selIdx);
  return true;
}

void WifiScannerPage::startSelectedAttack() {
  if (!copySelectedAp(attackAp_)) return;
  stopAttacks();
  teardownBruceExfil();
  sniffer_.releaseLoot();
  scanner_.end();
  paused_ = true;

  switch (attackCursor_) {
    case OPT_DEAUTH_FLOOD:
      deauthFlood_.begin(attackAp_.bssid, attackAp_.ssid, attackAp_.channel);
      view_ = VIEW_DEAUTH_FLOOD;
      break;
    case OPT_BRUCEGOTCHI: {
      bool sdOk = SdStore::begin();
      bruceBackend_ = sdOk ? PcapStore::BACKEND_SD : PcapStore::BACKEND_PSRAM;
      sniffer_.beginTargeted(bruceBackend_, attackAp_.bssid, attackAp_.ssid,
                             attackAp_.channel, attackAp_.rssi);
      view_ = VIEW_BRUCEGOTCHI;
      break;
    }
    case OPT_STATION_SCAN:
      stationSniffer_.begin(attackAp_.bssid, attackAp_.ssid, attackAp_.channel);
      view_ = VIEW_STATION_SCAN;
      break;
    default:
      break;
  }
}

void WifiScannerPage::onButton(ButtonId btn) {
  switch (view_) {
    case VIEW_LIST:
      if (btn == BTN_RESET) {
        if (!paused_) {
          paused_ = true;
          scanner_.end();
        }
        return;
      }
      if (btn == BTN_SET) {
        if (paused_) paused_ = false;
        return;
      }
      if (btn == BTN_MIDDLE || btn == BTN_RIGHT) {
        if (scanner_.count() > 0) {
          view_ = VIEW_DETAIL;
          apDetail_.reset();
        }
        return;
      }
      list_.onButton(btn, scanner_);
      return;

    case VIEW_DETAIL:
      if (btn == BTN_SET) {
        attackCursor_ = 0;
        view_ = VIEW_ATTACK_MENU;
        return;
      }
      if (btn == BTN_MIDDLE || btn == BTN_RIGHT || btn == BTN_LEFT) {
        view_ = VIEW_LIST;
        return;
      }
      if (btn == BTN_RESET) {
        if (!paused_) {
          paused_ = true;
          scanner_.end();
        }
        return;
      }
      apDetail_.onButton(btn);
      return;

    case VIEW_ATTACK_MENU:
      if (btn == BTN_UP) {
        attackCursor_ =
            (attackCursor_ <= 0) ? OPT_COUNT - 1 : attackCursor_ - 1;
      } else if (btn == BTN_DOWN) {
        attackCursor_ =
            (attackCursor_ >= OPT_COUNT - 1) ? 0 : attackCursor_ + 1;
      } else if (btn == BTN_SET || btn == BTN_MIDDLE) {
        startSelectedAttack();
      } else if (btn == BTN_LEFT || btn == BTN_RESET) {
        view_ = VIEW_DETAIL;
      }
      return;

    case VIEW_DEAUTH_FLOOD:
    case VIEW_STATION_SCAN:
      if (btn == BTN_RESET || btn == BTN_LEFT || btn == BTN_SET) {
        stopAttacks();
        view_ = VIEW_DETAIL;
      }
      return;

    case VIEW_BRUCEGOTCHI:
      if (btn == BTN_MIDDLE) {
        sniffer_.setDeauthEnabled(!sniffer_.deauthEnabled());
        return;
      }
      if (btn == BTN_RESET || btn == BTN_LEFT || btn == BTN_SET) {
        stopBruceAndMaybeExfil();
      }
      return;

    case VIEW_BRUCE_SD_DONE:
    case VIEW_BRUCE_EXFIL_WAIT:
    case VIEW_BRUCE_EXFIL_READY:
      if (btn == BTN_RESET || btn == BTN_LEFT || btn == BTN_SET) {
        leaveBruceExfil();
      }
      return;
  }
}

void WifiScannerPage::renderAttackMenu(U8G2 &gfx, const ApInfo &ap) {
  gfx.clearBuffer();
  gfx.setFont(u8g2_font_5x7_tf);
  const char *ssid = ap.ssid[0] ? ap.ssid : "<hidden>";
  gfx.drawStr(0, 7, "ATTACK");
  int sw = gfx.getStrWidth(ssid);
  if (sw > 80) {
    gfx.setClipWindow(48, 0, 128, 9);
    gfx.drawStr(48, 7, ssid);
    gfx.setMaxClipWindow();
  } else {
    gfx.drawStr(128 - sw, 7, ssid);
  }
  gfx.drawHLine(0, 9, 128);

  constexpr int ROW_H = 13;
  constexpr int TOP = 14;
  for (int i = 0; i < OPT_COUNT; i++) {
    int y = TOP + i * ROW_H;
    if (i == attackCursor_) {
      gfx.drawBox(0, y - 1, 128, ROW_H);
      gfx.setDrawColor(0);
    }
    gfx.drawStr(4, y + 9, kAttackLabels[i]);
    if (i == attackCursor_) gfx.setDrawColor(1);
  }
  gfx.setFont(u8g2_font_4x6_tr);
  gfx.drawStr(0, 63, "SET run  RESET back");
  Display::flush();
}

void WifiScannerPage::renderDeauthFlood(U8G2 &gfx) {
  deauthFlood_.tick();
  gfx.clearBuffer();
  gfx.setFont(u8g2_font_5x7_tf);
  gfx.drawStr(0, 7, "DEAUTH FLOOD");
  gfx.drawHLine(0, 9, 128);
  char line[40];
  snprintf(line, sizeof(line), "AP: %s", deauthFlood_.ssid());
  gfx.drawStr(0, 22, line);
  snprintf(line, sizeof(line), "CH%02u", deauthFlood_.channel());
  gfx.drawStr(0, 34, line);
  snprintf(line, sizeof(line), "Frames: %lu",
           (unsigned long)deauthFlood_.framesSent());
  gfx.drawStr(0, 46, line);
  gfx.setFont(u8g2_font_4x6_tr);
  gfx.drawStr(0, 63, "RESET/LEFT/SET stop");
  Display::flush();
}

void WifiScannerPage::renderBrucegotchi(U8G2 &gfx) {
  sniffer_.tick();
  gfx.clearBuffer();
  gfx.setFont(u8g2_font_5x7_tf);
  const char *backend =
      bruceBackend_ == PcapStore::BACKEND_SD ? "SD" : "PSRAM";
  char title[28];
  snprintf(title, sizeof(title), "BRUCE [%s]", backend);
  gfx.drawStr(0, 7, title);
  char right[10];
  snprintf(right, sizeof(right), "CH%02d", sniffer_.currentChannel());
  gfx.drawStr(128 - gfx.getStrWidth(right), 7, right);
  gfx.drawHLine(0, 9, 128);

  gfx.setFont(u8g2_font_4x6_tr);
  char apLine[40];
  snprintf(apLine, sizeof(apLine), "AP: %s",
           attackAp_.ssid[0] ? attackAp_.ssid : "hidden");
  gfx.drawStr(0, 18, apLine);

  int n = sniffer_.statusLineCount();
  for (int i = 0; i < n; i++) {
    gfx.drawStr(0, 28 + i * 8, sniffer_.statusLine(i));
  }

  const char *modeLabel = sniffer_.deauthEnabled() ? "ATK" : "PAS";
  const char *phaseLabel =
      sniffer_.phase() == HandshakeSniffer::RECON      ? "REKI"
      : sniffer_.phase() == HandshakeSniffer::INTERACT ? "INTR"
                                                       : "WAIT";
  char stats[44];
  snprintf(stats, sizeof(stats), "HS:%d RX:%lu TX:%lu %s %s",
           sniffer_.handshakeCount(), (unsigned long)sniffer_.framesSeen(),
           (unsigned long)sniffer_.deauthsSent(), modeLabel, phaseLabel);
  gfx.drawStr(0, 54, stats);
  gfx.drawStr(0, 63, "MID passive  SET stop+loot");
  Display::flush();
}

void WifiScannerPage::renderBruceSdDone(U8G2 &gfx) {
  gfx.clearBuffer();
  gfx.setFont(u8g2_font_5x7_tf);
  gfx.drawStr(0, 7, "BRUCE - SAVED");
  gfx.drawHLine(0, 9, 128);
  char line[40];
  snprintf(line, sizeof(line), "Saved %d handshake(s)",
           sniffer_.handshakeCount());
  gfx.setFont(u8g2_font_4x6_tr);
  gfx.drawStr(0, 28, line);
  gfx.drawStr(0, 38, "to SD /loot");
  gfx.drawStr(0, 63, "SET/RESET back");
  Display::flush();
}

void WifiScannerPage::renderBruceExfilWait(U8G2 &gfx) {
  if (Net::isConnected()) {
    ipStr_ = Net::localIp().toString();
    softApActive_ = false;
    LootServer::begin(PcapStore::BACKEND_PSRAM, &sniffer_);
    // Keep netAcquired_ until leaveBruceExfil / teardown.
    view_ = VIEW_BRUCE_EXFIL_READY;
    return;
  }
  if (millis() - exfilStartMs_ > STA_WAIT_TIMEOUT_MS) {
    startBruceLootSoftAp();
    return;
  }

  gfx.clearBuffer();
  gfx.setFont(u8g2_font_5x7_tf);
  gfx.drawStr(0, 7, "BRUCE - EXFIL");
  gfx.drawHLine(0, 9, 128);
  gfx.setFont(u8g2_font_4x6_tr);
  gfx.drawStr(10, 34, "Joining saved WiFi...");
  Display::flush();
}

void WifiScannerPage::renderBruceExfilReady(U8G2 &gfx) {
  LootServer::loop();

  gfx.clearBuffer();
  gfx.setFont(u8g2_font_5x7_tf);
  gfx.drawStr(0, 7, softApActive_ ? "AP: DeskMate-Loot" : "STA loot server");
  gfx.drawHLine(0, 9, 128);

  QrRender::draw(gfx, "http://" + ipStr_ + "/", 0, 11, 2);

  constexpr int TX = 64;
  gfx.setFont(u8g2_font_4x6_tr);
  gfx.drawStr(TX, 18, "Scan / visit:");
  gfx.drawStr(TX, 28, ipStr_.c_str());
  char hs[24];
  snprintf(hs, sizeof(hs), "%d HS", sniffer_.handshakeCount());
  gfx.drawStr(TX, 38, hs);
  if (softApActive_) gfx.drawStr(TX, 50, "pass: loot1234");
  gfx.drawStr(TX, 63, "SET done");
  Display::flush();
}

void WifiScannerPage::renderStationScan(U8G2 &gfx) {
  stationSniffer_.tick();
  gfx.clearBuffer();
  gfx.setFont(u8g2_font_5x7_tf);
  gfx.drawStr(0, 7, "STATION SCAN");
  char right[16];
  snprintf(right, sizeof(right), "%d CH%02u", stationSniffer_.count(),
           stationSniffer_.channel());
  gfx.drawStr(128 - gfx.getStrWidth(right), 7, right);
  gfx.drawHLine(0, 9, 128);

  gfx.setFont(u8g2_font_4x6_tr);
  char apLine[40];
  snprintf(apLine, sizeof(apLine), "AP: %s", stationSniffer_.ssid());
  gfx.drawStr(0, 17, apLine);

  int n = stationSniffer_.count();
  if (n == 0) {
    gfx.drawStr(0, 34, "Listening for clients...");
  } else {
    constexpr int MAX_ROWS = 5;
    for (int i = 0; i < n && i < MAX_ROWS; i++) {
      const auto &c = stationSniffer_.at(i);
      char row[40];
      snprintf(row, sizeof(row), "%02X:%02X:%02X:%02X:%02X:%02X %d", c.mac[0],
               c.mac[1], c.mac[2], c.mac[3], c.mac[4], c.mac[5],
               (int)c.rssi);
      gfx.drawStr(0, 26 + i * 7, row);
    }
  }
  gfx.drawStr(0, 63, "RESET/LEFT/SET stop");
  Display::flush();
}

void WifiScannerPage::render(U8G2 &gfx) {
  switch (view_) {
    case VIEW_LIST:
      if (!paused_) scanner_.tick();
      list_.render(gfx, scanner_, paused_);
      break;

    case VIEW_DETAIL: {
      if (!paused_) scanner_.tick();
      int selIdx = list_.selectedIndex(scanner_);
      if (selIdx < 0) {
        view_ = VIEW_LIST;
        list_.render(gfx, scanner_, paused_);
      } else {
        apDetail_.render(gfx, scanner_.at(selIdx));
      }
      break;
    }

    case VIEW_ATTACK_MENU: {
      ApInfo ap;
      if (!copySelectedAp(ap)) {
        view_ = VIEW_LIST;
        list_.render(gfx, scanner_, paused_);
      } else {
        renderAttackMenu(gfx, ap);
      }
      break;
    }

    case VIEW_DEAUTH_FLOOD:
      renderDeauthFlood(gfx);
      break;
    case VIEW_BRUCEGOTCHI:
      renderBrucegotchi(gfx);
      break;
    case VIEW_BRUCE_SD_DONE:
      renderBruceSdDone(gfx);
      break;
    case VIEW_BRUCE_EXFIL_WAIT:
      renderBruceExfilWait(gfx);
      break;
    case VIEW_BRUCE_EXFIL_READY:
      renderBruceExfilReady(gfx);
      break;
    case VIEW_STATION_SCAN:
      renderStationScan(gfx);
      break;
  }
}
