#pragma once
#include "../Page.h"

// Page 1: time + date (NTP) and SHT31 temperature / humidity.
class ClockPage : public Page {
 public:
  const char *name() const override { return "Clock"; }
  void render(U8G2 &gfx) override;
};
