#pragma once
#include <Arduino.h>
#include <U8g2lib.h>

// Shared DeskMate SoftAP used by Brucegotchi exfil and System > WiFi Hotspot.
// Parks NetManager STA while active so weather wake / reconnect cannot tear
// the AP down.
namespace SoftApHost {
constexpr const char *SSID = "DeskMate";
constexpr const char *PASS = "loot1234";

// parkRadio + WIFI_AP + softAP. Idempotent if already active.
void start();
// softAPdisconnect + WIFI_STA + unparkRadio. No-op if inactive.
void stop();
bool active();
String ip();

// QR + right-column labels (no header). `doneHint` e.g. "SET done".
void renderReady(U8G2 &gfx, const String &ipStr, int handshakeCount,
                 bool softAp, const char *doneHint);
}  // namespace SoftApHost
