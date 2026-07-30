#include "AudioCapture.h"
#include <driver/i2s_std.h>
#include "Config.h"
#include "Log.h"

namespace {
// 32 kHz gives a 16 kHz Nyquist limit, covering the INMP441's ~15 kHz
// advertised upper response while also serving the assistant WAV recorder.
constexpr int SAMPLE_RATE = 32000;
constexpr int FRAME_DURATION_MS = 20;
constexpr int FRAME_SAMPLES = SAMPLE_RATE * FRAME_DURATION_MS / 1000;
constexpr int MAX_SECONDS = 15;
constexpr int MAX_PCM_SAMPLES = SAMPLE_RATE * MAX_SECONDS;
// Trailing silence that marks end-of-speech once talking has begun: 2000 ms.
constexpr int SILENCE_FRAMES_END = 2000 / FRAME_DURATION_MS;
constexpr int GAIN_SHIFT = 14;                 // int32(24-bit) -> int16, w/ gain

// INMP441 wiring on XIAO ESP32-S3.
constexpr gpio_num_t PIN_WS = (gpio_num_t)D8;    // LRCLK / word select
constexpr gpio_num_t PIN_DIN = (gpio_num_t)D9;   // SD (mic -> ESP32)
constexpr gpio_num_t PIN_BCLK = (gpio_num_t)D10; // SCK / bit clock

i2s_chan_handle_t rxChan = nullptr;
int16_t *pcm = nullptr;         // PSRAM PCM buffer
uint8_t *wavBuf = nullptr;      // PSRAM WAV buffer (44 header + PCM)
int32_t frameBuf[FRAME_SAMPLES];
volatile bool cancelFlag = false;
SemaphoreHandle_t audioMtx = nullptr;  // serializes record() and streaming

int16_t convertSample(int32_t sample) {
  sample >>= GAIN_SHIFT;
  if (sample > 32767) sample = 32767;
  if (sample < -32768) sample = -32768;
  return (int16_t)sample;
}

uint32_t frameRms(int n) {
  uint64_t sumSq = 0;
  for (int i = 0; i < n; i++) {
    int32_t s = convertSample(frameBuf[i]);
    frameBuf[i] = s;  // stash converted 16-bit sample back for copy-out
    sumSq += (int64_t)s * s;
  }
  return (uint32_t)sqrt((double)sumSq / n);
}

void writeWavHeader(uint8_t *b, uint32_t pcmBytes) {
  uint32_t chunkSize = 36 + pcmBytes;
  uint32_t byteRate = SAMPLE_RATE * 2;  // mono, 16-bit
  memcpy(b, "RIFF", 4);
  memcpy(b + 4, &chunkSize, 4);
  memcpy(b + 8, "WAVE", 4);
  memcpy(b + 12, "fmt ", 4);
  uint32_t sub1 = 16;
  memcpy(b + 16, &sub1, 4);
  uint16_t fmt = 1, ch = 1, bits = 16, blockAlign = 2;
  memcpy(b + 20, &fmt, 2);
  memcpy(b + 22, &ch, 2);
  uint32_t sr = SAMPLE_RATE;
  memcpy(b + 24, &sr, 4);
  memcpy(b + 28, &byteRate, 4);
  memcpy(b + 32, &blockAlign, 2);
  memcpy(b + 34, &bits, 2);
  memcpy(b + 36, "data", 4);
  memcpy(b + 40, &pcmBytes, 4);
}

bool readFrame(int *outSamples) {
  size_t bytesRead = 0;
  esp_err_t err = i2s_channel_read(rxChan, frameBuf, sizeof(frameBuf),
                                   &bytesRead, pdMS_TO_TICKS(200));
  if (err != ESP_OK) return false;
  *outSamples = bytesRead / sizeof(int32_t);
  return *outSamples > 0;
}
}  // namespace

namespace AudioCapture {

bool begin() {
  pcm = (int16_t *)ps_malloc(MAX_PCM_SAMPLES * sizeof(int16_t));
  wavBuf = (uint8_t *)ps_malloc(44 + MAX_PCM_SAMPLES * sizeof(int16_t));
  audioMtx = xSemaphoreCreateMutex();
  if (!pcm || !wavBuf || !audioMtx) {
    Log::err("AudioCapture: PSRAM alloc failed");
    return false;
  }

  i2s_chan_config_t chanCfg =
      I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  if (i2s_new_channel(&chanCfg, nullptr, &rxChan) != ESP_OK) {
    Log::err("AudioCapture: i2s_new_channel failed");
    return false;
  }

  i2s_std_config_t stdCfg = {
      .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
      .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT,
                                                      I2S_SLOT_MODE_MONO),
      .gpio_cfg =
          {
              .mclk = I2S_GPIO_UNUSED,
              .bclk = PIN_BCLK,
              .ws = PIN_WS,
              .dout = I2S_GPIO_UNUSED,
              .din = PIN_DIN,
              .invert_flags =
                  {
                      .mclk_inv = false,
                      .bclk_inv = false,
                      .ws_inv = false,
                  },
          },
  };
  // INMP441 with L/R tied low drives the left slot.
  stdCfg.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;

