#pragma once
#include "../../Page.h"

// Page 3: no-wake-word voice assistant. Entering the page starts a listen
// session; BTN_UP/BTN_DOWN scroll the answer. Rendering reflects the shared
// AssistantState published by AssistantTask.
class AssistantPage : public Page {
 public:
  const char *name() const override { return "Assistant"; }
  void onEnter() override;
  void onExit() override;
  void onButton(ButtonId btn) override;
  void render(U8G2 &gfx) override;
};
