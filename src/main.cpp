#include <Arduino.h>
#include <Wire.h>

#include "AppState.h"
#include "AssistantTask.h"
#include "AudioCapture.h"
#include "Config.h"
#include "Display.h"
#include "Log.h"
#include "NetManager.h"
#include "PageManager.h"
#include "RockerButtonTask.h"
#include "SensorTask.h"
#include "SerialConsole.h"
#include "SpectrumTask.h"
#include "WeatherTask.h"
#include "pages/AssistantPage.h"
#include "pages/ChannelCongestionPage.h"
#include "pages/ClockPage.h"
#include "pages/SpectrumPage.h"
#include "pages/WeatherPage.h"
#include "pages/WifiScannerPage.h"

namespace {
ClockPage clockPage;
WeatherPage weatherPage;
SpectrumPage spectrumPage;
AssistantPage assistantPage;
WifiScannerPage wifiScannerPage;
ChannelCongestionPage channelCongestionPage;

// UI task: owns the display. Drains button events, then renders the active
// page every tick. All display I2C traffic is serialized via i2cLock().
void uiTask(void *) {
  U8G2 &gfx = Display::gfx();
  for (;;) {
    ButtonId btn;
    while (xQueueReceive(g_buttonQueue, &btn, 0) == pdTRUE) {
      g_pages.handleButton(btn);
    }
    i2cLock();
    g_pages.render(gfx);
    i2cUnlock();
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

// Network task: maintains WiFi, OTA, mDNS + server resolution.
void networkTask(void *) {
  Net::begin();
  for (;;) {
    Net::loop();
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}
}  // namespace

void setup() {
  Log::begin(115200);
  delay(200);
  Log::info("DeskMate booting...");

  Wire.begin();  // shared I2C bus (SHT31, OLED, PCF8574T)

  State::begin();
  g_config.begin();
  g_buttonQueue = xQueueCreate(8, sizeof(ButtonId));

  Display::begin();

  if (!AudioCapture::begin()) {
    Log::err("Audio capture unavailable; assistant page will error out");
  }

  // Register pages in LEFT/RIGHT navigation order. New pages: add here only.
  g_pages.add(&clockPage);
  g_pages.add(&weatherPage);
  g_pages.add(&spectrumPage);
  g_pages.add(&assistantPage);
  g_pages.add(&wifiScannerPage);
  g_pages.add(&channelCongestionPage);
  g_pages.begin();

  // Tasks. Core 0: connectivity + sensors + serial. Core 1: UI + assistant.
  AssistantTask::start();
  SensorTask::start();
  WeatherTask::start();
  SpectrumTask::start();
  RockerButtonTask::start();
  SerialConsole::start();

  xTaskCreatePinnedToCore(networkTask, "network", 8192, nullptr, 2, nullptr, 0);
  xTaskCreatePinnedToCore(uiTask, "ui", 6144, nullptr, 2, nullptr, 1);

  Log::info("DeskMate ready");
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));  // all work happens in tasks
}
