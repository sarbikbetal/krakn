#pragma once
#include "../Page.h"

// Page 2: internet weather from Open-Meteo.
class WeatherPage : public Page {
 public:
  const char *name() const override { return "Weather"; }
  void render(U8G2 &gfx) override;
};
