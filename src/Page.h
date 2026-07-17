#pragma once
#include <U8g2lib.h>
#include "AppState.h"

// Abstract page interface. Adding a new screen is a pure add: implement this
// interface and register the instance with PageManager in main.cpp. Nothing in
// PageManager needs to change.
class Page {
 public:
  virtual ~Page() = default;

  virtual const char *name() const = 0;

  // Lifecycle hooks fired on page transitions.
  virtual void onEnter() {}
  virtual void onExit() {}

  // Context action for the active page (currently only BTN_2 is routed here;
  // BTN_1 is reserved by PageManager for page navigation).
  virtual void onButton(ButtonId btn) { (void)btn; }

  // Draw the full frame. Called on every UI tick while this page is active.
  virtual void render(U8G2 &gfx) = 0;
};
