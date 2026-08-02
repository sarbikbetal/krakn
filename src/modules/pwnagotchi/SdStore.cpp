#include "SdStore.h"
#include <SD.h>
#include <SPI.h>
#include "Log.h"

namespace {
SPIClass sdSpi(FSPI);
bool mounted = false;
}  // namespace

namespace SdStore {

bool begin() {
  if (mounted) return true;
  sdSpi.begin(PIN_SCK, PIN_MISO, PIN_MOSI, PIN_CS);
  // SD.begin() returning false just means "no card" most of the time (the
  // common, expected case for this board) -- not logged as an error here;
  // callers decide whether absence matters.
  if (!SD.begin(PIN_CS, sdSpi)) {
    sdSpi.end();
    return false;
  }
  mounted = true;
  Log::info("SdStore: card mounted (%llu MB)",
            (unsigned long long)(SD.cardSize() / (1024ULL * 1024ULL)));
  return true;
}

void end() {
  if (!mounted) return;
  SD.end();
  sdSpi.end();
  mounted = false;
}

bool present() { return mounted; }

bool ensureLootDir() {
  if (!mounted) return false;
  if (SD.exists("/loot")) return true;
  return SD.mkdir("/loot");
}

}  // namespace SdStore
