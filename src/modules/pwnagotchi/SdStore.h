#pragma once
#include <Arduino.h>

// SD card presence/mount for the Brucegotchi loot path. Dedicated SPI bus on
// XIAO D0-D3, kept apart from the shared I2C bus (D4/D5) and the I2S mic
// (D8/D9/D10). Swap these #defines if your card is wired differently.
namespace SdStore {
constexpr int PIN_CS = D0;
constexpr int PIN_SCK = D1;
constexpr int PIN_MOSI = D2;
constexpr int PIN_MISO = D3;

// Mounts the card if one is present. Safe to call repeatedly (e.g. once per
// capture session) -- a cheap no-op if already mounted, and doesn't log
// noisily if no card is inserted (absence is the common case, not an error).
bool begin();
void end();
bool present();

// Ensures /loot exists on the mounted card. False if not mounted or the
// directory couldn't be created.
bool ensureLootDir();
}  // namespace SdStore