  if (i2s_channel_init_std_mode(rxChan, &stdCfg) != ESP_OK) {
    Log::err("AudioCapture: init_std_mode failed");
    return false;
  }
  Log::info("AudioCapture ready (I2S ws=D8 din=D9 bclk=D10 @ %d Hz)",
            SAMPLE_RATE);
  return true;
}

void cancel() { cancelFlag = true; }

bool record(const uint8_t **wav, size_t *wavLen, uint32_t initialTimeoutMs) {
  if (!rxChan || !pcm || !wavBuf) return false;
  xSemaphoreTake(audioMtx, portMAX_DELAY);
  cancelFlag = false;

  if (i2s_channel_enable(rxChan) != ESP_OK) {
    Log::err("AudioCapture: enable failed");
    xSemaphoreGive(audioMtx);
    return false;
  }

  uint16_t threshold = g_config.vadThreshold();
  int pcmCount = 0;
  bool speechStarted = false;
  int silenceFrames = 0;
  uint32_t startMs = millis();

  // Discard the first couple of frames (DC settle / driver warm-up).
  int warm = 0;
  int n = 0;
  while (warm < 3 && readFrame(&n)) warm++;

  bool ok = false;
  while (!cancelFlag) {
    if (!readFrame(&n)) break;
    uint32_t rms = frameRms(n);  // also converts frameBuf to int16 in place
    bool voiced = rms > threshold;

    if (!speechStarted) {
      if (voiced) {
        speechStarted = true;
        Log::info("VAD: speech detected (rms=%u)", rms);
      } else if (millis() - startMs > initialTimeoutMs) {
        Log::warn("VAD: no speech within %u ms", initialTimeoutMs);
        break;
      }
    }

    if (speechStarted) {
      // Append converted samples (clamped to buffer capacity).
      for (int i = 0; i < n && pcmCount < MAX_PCM_SAMPLES; i++) {
        pcm[pcmCount++] = (int16_t)frameBuf[i];
      }
      silenceFrames = voiced ? 0 : silenceFrames + 1;

      if (silenceFrames >= SILENCE_FRAMES_END) {
        Log::info("VAD: end of speech (%d samples)", pcmCount);
        ok = pcmCount > SAMPLE_RATE / 4;  // require >250ms of audio
        break;
      }
      if (pcmCount >= MAX_PCM_SAMPLES) {
        Log::warn("VAD: max duration reached");
        ok = true;
        break;
      }
    }
  }

  i2s_channel_disable(rxChan);

  if (cancelFlag) {
    Log::info("AudioCapture: cancelled");
    xSemaphoreGive(audioMtx);
    return false;
  }
  if (!ok) {
    xSemaphoreGive(audioMtx);
    return false;
  }

  uint32_t pcmBytes = pcmCount * sizeof(int16_t);
  writeWavHeader(wavBuf, pcmBytes);
  memcpy(wavBuf + 44, pcm, pcmBytes);
  *wav = wavBuf;
  *wavLen = 44 + pcmBytes;
  xSemaphoreGive(audioMtx);
  return true;
}

bool streamBegin() {
  if (!rxChan || !audioMtx) return false;
  xSemaphoreTake(audioMtx, portMAX_DELAY);
  if (i2s_channel_enable(rxChan) == ESP_OK) return true;

  Log::err("AudioCapture: stream enable failed");
  xSemaphoreGive(audioMtx);
  return false;
}

bool streamRead(int16_t *out, int sampleCount) {
  if (!rxChan || !out || sampleCount <= 0 || sampleCount > FRAME_SAMPLES) {
    return false;
  }

  size_t bytesRead = 0;
  esp_err_t err = i2s_channel_read(rxChan, frameBuf,
                                   sampleCount * sizeof(frameBuf[0]),
                                   &bytesRead, pdMS_TO_TICKS(200));
  int samplesRead = bytesRead / sizeof(frameBuf[0]);
  if (err != ESP_OK || samplesRead != sampleCount) return false;

  for (int i = 0; i < sampleCount; i++) out[i] = convertSample(frameBuf[i]);
  return true;
}

void streamEnd() {
  if (!rxChan || !audioMtx) return;
  i2s_channel_disable(rxChan);
  xSemaphoreGive(audioMtx);
}

}  // namespace AudioCapture
