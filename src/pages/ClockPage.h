#pragma once
#include "../Page.h"

// Page 1: time + date (NTP) and SHT31 temperature / humidity. UP/DOWN toggles
// between the dashboard and current-month calendar.
class ClockPage : public Page {
 public:
  const char *name() const override { return "Clock"; }
  void onEnter() override { showCalendar_ = false; }
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;

 private:
  bool showCalendar_ = false;
};
