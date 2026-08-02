#pragma once
#include <Arduino.h>
#include "PcapStore.h"

class HandshakeSniffer;

// Minimal HTTP file server for the no-SD exfil path: lists captured PCAPs
// and streams them for download. Only ever started after
// HandshakeSniffer::end() -- promiscuous mode and a WebServer can't
// coexist on this board's single radio.
namespace LootServer {
// `sniffer` supplies the in-PSRAM target list (its lifetime must outlive
// the server); ignored when `backend` is BACKEND_SD, in which case the SD
// card's /loot directory is listed directly instead.
void begin(PcapStore::Backend backend, HandshakeSniffer *sniffer);
void loop();  // call frequently (e.g. every UI tick) while serving
void end();
}  // namespace LootServer
