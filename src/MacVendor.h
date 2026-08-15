#pragma once
#include <stdint.h>

// Compact OUI -> short vendor name for AP/STA display.
// OUIs curated from https://gist.github.com/aallan/b4bb86db86079509e6159810ae9bd3e4
// focusing on brands common on Indian Wi-Fi (phones, laptops, routers, IoT).
namespace MacVendor {

// Never returns null. Randomized locally-administered MACs -> "Randomized".
// Unknown OUI -> "Unknown".
const char *lookup(const uint8_t mac[6]);

}  // namespace MacVendor
