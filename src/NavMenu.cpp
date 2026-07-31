#include "NavMenu.h"
#include "Config.h"
#include "Display.h"

NavMenu g_navMenu;

namespace {
constexpr int ROWS_PER_PAGE = 4;
constexpr int ROW_HEIGHT = 13;
constexpr int VIEWPORT_TOP = 10;

// Renders a paged, cursor-marked list of `count` rows, calling `drawRow` for
// each visible one at its baseline y. Shared between the categories and
// tools screens so both page the same way WifiScannerPage's AP list does.
template <typename DrawRow>
void renderList(U8G2 &gfx, int count, int cursor, DrawRow drawRow) {
  if (count == 0) {
    gfx.drawStr(10, 34, "No tools yet");
    return;
  }
  int page = cursor / ROWS_PER_PAGE;
  int first = page * ROWS_PER_PAGE;
  for (int row = 0; row < ROWS_PER_PAGE; row++) {
    int idx = first + row;
    if (idx >= count) break;
    int baseline = VIEWPORT_TOP + row * ROW_HEIGHT + 8;
    drawRow(idx, baseline);
  }
}
}  // namespace

void NavMenu::begin(const Category *categories, int categoryCount) {
  categories_ = categories;
  categoryCount_ = categoryCount;
  favoritesMask_ = g_config.toolFavorites();
}

void NavMenu::openAtRoot() {
  open_ = true;
  level_ = LEVEL_CATEGORIES;
}

void NavMenu::openFocusedOn(Page *page) {
  int idx = flatIndexOf(page);
  if (idx < 0) {
    openAtRoot();
    return;
  }
  int remaining = idx;
  for (int c = 0; c < categoryCount_; c++) {
    if (remaining < categories_[c].toolCount) {
      open_ = true;
      level_ = LEVEL_TOOLS;
      categoryCursor_ = c;
      toolCursor_ = remaining;
      return;
    }
    remaining -= categories_[c].toolCount;
  }
  openAtRoot();  // shouldn't happen if flatIndexOf found it, but stay safe
}

int NavMenu::flatIndex(int categoryIdx, int toolIdx) const {
  int base = 0;
  for (int c = 0; c < categoryIdx; c++) base += categories_[c].toolCount;
  return base + toolIdx;
}

int NavMenu::flatIndexOf(const Page *page) const {
  int flat = 0;
  for (int c = 0; c < categoryCount_; c++) {
    const Category &cat = categories_[c];
    for (int t = 0; t < cat.toolCount; t++) {
      if (cat.tools[t].page == page) return flat;
      flat++;
    }
  }
  return -1;
}

bool NavMenu::isFavoriteFlat(int flatIdx) const {
  if (flatIdx < 0 || flatIdx >= 32) return false;
  return (favoritesMask_ & (1UL << flatIdx)) != 0;
}

void NavMenu::toggleFavorite(int flatIdx, bool on) {
  if (flatIdx < 0 || flatIdx >= 32) return;
  uint32_t next = on ? (favoritesMask_ | (1UL << flatIdx))
                     : (favoritesMask_ & ~(1UL << flatIdx));
  if (next == favoritesMask_) return;
  favoritesMask_ = next;
  g_config.setToolFavorites(favoritesMask_);
}

int NavMenu::favoriteCount() const {
  int n = 0;
  for (int c = 0; c < categoryCount_; c++) {
    for (int t = 0; t < categories_[c].toolCount; t++) {
      if (isFavoriteFlat(flatIndex(c, t))) n++;
    }
  }
  return n;
}

Page *NavMenu::favoritePage(int i) const {
  for (int c = 0; c < categoryCount_; c++) {
    const Category &cat = categories_[c];
    for (int t = 0; t < cat.toolCount; t++) {
      if (!isFavoriteFlat(flatIndex(c, t))) continue;
      if (i == 0) return cat.tools[t].page;
      i--;
    }
  }
  return nullptr;
}

Page *NavMenu::handleButton(ButtonId btn) {
  if (level_ == LEVEL_CATEGORIES) {
    if (categoryCount_ == 0) return nullptr;
    if (btn == BTN_UP) {
      categoryCursor_ = (categoryCursor_ <= 0) ? categoryCount_ - 1
                                               : categoryCursor_ - 1;
    } else if (btn == BTN_DOWN) {
      categoryCursor_ = (categoryCursor_ >= categoryCount_ - 1)
                             ? 0
                             : categoryCursor_ + 1;
    } else if (btn == BTN_MIDDLE || btn == BTN_RIGHT) {
      level_ = LEVEL_TOOLS;
      toolCursor_ = 0;
    } else if (btn == BTN_LEFT) {
      open_ = false;
    }
    return nullptr;
  }

  // LEVEL_TOOLS
  const Category &cat = categories_[categoryCursor_];
  if (btn == BTN_LEFT) {
    level_ = LEVEL_CATEGORIES;
    return nullptr;
  }
  if (cat.toolCount == 0) return nullptr;
  if (btn == BTN_UP) {
    toolCursor_ = (toolCursor_ <= 0) ? cat.toolCount - 1 : toolCursor_ - 1;
  } else if (btn == BTN_DOWN) {
    toolCursor_ =
        (toolCursor_ >= cat.toolCount - 1) ? 0 : toolCursor_ + 1;
  } else if (btn == BTN_MIDDLE || btn == BTN_RIGHT) {
    Page *page = cat.tools[toolCursor_].page;
    open_ = false;
    return page;
  } else if (btn == BTN_SET) {
    toggleFavorite(flatIndex(categoryCursor_, toolCursor_), true);
  } else if (btn == BTN_RESET) {
    toggleFavorite(flatIndex(categoryCursor_, toolCursor_), false);
  }
  return nullptr;
}

void NavMenu::render(U8G2 &gfx) {
  gfx.clearBuffer();
  gfx.setFont(u8g2_font_5x7_tf);

  if (level_ == LEVEL_CATEGORIES) {
    gfx.drawStr(0, 7, "MENU");
    gfx.drawHLine(0, 9, 128);
    renderList(gfx, categoryCount_, categoryCursor_,
               [&](int idx, int baseline) {
                 gfx.drawStr(0, baseline, idx == categoryCursor_ ? ">" : " ");
                 gfx.drawStr(8, baseline, categories_[idx].name);
               });
    gfx.sendBuffer();
    return;
  }

  const Category &cat = categories_[categoryCursor_];
  gfx.drawStr(0, 7, cat.name);
  if (cat.toolCount > 0) {
    char right[10];
    snprintf(right, sizeof(right), "%d/%d", toolCursor_ + 1, cat.toolCount);
    gfx.drawStr(128 - gfx.getStrWidth(right), 7, right);
  }
  gfx.drawHLine(0, 9, 128);
  renderList(gfx, cat.toolCount, toolCursor_, [&](int idx, int baseline) {
    gfx.drawStr(0, baseline, idx == toolCursor_ ? ">" : " ");
    gfx.drawStr(8, baseline, cat.tools[idx].name);
    if (isFavoriteFlat(flatIndex(categoryCursor_, idx))) {
      gfx.drawStr(122, baseline, "#");
    }
  });
  gfx.sendBuffer();
}
