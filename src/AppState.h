#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>

// Button identifiers. Serial "B1"/"B2" and (later) GPIO ISRs both push these
// onto g_buttonQueue, so the rest of the system is input-source agnostic.
enum ButtonId : uint8_t { BTN_1 = 1, BTN_2 = 2 };

struct SensorReading {
  float tempC = NAN;
  float humidity = NAN;
  bool valid = false;
  uint32_t ts = 0;  // millis() of last successful read
};

struct WeatherData {
  bool valid = false;
  uint32_t ts = 0;  // millis() of last successful fetch
  float tempC = NAN;
  float windKph = NAN;
  int weatherCode = -1;  // WMO code from Open-Meteo
  char city[40] = {0};
};

// Voice assistant phases, rendered by AssistantPage.
enum AssistantPhase : uint8_t {
  AS_IDLE,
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
void i2cUnlock();
