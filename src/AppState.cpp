#include "AppState.h"

QueueHandle_t g_buttonQueue = nullptr;
SemaphoreHandle_t g_i2cMutex = nullptr;

void i2cLock() { xSemaphoreTake(g_i2cMutex, portMAX_DELAY); }
void i2cUnlock() { xSemaphoreGive(g_i2cMutex); }

namespace {
SemaphoreHandle_t sensorMtx = nullptr;
SemaphoreHandle_t weatherMtx = nullptr;
SemaphoreHandle_t assistantMtx = nullptr;

SensorReading sensorData;
WeatherData weatherDataStore;
AssistantState assistantData;

inline void take(SemaphoreHandle_t m) { xSemaphoreTake(m, portMAX_DELAY); }
inline void give(SemaphoreHandle_t m) { xSemaphoreGive(m); }
}  // namespace

namespace State {

void begin() {
  sensorMtx = xSemaphoreCreateMutex();
  weatherMtx = xSemaphoreCreateMutex();
  assistantMtx = xSemaphoreCreateMutex();
  g_i2cMutex = xSemaphoreCreateMutex();
}

void setSensor(const SensorReading &r) {
  take(sensorMtx);
  sensorData = r;
  give(sensorMtx);
}

SensorReading sensor() {
  take(sensorMtx);
  SensorReading copy = sensorData;
  give(sensorMtx);
  return copy;
}

void setWeather(const WeatherData &w) {
  take(weatherMtx);
  weatherDataStore = w;
  give(weatherMtx);
}

WeatherData weather() {
  take(weatherMtx);
  WeatherData copy = weatherDataStore;
  give(weatherMtx);
  return copy;
}

AssistantState &assistantLocked() { return assistantData; }
void lockAssistant() { take(assistantMtx); }
void unlockAssistant() { give(assistantMtx); }

AssistantState assistantCopy() {
  take(assistantMtx);
  AssistantState copy = assistantData;
  give(assistantMtx);
  return copy;
}

}  // namespace State
