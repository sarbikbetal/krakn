#include "PageManager.h"
#include "Log.h"
#include "NavMenu.h"

PageManager g_pages;

void PageManager::begin(Page *home, Page *pinned) {
  home_ = home;
  pinned_ = pinned;
  active_ = home;
  entryMode_ = ENTERED_VIA_RING;
  Log::info("Page -> %s", active_->name());
  active_->onEnter();
}

void PageManager::switchTo(Page *page, EntryMode mode) {
  if (page == active_) {
    entryMode_ = mode;
    return;
  }
  active_->onExit();
  active_ = page;
  entryMode_ = mode;
  Log::info("Page -> %s", active_->name());
  active_->onEnter();
}

void PageManager::cycleFavorite(int dir) {
  // Ring layout: [home_, pinned_ (if any), favorite tools...].
  int pinnedSlots = pinned_ ? 1 : 0;
  int favCount = g_navMenu.favoriteCount();
  int ringSize = 1 + pinnedSlots + favCount;
  if (ringSize <= 1) return;

  int curIdx = 0;
  if (active_ == pinned_) {
    curIdx = 1;
  } else if (active_ != home_) {
    for (int i = 0; i < favCount; i++) {
      if (g_navMenu.favoritePage(i) == active_) {
        curIdx = 1 + pinnedSlots + i;
        break;
      }
    }
  }
  int nextIdx = (curIdx + dir + ringSize) % ringSize;

  Page *next;
  if (nextIdx == 0) {
    next = home_;
  } else if (pinnedSlots && nextIdx == 1) {
    next = pinned_;
  } else {
    next = g_navMenu.favoritePage(nextIdx - 1 - pinnedSlots);
  }
  if (next) switchTo(next, ENTERED_VIA_RING);
}

void PageManager::handleButton(ButtonId btn) {
  if (!active_) return;

  if (g_navMenu.isOpen()) {
    Page *selected = g_navMenu.handleButton(btn);
    if (selected) {
      switchTo(selected, ENTERED_VIA_MENU);
    } else if (!g_navMenu.isOpen()) {
      // LEFT at the menu root closed it -- return to the Clock page.
      switchTo(home_, ENTERED_VIA_RING);
    }
    return;
  }

  // MIDDLE only opens the Nav Menu from the Clock page; on every other page
  // it's a per-page context action (falls through to onButton() below --
  // e.g. SpectrumPage's pause, WifiScannerPage's detail popup).
  if (btn == BTN_MIDDLE && active_ == home_) {
    g_navMenu.openFocusedOn(active_);
    return;
  }

  if (btn == BTN_LEFT || btn == BTN_RIGHT) {
    if (btn == BTN_LEFT && active_->consumesLeft()) {
      active_->onButton(btn);
      return;
    }
    if (btn == BTN_RIGHT && active_->consumesRight()) {
      active_->onButton(btn);
      return;
    }
    if (active_ == home_ || entryMode_ == ENTERED_VIA_RING) {
      cycleFavorite(btn == BTN_RIGHT ? 1 : -1);
      return;
    }
    // Reached via the Nav Menu: LEFT is "back" (reopens the menu focused on
    // this tool); RIGHT has no ring to advance, so let it fall through to
    // the page (e.g. WifiScannerPage also opens its detail popup on RIGHT).
    if (btn == BTN_LEFT) {
      g_navMenu.openFocusedOn(active_);
      return;
    }
  }

  active_->onButton(btn);
}

void PageManager::render(U8G2 &gfx) {
  if (g_navMenu.isOpen()) {
    g_navMenu.render(gfx);
    return;
  }
  if (active_) active_->render(gfx);
}
