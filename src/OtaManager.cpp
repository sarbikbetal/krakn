#include "OtaManager.h"
#include <ArduinoOTA.h>
#include "Log.h"

namespace Ota {

void begin() {
  ArduinoOTA.setHostname("deskmate");

  ArduinoOTA.onStart([]() {
    const char *type =
        ArduinoOTA.getCommand() == U_FLASH ? "firmware" : "filesystem";
    Log::info("OTA start: updating %s", type);
  });
  ArduinoOTA.onEnd([]() { Log::info("OTA complete, rebooting"); });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    static int lastPct = -1;
    int pct = (int)(progress * 100 / total);
    if (pct != lastPct && pct % 10 == 0) {
      Log::info("OTA progress: %d%%", pct);
      lastPct = pct;
    }
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Log::err("OTA error [%u]", error);
  });

  ArduinoOTA.begin();
  Log::info("OTA ready (espota -> deskmate.local)");
}

void loop() { ArduinoOTA.handle(); }

}  // namespace Ota
