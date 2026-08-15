#pragma once
#include <Arduino.h>
#include "PcapStore.h"

class HandshakeSniffer;

// Minimal HTTP file server: lists captured PCAPs (in-PSRAM targets plus
// SD /loot when a card is mounted) and streams them for download. Only
// ever started after HandshakeSniffer::end() -- promiscuous mode and a
// WebServer can't coexist on this board's single radio.
namespace LootServer {
// `sniffer` supplies the in-PSRAM target list (its lifetime must outlive
// the server). `backend` is unused; both PSRAM and SD loot are listed.
void begin(PcapStore::Backend backend, HandshakeSniffer *sniffer);
void loop();  // call frequently (e.g. every UI tick) while serving
void end();
}  // namespace LootServer
