#pragma once

// Polls a PCF8574T I2C IO expander wired to a 5D rocker + set/reset button
// (7 lines, active-low w/ internal pull-ups) and pushes ButtonId events onto
// g_buttonQueue as they're pressed. Runs as its own FreeRTOS task.
namespace RockerButtonTask {
void start();
}
