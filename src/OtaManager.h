#pragma once

// Thin wrapper around ArduinoOTA for wireless firmware flashing.
namespace Ota {
void begin();  // call once WiFi is connected
void loop();   // call periodically to service OTA requests
}  // namespace Ota
