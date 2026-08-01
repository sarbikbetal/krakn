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

  // Lets a page opt into handling BTN_LEFT itself for this frame instead of
  // PageManager's default ring-cycle / back-to-menu handling -- e.g. a
  // modal-like sub-view (SignalWaterfallPage's chart) where LEFT should step
  // back a level within the page rather than leaving it outright.
  virtual bool consumesLeft() const { return false; }

  // Symmetric hook for BTN_RIGHT -- e.g. ChannelHistogramPage's top-level
  // view claims RIGHT unconditionally (regardless of ring vs. menu entry)
  // to move its channel cursor instead of cycling the favorites ring.
  virtual bool consumesRight() const { return false; }

  // Draw the full frame. Called on every UI tick while this page is active.
  virtual void render(U8G2 &gfx) = 0;
};
