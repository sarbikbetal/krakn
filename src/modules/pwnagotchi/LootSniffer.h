#pragma once
#include "HandshakeSniffer.h"

// Single HandshakeSniffer whose PSRAM targets outlive any one capture page,
// so System > WiFi Hotspot (and post-capture exfil) can serve the same loot.
namespace LootSniffer {
HandshakeSniffer &get();
}  // namespace LootSniffer
