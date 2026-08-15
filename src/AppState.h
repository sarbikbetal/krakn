#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>

// Button identifiers, sourced from the 5D rocker + set/reset button wired to
// a PCF8574T I2C IO expander (see RockerButtonTask). On the Clock page,
// MIDDLE opens the Nav Menu (Tool Categories > Tools); inside it UP/DOWN
// move the list cursor, MIDDLE/RIGHT drill in or open a tool, LEFT goes
// back, and SET/RESET favorite/unfavorite the highlighted tool. On any
// other page, LEFT is "back" (to the menu, or cycling back through
// favorites) and MIDDLE/UP/DOWN/SET/RESET are per-page context actions
// (see PageManager and Page).
enum ButtonId : uint8_t {
  BTN_UP,
  BTN_DOWN,
  BTN_LEFT,
  BTN_RIGHT,
  BTN_MIDDLE,
  BTN_SET,
  BTN_RESET,
};

inline const char *buttonName(ButtonId btn) {
  switch (btn) {
    case BTN_UP: return "UP";
    case BTN_DOWN: return "DOWN";
    case BTN_LEFT: return "LEFT";
    case BTN_RIGHT: return "RIGHT";
    case BTN_MIDDLE: return "MIDDLE";
    case BTN_SET: return "SET";
    case BTN_RESET: return "RESET";
    default: return "?";
  }
}

struct SensorReading {
  float tempC = NAN;
  float humidity = NAN;
  bool valid = false;
  uint32_t ts = 0;  // millis() of last successful read
};

struct WeatherData {
  bool valid = false;
  bool isDay = true;
  uint32_t ts = 0;  // millis() of last successful fetch
  float tempC = NAN;
  float humidityPct = NAN;
  float windKph = NAN;
  float windDirectionDeg = NAN;
  float highC = NAN;
  float lowC = NAN;
  int precipProbabilityPct = -1;
  int weatherCode = -1;  // WMO code from Open-Meteo
  char city[40] = {0};
};

// One 256-sample FFT at 32 kHz yields 128 usable magnitudes from 0 through
// 16 kHz, covering the INMP441's approximately 15 kHz response range.
// Values are normalized to 0.0-1.0 for direct display rendering.
struct SpectrumReading {
  float bins[128] = {0};
  float volumeDb = -90.0f;  // RMS dBFS after ambient-noise suppression
  uint32_t ts = 0;          // millis() when this FFT frame was captured
  bool valid = false;
};

// Voice assistant phases, rendered by AssistantPage.
enum AssistantPhase : uint8_t {
  AS_IDLE,
  // WiFi is off by default now (see NetManager) -- a session has to wake it
  // and wait for the connection before anything else can happen.
  AS_CONNECTING,
  AS_LISTENING,
  AS_TRANSCRIBING,
  AS_THINKING,
  AS_ANSWER,
  AS_ERROR,
};

struct AssistantState {
  AssistantPhase phase = AS_IDLE;
  String transcript;
  String answer;
  String error;
  int scrollLine = 0;      // top visible wrapped-line index (answer view)
  bool streaming = false;  // true while tokens are still arriving
};

// Thread-safe accessors. Each getter copies out under the shared mutex.
namespace State {
void begin();

void setSensor(const SensorReading &r);
SensorReading sensor();

void setWeather(const WeatherData &w);
WeatherData weather();

void setSpectrum(const SpectrumReading &s);
SpectrumReading spectrum();

// Assistant state is mutated field-by-field, so expose lock/unlock plus a
// direct reference for the owning code paths.
AssistantState &assistantLocked();  // must be wrapped in lock()/unlock()
void lockAssistant();
void unlockAssistant();
AssistantState assistantCopy();  // convenience snapshot for rendering
}  // namespace State

// Global queues / handles created in main().
extern QueueHandle_t g_buttonQueue;  // items: ButtonId

// Serializes access to the shared I2C bus (OLED + SHT31 live on it and are
// driven from different tasks). Take before any I2C transaction, give after.
extern SemaphoreHandle_t g_i2cMutex;
void i2cLock();
bool i2cTryLock();  // false if the OLED/SHT31 currently owns the bus
void i2cUnlock();
