#pragma once
#include "Page.h"

// Holds an ordered registry of pages. BTN_LEFT/BTN_RIGHT step to the
// previous/next page (wrapping); every other button is forwarded to the
// active page's onButton().
class PageManager {
 public:
  void add(Page *page);   // register a page (order = navigation order)
  void begin();           // fire onEnter for the first page
  void handleButton(ButtonId btn);
  void render(U8G2 &gfx);  // render the active page

  Page *current();
  int currentIndex() const { return index_; }

 private:
  static constexpr int MAX_PAGES = 8;
  Page *pages_[MAX_PAGES] = {nullptr};
  int count_ = 0;
  int index_ = 0;
};

extern PageManager g_pages;
