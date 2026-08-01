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
// How long to wait for WiFi to come up before giving up on a session --
// WiFi is off by default now (see NetManager), so opening the Assistant
// page has to wake it first.
constexpr uint32_t CONNECT_WAIT_MS = 10000;
// How much longer to keep WiFi up after the session ends, so asking a
// quick follow-up question doesn't pay the reconnect cost all over again.
constexpr uint32_t LINGER_MS = 8000;

SemaphoreHandle_t startSig = nullptr;
volatile bool abortFlag = false;

// RAII hold on the connection for exactly the lifetime of one session,
// regardless of which early-return path setError() takes.
struct NetHold {
  NetHold() { Net::acquire(); }
  ~NetHold() {
    Net::wake(LINGER_MS);  // keep it up briefly after we let go too
    Net::release();
  }
};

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

// Append raw bytes to the assistant answer so the UI updates live.
void appendAnswer(const uint8_t *data, size_t n) {
  State::lockAssistant();
  AssistantState &s = State::assistantLocked();
  for (size_t i = 0; i < n; i++) s.answer += (char)data[i];
  State::unlockAssistant();
}

// Read a single line (terminated by '\n', with an optional trailing '\r')
// from the stream. Used to parse the hex chunk-size prefix that precedes
// each chunk of an HTTP "Transfer-Encoding: chunked" body. Returns false on
// abort, disconnect, or if no data arrives within timeoutMs.
bool readChunkedLine(WiFiClient *stream, HTTPClient &http, String &line,
                     uint32_t timeoutMs) {
  line = "";
  uint32_t idleStart = millis();
  while (http.connected() && !abortFlag) {
    if (stream->available()) {
      char c = (char)stream->read();
      idleStart = millis();
      if (c == '\n') {
        if (line.endsWith("\r")) line.remove(line.length() - 1);
        return true;
      }
      line += c;
    } else {
      if (millis() - idleStart > timeoutMs) return false;
      vTaskDelay(pdMS_TO_TICKS(10));
    }
  }
  return false;
}

// Read exactly n bytes of chunk data from the stream, appending each burst
// to the assistant answer as it arrives (so partial chunks still stream
// live to the screen).
bool readChunkedData(WiFiClient *stream, HTTPClient &http, size_t n,
                     uint32_t timeoutMs) {
  size_t got = 0;
  uint32_t idleStart = millis();
  uint8_t buf[128];
  while (got < n) {
    if (!http.connected() || abortFlag) return false;
    size_t avail = stream->available();
    if (avail) {
      size_t want = min(n - got, sizeof(buf));
      int r = stream->readBytes(buf, min(avail, want));
      if (r > 0) {
        got += r;
        idleStart = millis();
        appendAnswer(buf, r);
      }
    } else {
      if (millis() - idleStart > timeoutMs) return false;
      vTaskDelay(pdMS_TO_TICKS(10));
    }
  }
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
  constexpr uint32_t STALL_TIMEOUT_MS = 60000;
  bool gotAny = false;

  // getStreamPtr() exposes the raw TCP stream, bypassing HTTPClient's own
  // chunk decoding. FastAPI's StreamingResponse (no Content-Length) always
  // sends "Transfer-Encoding: chunked", so each write on the wire is framed
  // as "<hex length>\r\n<data>\r\n" — we must strip that framing ourselves,
  // otherwise the hex lengths and chunk boundaries show up as extra text
  // and newlines on screen.
  if (http.getSize() < 0) {
    for (;;) {
      String sizeLine;
      if (!readChunkedLine(stream, http, sizeLine, STALL_TIMEOUT_MS)) break;
      if (sizeLine.isEmpty()) continue;  // tolerate stray blank lines
      long chunkLen = strtol(sizeLine.c_str(), nullptr, 16);
      if (chunkLen <= 0) break;  // 0-length chunk marks end of body
      if (!readChunkedData(stream, http, (size_t)chunkLen, STALL_TIMEOUT_MS))
        break;
      gotAny = true;
      // Consume the trailing CRLF that follows every chunk's data.
      char crlf[2];
      if (stream->readBytes(crlf, 2) != 2) break;
    }
  } else {
    // Content-Length was provided; read the body as-is.
    uint8_t buf[128];
    uint32_t idleStart = millis();
    while (http.connected() && !abortFlag) {
      size_t avail = stream->available();
      if (avail) {
        int n = stream->readBytes(buf, min(avail, sizeof(buf)));
        if (n > 0) {
          gotAny = true;
          idleStart = millis();
          appendAnswer(buf, n);
        }
      } else {
        if (millis() - idleStart > STALL_TIMEOUT_MS) break;
        vTaskDelay(pdMS_TO_TICKS(20));
      }
    }
  }
  http.end();
  return gotAny && !abortFlag;
}

void runSession() {
  abortFlag = false;
  NetHold netHold;  // holds the connection open for the whole session

  setPhase(AS_CONNECTING);
  uint32_t waitStart = millis();
  while (!Net::isConnected() && !abortFlag &&
         millis() - waitStart < CONNECT_WAIT_MS) {
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  if (abortFlag) return;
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
