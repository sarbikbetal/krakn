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

  // Per-page button handling. BTN_LEFT/BTN_RIGHT are reserved by
  // PageManager for ring cycling / back-to-menu and usually never reach
  // here (RIGHT is the one exception -- see PageManager's header comment).
  // BTN_MIDDLE is reserved too, but only on the Clock page (elsewhere it's
  // a normal context action forwarded here, e.g. pause or a detail popup).
  // BTN_UP/BTN_DOWN (scroll) and BTN_SET/BTN_RESET (context actions) are
  // always forwarded as-is.
  virtual void onButton(ButtonId btn) { (void)btn; }

  // Draw the full frame. Called on every UI tick while this page is active.
  virtual void render(U8G2 &gfx) = 0;
};
