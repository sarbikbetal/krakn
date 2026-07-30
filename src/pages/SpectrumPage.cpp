#include "SpectrumPage.h"
#include <math.h>
#include "../AppState.h"
#include "../SpectrumTask.h"

namespace {
constexpr int HEADER_BASELINE = 7;
constexpr int GRAPH_TOP = 12;
constexpr int GRAPH_BOTTOM = 52;
constexpr float MAGNITUDE_GAIN = 48.0f;

int magnitudeToY(float normalizedMagnitude) {
  // Log compression makes quieter frequencies visible while retaining peaks.
  float scaled = log1pf(normalizedMagnitude * MAGNITUDE_GAIN) /
                 log1pf(MAGNITUDE_GAIN);
  return GRAPH_BOTTOM -
         (int)roundf(scaled * (GRAPH_BOTTOM - GRAPH_TOP));
}
}  // namespace

void SpectrumPage::onEnter() {
  paused_ = false;
  SpectrumTask::resume();
}

void SpectrumPage::onExit() { SpectrumTask::pause(); }

void SpectrumPage::onButton(ButtonId btn) {
  if (btn != BTN_MIDDLE) return;

  paused_ = !paused_;
  if (paused_) {
    SpectrumTask::pause();
  } else {
    SpectrumTask::resume();
  }
}

void SpectrumPage::render(U8G2 &gfx) {
  SpectrumReading spectrum = State::spectrum();

  gfx.clearBuffer();
  gfx.setFont(u8g2_font_5x7_tf);
  gfx.drawStr(0, HEADER_BASELINE, "SPECTRUM");
  if (paused_) gfx.drawStr(88, HEADER_BASELINE, "PAUSED");

  gfx.drawHLine(0, GRAPH_BOTTOM, gfx.getDisplayWidth());
  gfx.setFont(u8g2_font_6x10_tf);
  gfx.drawStr(0, 63, "0Hz");
  gfx.drawStr(gfx.getDisplayWidth() - gfx.getStrWidth("16kHz"), 63, "16kHz");

  if (!spectrum.valid) {
    gfx.setFont(u8g2_font_6x10_tf);
    gfx.drawStr(20, 36, "Starting...");
    gfx.sendBuffer();
    return;
  }

  // Scale every frame to its loudest non-DC frequency, so quiet speech is as
  // visible as loud speech. Ignore bin 0 because microphone DC offset can
  // otherwise flatten the meaningful part of the spectrum.
  float peakMagnitude = 0.0f;
  for (int i = 1; i < gfx.getDisplayWidth(); i++) {
    if (spectrum.bins[i] > peakMagnitude) peakMagnitude = spectrum.bins[i];
  }
  if (peakMagnitude < 0.000001f) peakMagnitude = 1.0f;

  int previousY = magnitudeToY(spectrum.bins[0] / peakMagnitude);
  for (int x = 1; x < gfx.getDisplayWidth(); x++) {
    int y = magnitudeToY(spectrum.bins[x] / peakMagnitude);
    gfx.drawLine(x - 1, previousY, x, y);
    previousY = y;
  }

  gfx.sendBuffer();
}
