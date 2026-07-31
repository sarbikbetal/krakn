#pragma once
#include "../../Page.h"

// Audio category tools: live microphone analysis. Each instance is fixed to
// one view for its lifetime -- picking a different view is now the Nav
// Menu's job (Audio > Spectrum 8kHz / Spectrum 16kHz / Time series volume),
// so there is no more in-page UP/DOWN mode cycling. MIDDLE freezes/resumes
// the view (it's only reserved by PageManager on the Clock page).
class SpectrumPage : public Page {
 public:
  enum Mode : uint8_t { MODE_8KHZ, MODE_16KHZ, MODE_VOLUME };

  SpectrumPage(Mode mode, const char *name) : mode_(mode), name_(name) {}

  const char *name() const override { return name_; }
  void onEnter() override;
  void onExit() override;
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;

 private:
  const char *modeName() const;
  void resetVolumeHistory();
  void appendVolume(float db, uint32_t ts);
  void startBaselineCalibration();
  void sampleBaseline(const SpectrumReading &spectrum);

  bool paused_ = false;
  bool baselineSet_ = false;
  bool calibrating_ = false;
  const Mode mode_;
  const char *name_;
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
