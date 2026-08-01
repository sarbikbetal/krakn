#include "AssistantPage.h"
#include "../../AppState.h"
#include "../../AssistantTask.h"
#include "../../Display.h"

namespace {
constexpr int BODY_TOP_Y = 8;   // first baseline
constexpr int LINE_HEIGHT = 10;
constexpr int MAX_LINES = 6;    // 8,18,...,58 fits a 64px screen

int g_lastTotalLines = 0;  // set by render(), used by onButton() for clamping

String dots() {
  int d = (millis() / 400) % 4;
  String s;
  for (int i = 0; i < d; i++) s += '.';
  return s;
}
}  // namespace

void AssistantPage::onEnter() { AssistantTask::startSession(); }

void AssistantPage::onExit() { AssistantTask::stopSession(); }

void AssistantPage::onButton(ButtonId btn) {
  if (btn != BTN_DOWN && btn != BTN_UP) return;
  State::lockAssistant();
  AssistantState &s = State::assistantLocked();
  if (!s.streaming && s.phase == AS_ANSWER) {
    int maxScroll = g_lastTotalLines - MAX_LINES;
    if (maxScroll < 0) maxScroll = 0;
    if (btn == BTN_DOWN) {
      // Page down through the answer; wrap to top once past the end.
      s.scrollLine += MAX_LINES;
      if (s.scrollLine > maxScroll) s.scrollLine = 0;
    } else {
      // Page up; wrap to the bottom once past the top.
      s.scrollLine -= MAX_LINES;
      if (s.scrollLine < 0) s.scrollLine = maxScroll;
    }
  }
  State::unlockAssistant();
}

void AssistantPage::render(U8G2 &gfx) {
  AssistantState s = State::assistantCopy();

  gfx.clearBuffer();
  Display::setBodyFont();

  switch (s.phase) {
    case AS_CONNECTING: {
      String msg = "Connecting" + dots();
      gfx.drawStr((gfx.getDisplayWidth() - gfx.getStrWidth("Connecting...")) / 2,
                  30, msg.c_str());
      break;
    }
    case AS_IDLE:
    case AS_LISTENING: {
      String msg = "Listening" + dots();
      gfx.drawStr((gfx.getDisplayWidth() - gfx.getStrWidth("Listening...")) / 2,
                  30, msg.c_str());
      gfx.drawStr(0, 60, "Speak now");
      break;
    }
    case AS_TRANSCRIBING: {
      String msg = "Transcribing" + dots();
      gfx.drawStr(4, 30, msg.c_str());
      break;
    }
    case AS_THINKING:
    case AS_ANSWER: {
      // Build one wrapped, scrollable block: question then answer.
      String block = "Q: " + s.transcript + "\n";
      if (s.answer.isEmpty()) {
        block += "\nThinking" + dots();
      } else {
        block += "\nA: " + s.answer;
      }

      std::vector<String> lines =
          Display::wrapText(block, gfx.getDisplayWidth());
      g_lastTotalLines = (int)lines.size();

      int scroll = s.scrollLine;
      if (s.streaming || s.answer.isEmpty()) {
        // Auto-scroll to keep the newest text visible while streaming.
        scroll = g_lastTotalLines - MAX_LINES;
        if (scroll < 0) scroll = 0;
      }
      Display::drawWrappedLines(lines, BODY_TOP_Y, LINE_HEIGHT, MAX_LINES,
                                scroll);

      // Scroll indicator when there is more below.
      if (!s.streaming && g_lastTotalLines > scroll + MAX_LINES) {
        gfx.drawStr(gfx.getDisplayWidth() - 6, 62, "v");
      }
      break;
    }
    case AS_ERROR: {
      std::vector<String> lines =
          Display::wrapText("Error: " + s.error, gfx.getDisplayWidth());
      Display::drawWrappedLines(lines, BODY_TOP_Y, LINE_HEIGHT, MAX_LINES, 0);
      break;
    }
  }

  gfx.sendBuffer();
}
