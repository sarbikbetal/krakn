#include "PageManager.h"
#include "Log.h"

PageManager g_pages;

void PageManager::add(Page *page) {
  if (count_ >= MAX_PAGES) {
    Log::err("PageManager full, cannot add '%s'", page->name());
    return;
  }
  pages_[count_++] = page;
}

void PageManager::begin() {
  if (count_ == 0) return;
  index_ = 0;
  Log::info("Page -> %s", pages_[index_]->name());
  pages_[index_]->onEnter();
}

void PageManager::handleButton(ButtonId btn) {
  if (count_ == 0) return;

  if (btn == BTN_RIGHT || btn == BTN_LEFT) {
    pages_[index_]->onExit();
    index_ = (btn == BTN_RIGHT) ? (index_ + 1) % count_
                                 : (index_ + count_ - 1) % count_;
    Log::info("Page -> %s", pages_[index_]->name());
    pages_[index_]->onEnter();
  } else {
    pages_[index_]->onButton(btn);
  }
}

void PageManager::render(U8G2 &gfx) {
  if (count_ == 0) return;
  pages_[index_]->render(gfx);
}

Page *PageManager::current() {
  return count_ ? pages_[index_] : nullptr;
}
