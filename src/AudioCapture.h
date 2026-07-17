#pragma once
#include <Arduino.h>

// Captures audio from the INMP441 (I2S) into a PSRAM buffer as 16 kHz / 16-bit
// mono PCM, using RMS energy VAD to auto-stop at end of speech. Produces a
// ready-to-POST WAV blob. Used by AssistantTask (single owner; not a task).
namespace AudioCapture {
bool begin();  // configure i2s_std RX channel + allocate PSRAM buffer

// Record one utterance:
//  - waits up to initialTimeoutMs for speech to begin (returns false if none),
//  - then records until ~800ms trailing silence or the buffer fills.
// On success, *wav / *wavLen point at an internal WAV buffer (valid until the
// next record() call). Returns false on timeout/error.
bool record(const uint8_t **wav, size_t *wavLen, uint32_t initialTimeoutMs);

// Cancel a record() in progress (called from another context on page exit).
void cancel();
}  // namespace AudioCapture
