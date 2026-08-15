#pragma once

// Polls a PCF8574T I2C IO expander wired to a 5D rocker + set/reset button
// (7 lines, active-low w/ internal pull-ups) and pushes ButtonId events onto
// g_buttonQueue as they're pressed. UP/DOWN/LEFT/RIGHT auto-repeat while
// held; SET/RESET/MIDDLE fire once. High-priority core-0 task; try-locks
// the shared I2C bus so OLED flush never stalls the poller.
namespace RockerButtonTask {
void start();
}
