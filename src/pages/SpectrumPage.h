#pragma once
#include "../Page.h"

// Page 3: live microphone FFT line graph. MIDDLE freezes/resumes the view.
class SpectrumPage : public Page {
 public:
  const char *name() const override { return "Spectrum"; }
  void onEnter() override;
  void onExit() override;
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;

 private:
  bool paused_ = false;
};
