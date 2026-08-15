#include "SensorTask.h"
#include <Adafruit_SHT31.h>
#include <Wire.h>
#include "AppState.h"
#include "Log.h"

namespace {
constexpr uint8_t SHT31_ADDR = 0x44;
constexpr TickType_t POLL_INTERVAL = pdMS_TO_TICKS(2000);

Adafruit_SHT31 sht31;
bool present = false;

void task(void *) {
  i2cLock();
  present = sht31.begin(SHT31_ADDR);
  i2cUnlock();
  if (!present) {
    Log::err("SHT31 not found at 0x44");
  } else {
    Log::info("SHT31 online at 0x44");
  }

  for (;;) {
    if (!present) {
      i2cLock();
      present = sht31.begin(SHT31_ADDR);  // retry hotplug
      i2cUnlock();
      vTaskDelay(POLL_INTERVAL);
      continue;
    }

    i2cLock();
    float t = sht31.readTemperature();
    i2cUnlock();
    i2cLock();
    float h = sht31.readHumidity();
    i2cUnlock();
    SensorReading r;
    if (!isnan(t) && !isnan(h)) {
      r.tempC = t;
      r.humidity = h;
      r.valid = true;
      r.ts = millis();
    } else {
      r.valid = false;
      Log::warn("SHT31 read failed");
    }
    State::setSensor(r);
    vTaskDelay(POLL_INTERVAL);
  }
}
}  // namespace

namespace SensorTask {
void start() {
  xTaskCreatePinnedToCore(task, "sensor", 4096, nullptr, 2, nullptr, 0);
}
}  // namespace SensorTask
