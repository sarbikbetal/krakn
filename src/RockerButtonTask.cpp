#include "RockerButtonTask.h"
#include <Wire.h>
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
constexpr TickType_t POLL_INTERVAL = pdMS_TO_TICKS(20);
constexpr TickType_t DEBOUNCE_SETTLE = pdMS_TO_TICKS(15);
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

const char *buttonName(ButtonId btn) {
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

void pushButton(ButtonId btn) {
  Log::info("Button: %s", buttonName(btn));
  if (g_buttonQueue) xQueueSend(g_buttonQueue, &btn, 0);
}

void task(void *) {
  i2cLock();
  addr = scanForExpander();
  bool present = addr != 0x00;
  if (present) readPort(lastState);
  i2cUnlock();

  if (present) {
    Log::info("PCF8574 button expander online at 0x%02X", addr);
  } else {
    Log::err("PCF8574 not found on I2C bus (scanned 0x20-0x27)");
  }

  for (;;) {
    if (!present) {
      i2cLock();
      addr = scanForExpander();
      present = addr != 0x00;
      if (present) {
        readPort(lastState);
        Log::info("PCF8574 button expander online at 0x%02X", addr);
      }
      i2cUnlock();
      vTaskDelay(pdMS_TO_TICKS(500));
      continue;
    }

    uint8_t raw;
    i2cLock();
    bool ok = readPort(raw);
    i2cUnlock();
    if (!ok) {
      consecutiveFailures++;
      if (consecutiveFailures >= MAX_CONSECUTIVE_FAILURES) {
        Log::warn("PCF8574 read failed %d times in a row; will rescan",
                  consecutiveFailures);
        present = false;
        consecutiveFailures = 0;
      }
      vTaskDelay(POLL_INTERVAL);
      continue;
    }
    consecutiveFailures = 0;

    if (raw != lastState) {
      // Debounce: re-sample after a short settle delay and only act if the
      // new reading is stable.
      vTaskDelay(DEBOUNCE_SETTLE);
      uint8_t confirm;
      i2cLock();
      ok = readPort(confirm);
      i2cUnlock();
      if (ok && confirm == raw) {
        uint8_t pressedEdge = (~raw) & lastState;  // released(1) -> pressed(0)
        for (uint8_t i = 0; i < 8; i++) {
          if (pressedEdge & (1 << i)) {
            int8_t btn = PIN_TO_BUTTON[i];
            if (btn >= 0) pushButton((ButtonId)btn);
          }
        }
        lastState = raw;
      }
    }

    vTaskDelay(POLL_INTERVAL);
  }
}
}  // namespace

namespace RockerButtonTask {
void start() {
  xTaskCreatePinnedToCore(task, "rocker_btn", 4096, nullptr, 2, nullptr, 0);
}
}  // namespace RockerButtonTask
