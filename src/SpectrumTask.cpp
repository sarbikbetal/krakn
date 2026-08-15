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

int16_t samples[FFT_SAMPLES];
float real[FFT_SAMPLES];
float imag[FFT_SAMPLES];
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
  float rms = sampleRms();
  for (uint16_t i = 0; i < FFT_SAMPLES; i++) {
    real[i] = samples[i];
    imag[i] = 0.0f;
  }

  fft.windowing(FFTWindow::Hamming, FFTDirection::Forward);
  fft.compute(FFTDirection::Forward);
  fft.complexToMagnitude();

  SpectrumReading reading;
  for (uint16_t i = 0; i < FFT_SAMPLES / 2; i++) {
    reading.bins[i] =
        constrain(real[i] / MAX_FFT_MAGNITUDE, 0.0f, 1.0f);
  }
  // Volume mode intentionally reports the unfiltered microphone signal.
  reading.volumeDb = fmaxf(-90.0f, 20.0f * log10f(rms / 32768.0f));
  reading.ts = millis();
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
  // Core 1, below UI: 256-point FFT is CPU-heavy and previously shared
  // core 0 with the rocker poller (and the Wi-Fi stack). Leftover APP_CPU
  // time is enough; input latency is not.
  xTaskCreatePinnedToCore(task, "spectrum", 6144, nullptr, 1, nullptr, 1);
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
