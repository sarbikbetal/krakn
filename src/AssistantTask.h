#pragma once

// Voice assistant pipeline: listen -> transcribe -> stream LLM answer.
// AssistantPage calls startSession()/stopSession() on page enter/exit. The
// task never touches the display directly; it publishes to State assistant
// fields which AssistantPage renders.
namespace AssistantTask {
void start();          // create the FreeRTOS task
void startSession();   // begin a listen->answer cycle (from page onEnter)
void stopSession();    // abort current cycle (from page onExit)
}  // namespace AssistantTask
