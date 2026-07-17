#include "AssistantTask.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClient.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "AppState.h"
#include "AudioCapture.h"
#include "Log.h"
#include "NetManager.h"

namespace {
// Grace period to start speaking after the page opens before we give up.
constexpr uint32_t LISTEN_TIMEOUT_MS = 4000;

SemaphoreHandle_t startSig = nullptr;
volatile bool abortFlag = false;

void setPhase(AssistantPhase phase) {
  State::lockAssistant();
  State::assistantLocked().phase = phase;
  State::unlockAssistant();
}

void setError(const String &msg) {
  State::lockAssistant();
  AssistantState &s = State::assistantLocked();
  s.phase = AS_ERROR;
  s.error = msg;
  s.streaming = false;
  State::unlockAssistant();
  Log::warn("Assistant error: %s", msg.c_str());
}

void resetState() {
  State::lockAssistant();
  AssistantState &s = State::assistantLocked();
  s.phase = AS_LISTENING;
  s.transcript = "";
  s.answer = "";
  s.error = "";
  s.scrollLine = 0;
  s.streaming = false;
  State::unlockAssistant();
}

// POST WAV to /transcribe, return transcript text (empty on failure).
bool transcribe(const uint8_t *wav, size_t len, String &out) {
  String base = Net::serverBaseUrl();
  if (base.isEmpty()) {
    setError("Server not found");
    return false;
  }
  String url = base + "/transcribe";
  Log::info("POST %s (%u bytes WAV)", url.c_str(), (unsigned)len);
  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(30000);
  if (!http.begin(url)) {
    Log::err("/transcribe http.begin() failed");
    return false;
  }
  http.addHeader("Content-Type", "audio/wav");
  uint32_t t0 = millis();
  int code = http.POST((uint8_t *)wav, len);
  if (code != 200) {
    // Negative codes are client-side errors (-1 = connection refused/failed,
    // -11 = read timeout). See HTTPClient errorToString.
    Log::warn("/transcribe HTTP %d (%s) after %ums", code,
              http.errorToString(code).c_str(), millis() - t0);
    http.end();
    return false;
  }
  Log::info("/transcribe HTTP 200 in %ums", millis() - t0);
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream());
  http.end();
  if (err) {
    Log::warn("/transcribe JSON: %s", err.c_str());
    return false;
  }
  out = String((const char *)(doc["text"] | ""));
  out.trim();
  return true;
}

// POST prompt to /chat and stream the plain-text response, appending tokens to
// the assistant answer as they arrive.
bool chatStream(const String &prompt) {
  String base = Net::serverBaseUrl();
  if (base.isEmpty()) {
    setError("Server not found");
    return false;
  }
  String url = base + "/chat";
  Log::info("POST %s", url.c_str());
  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(60000);
  if (!http.begin(url)) {
    Log::err("/chat http.begin() failed");
    return false;
  }
  http.addHeader("Content-Type", "application/json");

  JsonDocument reqDoc;
  reqDoc["prompt"] = prompt;
  String body;
  serializeJson(reqDoc, body);

  int code = http.POST(body);
  if (code != 200) {
    Log::warn("/chat HTTP %d (%s)", code, http.errorToString(code).c_str());
    http.end();
    return false;
  }
  Log::info("/chat streaming...");

  WiFiClient *stream = http.getStreamPtr();
  uint8_t buf[128];
  bool gotAny = false;
  uint32_t idleStart = millis();

  while (http.connected() && !abortFlag) {
    size_t avail = stream->available();
    if (avail) {
      int n = stream->readBytes(buf, min(avail, sizeof(buf)));
      if (n > 0) {
        gotAny = true;
        idleStart = millis();
        State::lockAssistant();
        AssistantState &s = State::assistantLocked();
        for (int i = 0; i < n; i++) s.answer += (char)buf[i];
        State::unlockAssistant();
      }
    } else {
      if (millis() - idleStart > 60000) break;  // stall guard
      vTaskDelay(pdMS_TO_TICKS(20));
    }
  }
  http.end();
  return gotAny && !abortFlag;
}

void runSession() {
  abortFlag = false;

  if (!Net::isConnected()) {
    setError("No WiFi");
    return;
  }
  if (Net::serverBaseUrl().isEmpty()) {
    setError("Server not found");
    return;
  }

  resetState();  // AS_LISTENING

  const uint8_t *wav = nullptr;
  size_t wavLen = 0;
  if (!AudioCapture::record(&wav, &wavLen, LISTEN_TIMEOUT_MS)) {
    if (!abortFlag) setError("Didn't catch that");
    return;
  }
  if (abortFlag) return;

  setPhase(AS_TRANSCRIBING);
  String transcript;
  if (!transcribe(wav, wavLen, transcript) || transcript.isEmpty()) {
    if (!abortFlag) setError("Transcription failed");
    return;
  }
  if (abortFlag) return;

  State::lockAssistant();
  {
    AssistantState &s = State::assistantLocked();
    s.transcript = transcript;
    s.answer = "";
    s.phase = AS_THINKING;
    s.streaming = true;
    s.scrollLine = 0;
  }
  State::unlockAssistant();
  Log::info("Transcript: %s", transcript.c_str());

  bool ok = chatStream(transcript);

  State::lockAssistant();
  {
    AssistantState &s = State::assistantLocked();
    s.streaming = false;
    s.phase = ok ? AS_ANSWER : AS_ERROR;
    if (!ok && s.error.isEmpty()) s.error = "LLM failed";
  }
  State::unlockAssistant();
}

void task(void *) {
  for (;;) {
    xSemaphoreTake(startSig, portMAX_DELAY);
    runSession();
  }
}
}  // namespace

namespace AssistantTask {

void start() {
  startSig = xSemaphoreCreateBinary();
  xTaskCreatePinnedToCore(task, "assistant", 12288, nullptr, 3, nullptr, 1);
}

void startSession() {
  abortFlag = false;
  xSemaphoreGive(startSig);
}

void stopSession() {
  abortFlag = true;
  AudioCapture::cancel();
}

}  // namespace AssistantTask
