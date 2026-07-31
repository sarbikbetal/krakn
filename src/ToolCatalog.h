#pragma once
#include "Page.h"

// Static description of every tool reachable from the Nav Menu, grouped by
// category. The actual Category[] table is data owned by main.cpp (it needs
// to reference the Page instances constructed there); NavMenu just walks it.
//
// A tool's *flat index* -- its position if every category's tools were
// concatenated in table order -- is what favorites are keyed by (see
// Config::toolFavorites()), so this table's order must stay stable across
// firmware builds for a device's saved favorites to keep meaning the same
// tools.
struct Tool {
  const char *name;
  Page *page;
};

struct Category {
  const char *name;
  const Tool *tools;
  int toolCount;
};
