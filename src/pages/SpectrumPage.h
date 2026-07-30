#pragma once
#include "../Page.h"

// Page 3: live microphone analysis. UP/DOWN cycles 8 kHz FFT, 16 kHz FFT,
// and an auto-scaled volume history; MIDDLE freezes/resumes the view.
class SpectrumPage : public Page {
 public:
  const char *name() const override { return "Spectrum"; }
  void onEnter() override;
  void onExit() override;
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;

 private:
  enum Mode : uint8_t { MODE_8KHZ, MODE_16KHZ, MODE_VOLUME, MODE_COUNT };

  const char *modeName() const;
  void resetVolumeHistory();
  void appendVolume(float db, uint32_t ts);
  void startBaselineCalibration();
  void sampleBaseline(const SpectrumReading &spectrum);

  bool paused_ = false;
  bool baselineSet_ = false;
  bool calibrating_ = false;
  Mode mode_ = MODE_8KHZ;
  static constexpr uint8_t CALIBRATION_FRAMES = 24;
  float baseline_[128] = {0};
  float baselineSum_[128] = {0};
  float baselineSumSq_[128] = {0};
  uint8_t baselineFrames_ = 0;
  uint32_t lastBaselineTs_ = 0;
  float volumeHistory_[128] = {0};
  int volumeCount_ = 0;
  uint32_t lastVolumeTs_ = 0;
};
