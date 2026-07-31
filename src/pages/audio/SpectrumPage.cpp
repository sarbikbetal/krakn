#include "SpectrumPage.h"
#include <math.h>
#include <string.h>
#include "../AppState.h"
#include "../SpectrumTask.h"

namespace {
constexpr int HEADER_BASELINE = 7;
constexpr int GRAPH_TOP = 12;
constexpr int GRAPH_BOTTOM = 52;
constexpr int VOLUME_GRAPH_TOP = 12;
constexpr int VOLUME_GAUGE_X = 121;
constexpr int VOLUME_GAUGE_Y = 12;
constexpr int VOLUME_GAUGE_WIDTH = 6;  // 2px thinner than the former bar.
constexpr int VOLUME_GAUGE_HEIGHT = 41;
constexpr int VOLUME_CHART_WIDTH = VOLUME_GAUGE_X - 3;
constexpr float MAGNITUDE_GAIN = 48.0f;
constexpr float BASELINE_STD_MULTIPLIER = 2.5f;

int magnitudeToY(float normalizedMagnitude) {
  // Log compression makes quieter frequencies visible while retaining peaks.
  float scaled = log1pf(normalizedMagnitude * MAGNITUDE_GAIN) /
                 log1pf(MAGNITUDE_GAIN);
  return GRAPH_BOTTOM -
         (int)roundf(scaled * (GRAPH_BOTTOM - GRAPH_TOP));
}

}  // namespace

const char *SpectrumPage::modeName() const {
  switch (mode_) {
    case MODE_8KHZ:
      return "FFT 0-8kHz";
    case MODE_16KHZ:
      return "FFT 0-16kHz";
    case MODE_VOLUME:
      return "VOLUME dB";
    default:
      return "";
  }
}

void SpectrumPage::onEnter() {
  paused_ = false;
  mode_ = MODE_8KHZ;
  resetVolumeHistory();
  SpectrumTask::resume();
}

void SpectrumPage::onExit() { SpectrumTask::pause(); }

void SpectrumPage::onButton(ButtonId btn) {
  if (btn == BTN_MIDDLE) {
    paused_ = !paused_;
    if (paused_) {
      SpectrumTask::pause();
    } else {
      SpectrumTask::resume();
    }
    return;
  }

  if (btn == BTN_SET && mode_ != MODE_VOLUME) {
    SpectrumReading spectrum = State::spectrum();
    if (spectrum.valid) {
      startBaselineCalibration();
    }
    return;
  }

  if (btn == BTN_RESET && mode_ != MODE_VOLUME) {
    baselineSet_ = false;
    calibrating_ = false;
    return;
  }

  if (btn == BTN_UP || btn == BTN_DOWN) {
    int next = (int)mode_ + (btn == BTN_UP ? 1 : -1);
    if (next < 0) next = MODE_COUNT - 1;
    if (next >= MODE_COUNT) next = 0;
    mode_ = (Mode)next;
    if (mode_ == MODE_VOLUME) resetVolumeHistory();
  }
}

void SpectrumPage::resetVolumeHistory() {
  for (float &sample : volumeHistory_) sample = -90.0f;
  volumeCount_ = 0;
  lastVolumeTs_ = 0;
}

void SpectrumPage::appendVolume(float db, uint32_t ts) {
  if (ts == lastVolumeTs_) return;
  lastVolumeTs_ = ts;
  if (volumeCount_ < (int)(sizeof(volumeHistory_) / sizeof(volumeHistory_[0]))) {
    volumeHistory_[volumeCount_++] = db;
    return;
  }
  memmove(volumeHistory_, volumeHistory_ + 1,
          (volumeCount_ - 1) * sizeof(volumeHistory_[0]));
  volumeHistory_[volumeCount_ - 1] = db;
}

void SpectrumPage::startBaselineCalibration() {
  memset(baselineSum_, 0, sizeof(baselineSum_));
  memset(baselineSumSq_, 0, sizeof(baselineSumSq_));
  baselineFrames_ = 0;
  lastBaselineTs_ = 0;
  baselineSet_ = false;
  calibrating_ = true;
}

void SpectrumPage::sampleBaseline(const SpectrumReading &spectrum) {
  if (!calibrating_ || spectrum.ts == lastBaselineTs_) return;

  lastBaselineTs_ = spectrum.ts;
  for (int i = 0; i < 128; i++) {
    baselineSum_[i] += spectrum.bins[i];
    baselineSumSq_[i] += spectrum.bins[i] * spectrum.bins[i];
  }
  baselineFrames_++;
  if (baselineFrames_ < CALIBRATION_FRAMES) return;

  // Capture roughly two seconds of ambient audio. A threshold based on the
  // mean plus variation is markedly more stable than a single FFT snapshot.
  for (int i = 0; i < 128; i++) {
    float mean = baselineSum_[i] / baselineFrames_;
    float variance = baselineSumSq_[i] / baselineFrames_ - mean * mean;
    baseline_[i] =
        mean + BASELINE_STD_MULTIPLIER * sqrtf(fmaxf(0.0f, variance));
  }
  baselineSet_ = true;
  calibrating_ = false;
}

