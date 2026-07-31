#pragma once
#include "Page.h"

// Drives the top-level navigation: the Clock page (home), the Nav Menu
// overlay, and whichever tool page is currently active.
//
//  - BTN_MIDDLE opens the Nav Menu (at the root category list) only from
//    the Clock page. On every other page it's forwarded to the active
//    page's onButton() as a normal context action.
//  - BTN_LEFT/BTN_RIGHT behave differently depending on how the active page
//    was reached: pages reached by cycling (home, the pinned page, or a
//    favorited tool reached via the ring) continue cycling the ring; pages
//    reached by drilling into the Nav Menu treat LEFT as "back to menu"
//    (reopening it focused on the active tool) while RIGHT falls through to
//    the page (there's no "next" off the ring to advance to).
//  - Everything else (UP/DOWN/SET/RESET) is forwarded to the active page.
class PageManager {
 public:
  // `pinned`, if given, is permanently woven into the LEFT/RIGHT ring right
  // after `home` -- unlike catalog tools, it isn't favorited/unfavorited via
  // the Nav Menu (it isn't in the catalog at all) and can't be cycled out.
  void begin(Page *home, Page *pinned = nullptr);
  void handleButton(ButtonId btn);
  void render(U8G2 &gfx);

  Page *current() { return active_; }

 private:
  enum EntryMode { ENTERED_VIA_RING, ENTERED_VIA_MENU };

  void switchTo(Page *page, EntryMode mode);
  void cycleFavorite(int dir);

  Page *home_ = nullptr;
  Page *pinned_ = nullptr;
  Page *active_ = nullptr;
  EntryMode entryMode_ = ENTERED_VIA_RING;
};

extern PageManager g_pages;
