#pragma once

// Polls the SHT31 temperature/humidity sensor and publishes readings to
// State::setSensor(). Runs as its own FreeRTOS task.
namespace SensorTask {
void start();
}
