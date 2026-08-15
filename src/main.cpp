#include <Arduino.h>
#include <Wire.h>

#include "AppState.h"
#include "AssistantTask.h"
#include "AudioCapture.h"
#include "Config.h"
#include "Display.h"
#include "Log.h"
#include "NavMenu.h"
#include "NetManager.h"
#include "PageManager.h"
#include "RockerButtonTask.h"
#include "SensorTask.h"
#include "SerialConsole.h"
#include "SpectrumTask.h"
#include "ToolCatalog.h"
#include "WeatherTask.h"
#include "pages/ClockPage.h"
#include "pages/assistant/AssistantPage.h"
#include "pages/audio/SpectrumPage.h"
#include "pages/system/HotspotPage.h"
#include "pages/system/OtaPage.h"
#include "pages/weather/WeatherPage.h"
#include "pages/wifi/ChannelCongestionPage.h"
#include "pages/wifi/ChannelHistogramPage.h"
#include "pages/wifi/OverlapChartPage.h"
#include "pages/wifi/PacketPulsePage.h"
#include "pages/wifi/PwnagotchiPage.h"
#include "pages/wifi/SignalWaterfallPage.h"
#include "pages/wifi/WifiScannerPage.h"

namespace {
// Clock page: the always-reachable home page (not part of any category).
ClockPage clockPage;

// Tool pages, one instance per catalog entry. Order here doubles as the
// flat favorites index (see Config::toolFavorites()) via the Category/Tool
// tables below -- keep both in sync when adding/removing/reordering tools.
WeatherPage weatherPage;

SpectrumPage spectrum8kHzPage(SpectrumPage::MODE_8KHZ, "Spectrum 8kHz");
SpectrumPage spectrum16kHzPage(SpectrumPage::MODE_16KHZ, "Spectrum 16kHz");
SpectrumPage volumeHistoryPage(SpectrumPage::MODE_VOLUME,
                                "Time series volume");

WifiScannerPage wifiScannerPage;
OverlapChartPage overlapChartPage;
ChannelCongestionPage channelCongestionPage;
ChannelHistogramPage channelHistogramPage;
SignalWaterfallPage signalWaterfallPage;
PacketPulsePage packetPulsePage;
PwnagotchiPage pwnagotchiPage;

OtaPage otaPage;
HotspotPage hotspotPage;

// Not part of the Nav Menu catalog by request -- pinned permanently into the
// Clock page's LEFT/RIGHT ring instead (see g_pages.begin() below), so it's
// always one press away and can't be favorited/unfavorited or lost.
AssistantPage assistantPage;

// Nav Menu catalog: Tool Categories > Tools, exactly as shown in the menu.
const Tool kWeatherTools[] = {{"Internet Weather", &weatherPage}};
const Tool kAudioTools[] = {
    {"Spectrum 8kHz", &spectrum8kHzPage},
    {"Spectrum 16kHz", &spectrum16kHzPage},
    {"Time series volume", &volumeHistoryPage},
};
const Tool kWifiTools[] = {
    {"Scanner", &wifiScannerPage},
    {"Overlap Chart", &overlapChartPage},
    {"Channel Histogram", &channelHistogramPage},
    {"Signal Waterfall", &signalWaterfallPage},
    // Appended (not inserted above) to avoid shifting the flat favorites
    // index of the tools before it -- see the ordering note in
    // ToolCatalog.h.
    {"Channel Congestion", &channelCongestionPage},
    {"Pulse Monitor", &packetPulsePage},
    {"Brucegotchi", &pwnagotchiPage},
};
const Tool kSystemTools[] = {
    {"OTA Update", &otaPage},
    // Appended so OTA keeps flat favorites index 0 within System.
    {"WiFi Hotspot", &hotspotPage},
};
const Category kCategories[] = {
    {"Weather", kWeatherTools, 1},
    {"Audio", kAudioTools, 3},
    {"Wifi", kWifiTools, 7},
    // Bluetooth has no tools yet; the menu renders "No tools yet" for it.
    {"Bluetooth", nullptr, 0},
    // Appended last (not inserted above) so it doesn't shift the flat
    // favorites index of any existing category -- see ToolCatalog.h.
    {"System", kSystemTools, 2},
};

// UI task: owns the display. Wakes immediately on a queued press, then
// renders. Drains again after render so a click during flush isn't held
// until the next frame. I2C is locked only inside Display::flush().
void drainButtons() {
  ButtonId btn;
  while (xQueueReceive(g_buttonQueue, &btn, 0) == pdTRUE) {
    g_pages.handleButton(btn);
  }
}

void uiTask(void *) {
  U8G2 &gfx = Display::gfx();
  for (;;) {
    ButtonId btn;
    if (xQueueReceive(g_buttonQueue, &btn, pdMS_TO_TICKS(33)) == pdTRUE) {
      g_pages.handleButton(btn);
      drainButtons();
    }
    g_pages.render(gfx);
    drainButtons();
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
  Wire.setClock(400000);
  // Default Wire timeout is long enough that a single NACK on a warm/noisy
  // bus stalls the PCF8574 poller (and anyone else waiting on g_i2cMutex)
  // for a noticeable beat. 50 ms is still generous for SH1106/SHT31.
  Wire.setTimeOut(50);

  State::begin();
  g_config.begin();
  g_buttonQueue = xQueueCreate(16, sizeof(ButtonId));

  Display::begin();

  if (!AudioCapture::begin()) {
    Log::err("Audio capture unavailable; assistant page will error out");
  }

  g_navMenu.begin(kCategories, sizeof(kCategories) / sizeof(kCategories[0]));
  g_pages.begin(&clockPage, &assistantPage);

  // Tasks. Core 0 is the Wi-Fi/BT CPU -- networking, sensors, button poll
  // (try-lock). Core 1: UI (prio 4), assistant (3), FFT (1).
  AssistantTask::start();
  SensorTask::start();
  WeatherTask::start();
  SpectrumTask::start();
  RockerButtonTask::start();
  SerialConsole::start();

  xTaskCreatePinnedToCore(networkTask, "network", 8192, nullptr, 2, nullptr, 0);
  // Above assistant (3) so button dispatch / render stay responsive during
  // an LLM session on this core.
  xTaskCreatePinnedToCore(uiTask, "ui", 6144, nullptr, 4, nullptr, 1);

  Log::info("DeskMate ready");
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));  // all work happens in tasks
}
