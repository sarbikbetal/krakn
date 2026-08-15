#include "RockerButtonTask.h"
#include <Wire.h>
#include <string.h>
#include "AppState.h"
#include "Log.h"

// PCF8574T IO expander driven with raw Wire reads (no extra library needed):
// a plain read of the 8-bit port register returns the state of all 8 pins.
// Buttons pull their line to GND when pressed, and the PCF8574 has weak
// internal pull-ups, so idle = 1, pressed = 0 (active-low).
//
// Physical wiring, mapped by pressing each button in turn:
//   P0 = RESET   P1 = SET    P2 = MIDDLE  P3 = RIGHT
//   P4 = LEFT    P5 = DOWN   P6 = UP      P7 = unused
namespace {
constexpr TickType_t POLL_INTERVAL = pdMS_TO_TICKS(10);
constexpr TickType_t BUSY_RETRY = pdMS_TO_TICKS(2);
constexpr TickType_t DEBOUNCE_SETTLE = pdMS_TO_TICKS(8);
// Hold-to-repeat for UP/DOWN/LEFT/RIGHT only (nav). Initial delay then
// a steady cadence; SET/RESET/MIDDLE stay edge-triggered.
constexpr uint32_t REPEAT_DELAY_MS = 400;
constexpr uint32_t REPEAT_RATE_MS = 110;
// A lone failed readPort() is almost always a one-off I2C hiccup (bus
// contention with the OLED/SHT31 sharing this bus -- there's no interrupt
// line, so this task is polling constantly and will occasionally race
// them) rather than the expander actually being gone. Falling straight
// into "not present" mode on a single miss cost a full rescan (7 addresses)
// plus a flat 500ms wait before polling resumed -- exactly the "click
// registers after ~1 second" lag this was causing. Require a few misses in
// a row before believing it's really gone.
constexpr int MAX_CONSECUTIVE_FAILURES = 3;

// Index = PCF8574 port bit; -1 = not wired to a button.
constexpr int8_t PIN_TO_BUTTON[8] = {
    BTN_RESET, BTN_SET, BTN_MIDDLE, BTN_RIGHT, BTN_LEFT, BTN_DOWN, BTN_UP, -1,
};

uint8_t addr = 0x00;       // resolved PCF8574 address, 0 = not found yet
uint8_t lastState = 0xFF;  // all released
int consecutiveFailures = 0;
uint32_t dirHeldSince[8] = {0};  // millis of press; 0 = not held
uint32_t dirLastFire[8] = {0};

bool isDirectional(int8_t btn) {
  return btn == BTN_UP || btn == BTN_DOWN || btn == BTN_LEFT || btn == BTN_RIGHT;
}

void clearDirRepeat() {
  memset(dirHeldSince, 0, sizeof(dirHeldSince));
  memset(dirLastFire, 0, sizeof(dirLastFire));
}

void recoverBus() {
  Wire.end();
  vTaskDelay(pdMS_TO_TICKS(2));
  Wire.begin();
  Wire.setClock(400000);
  Wire.setTimeOut(50);
}

// PCF8574 family spans 0x20-0x27 depending on the A0/A1/A2 address pins.
uint8_t scanForExpander() {
  for (uint8_t candidate = 0x20; candidate <= 0x27; candidate++) {
    Wire.beginTransmission(candidate);
    if (Wire.endTransmission() == 0) return candidate;
  }
  return 0x00;
}

bool readPort(uint8_t &out) {
  Wire.requestFrom(addr, (uint8_t)1);
  if (Wire.available() < 1) return false;
  out = Wire.read();
  return true;
}

// Quasi-bidirectional ports power up as inputs after we write 1s.
void configureInputs() {
  Wire.beginTransmission(addr);
  Wire.write(0xFF);
  Wire.endTransmission();
}

void pushButton(ButtonId btn) {
  // Never Serial-log here: USB-CDC can block. UI handles the event.
  if (g_buttonQueue) xQueueSend(g_buttonQueue, &btn, 0);
}

void tickDirRepeat(uint8_t heldMask) {
  uint32_t now = millis();
  for (uint8_t i = 0; i < 8; i++) {
    int8_t btn = PIN_TO_BUTTON[i];
    if (btn < 0 || !isDirectional(btn)) continue;
    bool held = (heldMask & (1 << i)) == 0;  // active-low
    if (!held) {
      dirHeldSince[i] = 0;
      continue;
    }
    if (dirHeldSince[i] == 0) continue;  // wait for the press edge to arm
    if (now - dirHeldSince[i] < REPEAT_DELAY_MS) continue;
    if (now - dirLastFire[i] < REPEAT_RATE_MS) continue;
    dirLastFire[i] = now;
    pushButton((ButtonId)btn);
  }
}

void task(void *) {
  i2cLock();
  addr = scanForExpander();
  bool present = addr != 0x00;
  if (present) {
    configureInputs();
    readPort(lastState);
  }
  i2cUnlock();

  if (present) {
    Log::info("PCF8574 button expander online at 0x%02X", addr);
  } else {
    Log::err("PCF8574 not found on I2C bus (scanned 0x20-0x27)");
  }

  for (;;) {
    if (!present) {
      if (!i2cTryLock()) {
        vTaskDelay(BUSY_RETRY);
        continue;
      }
      recoverBus();
      addr = scanForExpander();
      present = addr != 0x00;
      if (present) {
        configureInputs();
        readPort(lastState);
        Log::info("PCF8574 button expander online at 0x%02X", addr);
      }
      i2cUnlock();
      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }

    if (!i2cTryLock()) {
      // OLED/SHT31 owns the bus; do not block -- retry in a couple of ms
      // so the press is seen as soon as flush() drops the mutex.
      vTaskDelay(BUSY_RETRY);
      continue;
    }
    uint8_t raw;
    bool ok = readPort(raw);
    i2cUnlock();
    if (!ok) {
      consecutiveFailures++;
      if (consecutiveFailures >= MAX_CONSECUTIVE_FAILURES) {
        Log::warn("PCF8574 read failed %d times in a row; will rescan",
                  consecutiveFailures);
        present = false;
        consecutiveFailures = 0;
        clearDirRepeat();
      }
      vTaskDelay(POLL_INTERVAL);
      continue;
    }
    consecutiveFailures = 0;

    if (raw != lastState) {
      vTaskDelay(DEBOUNCE_SETTLE);
      uint8_t confirm;
      if (!i2cTryLock()) {
        vTaskDelay(BUSY_RETRY);
        continue;
      }
      ok = readPort(confirm);
      i2cUnlock();
      if (ok && confirm == raw) {
        uint8_t pressedEdge = (~raw) & lastState;  // released(1) -> pressed(0)
        uint32_t now = millis();
        for (uint8_t i = 0; i < 8; i++) {
          if (pressedEdge & (1 << i)) {
            int8_t btn = PIN_TO_BUTTON[i];
            if (btn >= 0) {
              pushButton((ButtonId)btn);
              if (isDirectional(btn)) {
                dirHeldSince[i] = now;
                dirLastFire[i] = now;
              }
            }
          }
        }
        lastState = raw;
      }
    }

    tickDirRepeat(lastState);
    vTaskDelay(POLL_INTERVAL);
  }
}
}  // namespace

namespace RockerButtonTask {
void start() {
  // Core 0, above network/weather/serial: poll in the gaps while UI on
  // core 1 is drawing. Try-lock so a 30ms OLED flush never parks this task.
  // Priority 6 beats other core-0 app tasks; the Wi-Fi stack is still higher.
  xTaskCreatePinnedToCore(task, "rocker_btn", 4096, nullptr, 6, nullptr, 0);
}
}  // namespace RockerButtonTask