void SpectrumPage::render(U8G2 &gfx) {
  SpectrumReading spectrum = State::spectrum();
  if (spectrum.valid) sampleBaseline(spectrum);
  gfx.clearBuffer();
  gfx.setFont(u8g2_font_5x7_tf);
  if (mode_ == MODE_VOLUME && spectrum.valid) {
    char currentVolume[18];
    snprintf(currentVolume, sizeof(currentVolume), "VOLUME %.0fdB",
             spectrum.volumeDb);
    gfx.drawStr(0, HEADER_BASELINE, currentVolume);
  } else {
    gfx.drawStr(0, HEADER_BASELINE, modeName());
  }
  if (paused_) {
    gfx.drawStr(88, HEADER_BASELINE, "PAUSED");
  } else if (calibrating_) {
    gfx.drawStr(100, HEADER_BASELINE, "CAL");
  } else if (baselineSet_ && mode_ != MODE_VOLUME) {
    gfx.drawStr(92, HEADER_BASELINE, "BASE");
  }

  if (!spectrum.valid) {
    gfx.setFont(u8g2_font_6x10_tf);
    gfx.drawStr(20, 36, "Starting...");
    gfx.sendBuffer();
    return;
  }

  if (mode_ == MODE_VOLUME) {
    appendVolume(spectrum.volumeDb, spectrum.ts);

    float minDb = volumeHistory_[0];
    float maxDb = volumeHistory_[0];
    for (int i = 1; i < volumeCount_; i++) {
      minDb = fminf(minDb, volumeHistory_[i]);
      maxDb = fmaxf(maxDb, volumeHistory_[i]);
    }
    if (maxDb - minDb < 12.0f) {
      float center = (maxDb + minDb) / 2.0f;
      minDb = center - 6.0f;
      maxDb = center + 6.0f;
    }
    float padding = (maxDb - minDb) * 0.1f;
    minDb -= padding;
    maxDb += padding;

    // Fixed-scale current loudness gauge: -90 dBFS (silent) to 0 dBFS
    // (maximum digital level). The history beside it remains independently
    // auto-scaled to make small changes easy to see.
    float gaugeLevel = constrain((spectrum.volumeDb + 90.0f) / 90.0f,
                                 0.0f, 1.0f);
    gfx.drawFrame(VOLUME_GAUGE_X, VOLUME_GAUGE_Y, VOLUME_GAUGE_WIDTH,
                  VOLUME_GAUGE_HEIGHT);
    int filledHeight =
        (int)roundf((VOLUME_GAUGE_HEIGHT - 2) * gaugeLevel);
    if (filledHeight > 0) {
      int fillY = VOLUME_GAUGE_Y + VOLUME_GAUGE_HEIGHT - 1 - filledHeight;
      gfx.drawBox(VOLUME_GAUGE_X + 1, fillY, VOLUME_GAUGE_WIDTH - 2,
                  filledHeight);
    }
    for (int i = 1; i < 3; i++) {
      int y = VOLUME_GAUGE_Y +
              i * (VOLUME_GAUGE_HEIGHT - 1) / 3;
      gfx.drawHLine(VOLUME_GAUGE_X - 2, y, 3);
    }

    gfx.drawHLine(0, GRAPH_BOTTOM, VOLUME_CHART_WIDTH);
    gfx.setFont(u8g2_font_5x7_tf);
    char label[10];
    snprintf(label, sizeof(label), "%.0fdB", maxDb);
    gfx.drawStr(0, VOLUME_GRAPH_TOP + 6, label);
    snprintf(label, sizeof(label), "%.0fdB", minDb);
    gfx.drawStr(0, 63, label);

    if (volumeCount_ > 1) {
      int prevY = GRAPH_BOTTOM -
                  (int)roundf((volumeHistory_[0] - minDb) /
                              (maxDb - minDb) *
                                  (GRAPH_BOTTOM - VOLUME_GRAPH_TOP));
      for (int x = 1; x < VOLUME_CHART_WIDTH; x++) {
        int index = x * (volumeCount_ - 1) / (VOLUME_CHART_WIDTH - 1);
        int y = GRAPH_BOTTOM -
                (int)roundf((volumeHistory_[index] - minDb) /
                            (maxDb - minDb) *
                                (GRAPH_BOTTOM - VOLUME_GRAPH_TOP));
        gfx.drawLine(x - 1, prevY, x, y);
        prevY = y;
      }
    }
    gfx.sendBuffer();
    return;
  }

  int maxBin = mode_ == MODE_8KHZ ? 64 : 128;
  gfx.drawHLine(0, GRAPH_BOTTOM, gfx.getDisplayWidth());
  gfx.setFont(u8g2_font_6x10_tf);
  gfx.drawStr(0, 63, "0Hz");
  const char *maxLabel = mode_ == MODE_8KHZ ? "8kHz" : "16kHz";
  gfx.drawStr(gfx.getDisplayWidth() - gfx.getStrWidth(maxLabel), 63, maxLabel);

  // SET captures a user-selected ambient baseline. It is subtracted only
  // from FFT modes; volume remains raw by design.
  float filtered[128];
  for (int i = 0; i < maxBin; i++) {
    filtered[i] =
        fmaxf(0.0f, spectrum.bins[i] - (baselineSet_ ? baseline_[i] : 0.0f));
  }

  // Auto-scale the remaining non-DC signal after baseline subtraction.
  float peakMagnitude = 0.0f;
  for (int i = 1; i < maxBin; i++) {
    if (filtered[i] > peakMagnitude) peakMagnitude = filtered[i];
  }
  if (peakMagnitude < 0.000001f) peakMagnitude = 1.0f;

  int previousY = magnitudeToY(filtered[0] / peakMagnitude);
  for (int x = 1; x < gfx.getDisplayWidth(); x++) {
    int bin = x * (maxBin - 1) / (gfx.getDisplayWidth() - 1);
    int y = magnitudeToY(filtered[bin] / peakMagnitude);
    gfx.drawLine(x - 1, previousY, x, y);
    previousY = y;
  }

  gfx.sendBuffer();
}
