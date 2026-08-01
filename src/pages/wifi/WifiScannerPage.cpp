#include "WifiScannerPage.h"

void WifiScannerPage::onEnter() {
  detailOpen_ = false;
  scanner_.begin();
  list_.reset(scanner_);
}

void WifiScannerPage::onExit() { scanner_.end(); }

void WifiScannerPage::onButton(ButtonId btn) {
  if (btn == BTN_MIDDLE || btn == BTN_RIGHT) {
    if (scanner_.count() > 0) {
      detailOpen_ = !detailOpen_;
      if (detailOpen_) apDetail_.reset();
    }
    return;
  }

  if (detailOpen_) {
    // Scroll the detail body; MIDDLE/RIGHT (handled above) is the only way
    // out.
    apDetail_.onButton(btn);
    return;
  }

  list_.onButton(btn, scanner_);
}

void WifiScannerPage::render(U8G2 &gfx) {
  scanner_.tick();

  if (detailOpen_) {
    int selIdx = list_.selectedIndex(scanner_);
    if (selIdx < 0) {
      detailOpen_ = false;
    } else {
      apDetail_.render(gfx, scanner_.at(selIdx));
      return;
    }
  }

  list_.render(gfx, scanner_);
}
