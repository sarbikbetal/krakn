#include "SpectrumTask.h"
#include <arduinoFFT.h>
#include <math.h>
#include "AppState.h"
#include "AudioCapture.h"
#include "Log.h"

namespace {
constexpr uint16_t FFT_SAMPLES = 256;
constexpr double SAMPLE_RATE = 32000.0;
constexpr uint32_t FRAME_INTERVAL_MS = 80;
constexpr float MAX_FFT_MAGNITUDE = FFT_SAMPLES * 32768.0f / 2.0f;
// Suppress frames quieter than normal speech before auto-scaling. This is
// deliberately independent of the assistant VAD threshold so visual tuning
// does not alter speech-capture behavior.
constexpr float NOISE_GATE_RMS = 300.0f;
constexpr float NOISE_FLOOR_MULTIPLIER = 1.5f;
constexpr float NOISE_FLOOR_ALPHA = 0.05f;

int16_t samples[FFT_SAMPLES];
float real[FFT_SAMPLES];
float imag[FFT_SAMPLES];
float noiseFloor[FFT_SAMPLES / 2] = {0};
bool noiseFloorReady = false;
ArduinoFFT<float> fft(real, imag, FFT_SAMPLES, SAMPLE_RATE);

volatile bool requestedRunning = false;
volatile bool streamActive = false;
volatile bool pauseAcknowledgementPending = false;
SemaphoreHandle_t pausedSignal = nullptr;

float sampleRms() {
  uint64_t sumSq = 0;
  for (uint16_t i = 0; i < FFT_SAMPLES; i++) {
    sumSq += (int64_t)samples[i] * samples[i];
  }
  return sqrtf((float)sumSq / FFT_SAMPLES);
}

void publishSpectrum() {
  for (uint16_t i = 0; i < FFT_SAMPLES; i++) {
    real[i] = samples[i];
    imag[i] = 0.0f;
  }

  fft.windowing(FFTWindow::Hamming, FFTDirection::Forward);
  fft.compute(FFTDirection::Forward);
  fft.complexToMagnitude();

  SpectrumReading reading;
  if (sampleRms() < NOISE_GATE_RMS) {
    // Learn the idle spectral profile, then publish a stable zero frame.
    // The display's per-frame auto-scale can otherwise magnify this floor.
    for (uint16_t i = 0; i < FFT_SAMPLES / 2; i++) {
      noiseFloor[i] = noiseFloorReady
                          ? noiseFloor[i] * (1.0f - NOISE_FLOOR_ALPHA) +
                                real[i] * NOISE_FLOOR_ALPHA
                          : real[i];
    }
    noiseFloorReady = true;
  } else {
    for (uint16_t i = 0; i < FFT_SAMPLES / 2; i++) {
      float suppressed = real[i] - noiseFloor[i] * NOISE_FLOOR_MULTIPLIER;
      reading.bins[i] =
          constrain(suppressed / MAX_FFT_MAGNITUDE, 0.0f, 1.0f);
    }
  }
  reading.valid = true;
  State::setSpectrum(reading);
}

void task(void *) {
  for (;;) {
    if (!requestedRunning) {
      if (streamActive) {
        AudioCapture::streamEnd();
        streamActive = false;
      }
      if (pauseAcknowledgementPending) {
        pauseAcknowledgementPending = false;
        xSemaphoreGive(pausedSignal);
      }
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }

    if (!streamActive) {
      if (!AudioCapture::streamBegin()) {
        Log::err("Spectrum: microphone stream unavailable");
        requestedRunning = false;
        continue;
      }
      streamActive = true;
    }

    if (AudioCapture::streamRead(samples, FFT_SAMPLES)) {
      publishSpectrum();
    } else {
      Log::warn("Spectrum: microphone read failed");
    }
    vTaskDelay(pdMS_TO_TICKS(FRAME_INTERVAL_MS));
  }
}
}  // namespace

namespace SpectrumTask {
void start() {
  pausedSignal = xSemaphoreCreateBinary();
  xTaskCreatePinnedToCore(task, "spectrum", 6144, nullptr, 2, nullptr, 0);
}

void resume() { requestedRunning = true; }

void pause() {
  if (!requestedRunning && !streamActive) return;

  while (xSemaphoreTake(pausedSignal, 0) == pdTRUE) {
  }
  pauseAcknowledgementPending = true;
  requestedRunning = false;
  xSemaphoreTake(pausedSignal, pdMS_TO_TICKS(500));
}
}  // namespace SpectrumTask
