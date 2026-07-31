#pragma once
#include "ToolCatalog.h"

// The hierarchical Tool Categories > Tools menu, opened globally with
// BTN_MIDDLE (see PageManager). Two levels deep by design -- categories,
// then the tools inside one:
//   Categories: UP/DOWN move the cursor, MIDDLE/RIGHT drill into the
//               highlighted category, LEFT closes the menu (-> Clock page).
//   Tools:      UP/DOWN move the cursor, MIDDLE/RIGHT opens the highlighted
//               tool, LEFT goes back up to the category list. SET favorites
//               the highlighted tool (star suffix); RESET unfavorites it.
//
// Also owns the favorites bitmask (persisted via Config) that PageManager
// uses to build the Clock page's LEFT/RIGHT cycling ring.
class NavMenu {
 public:
  void begin(const Category *categories, int categoryCount);

  bool isOpen() const { return open_; }
  void openAtRoot();
  // Opens focused on whichever category/tool `page` belongs to (falls back
  // to the root if `page` isn't in the catalog, e.g. the Clock page itself).
  void openFocusedOn(Page *page);

  // Feeds one button to the menu while it's open. Returns the tool page to
  // switch to if MIDDLE/RIGHT just activated one (and closes the menu),
  // otherwise nullptr. LEFT at the root level closes the menu (isOpen()
  // becomes false) without returning a page -- the caller should then
  // switch to its home page itself.
  Page *handleButton(ButtonId btn);

  void render(U8G2 &gfx);

  int favoriteCount() const;
  Page *favoritePage(int i) const;  // i in [0, favoriteCount())
  int flatIndexOf(const Page *page) const;

 private:
  enum Level { LEVEL_CATEGORIES, LEVEL_TOOLS };

  int flatIndex(int categoryIdx, int toolIdx) const;
  bool isFavoriteFlat(int flatIdx) const;
  void toggleFavorite(int flatIdx, bool on);

  const Category *categories_ = nullptr;
  int categoryCount_ = 0;
  bool open_ = false;
  Level level_ = LEVEL_CATEGORIES;
  int categoryCursor_ = 0;
  int toolCursor_ = 0;
  uint32_t favoritesMask_ = 0;
};

extern NavMenu g_navMenu;
