# DeskMate — ESP32-S3 Desk Assistant

## Overview
A FreeRTOS-based multi-page desk device on the Seeed XIAO ESP32-S3:
1. Clock/date + SHT31 temperature & humidity
2. Internet weather via Open-Meteo (no API key): compact day/night-aware WMO condition icon, current temperature, high/low arrows, humidity, wind speed/direction, and nonzero precipitation probability
3. Live microphone analyzer with 0–8 kHz FFT, 0–16 kHz FFT, and auto-scaled dB volume-history modes with current dBFS and a loudness gauge
4. No-wake-word voice assistant backed by a local Mac-hosted server (faster-whisper STT + Ollama LLM), with streamed responses on a scrollable OLED

Configurable and debuggable over Serial. Wireless OTA firmware updates.

## Confirmed decisions
- STT + LLM: local, on the user's M4 MacBook — faster-whisper (STT) + LM Studio (LLM, OpenAI-compatible API), wrapped in one FastAPI companion server (`server/`).
- ESP32 discovers the Mac server via mDNS; default hostname `darksaber.local:8000` is baked in at build time (`-DDESKMATE_SERVER_HOST` in `platformio.ini`) and overridable via the serial `SERVER` command.
- Weather: Open-Meteo (no key). Location defaults to auto-geolocation via `ip-api.com`, overridable via serial.
- Buttons: 5D rocker + set/reset wired to a PCF8574T I2C IO expander (shared I2C bus, auto-detected in `0x20-0x27`). `LEFT`/`RIGHT` = change page (wraps); on the Clock page `UP`/`DOWN` toggles the current-month calendar, elsewhere they scroll within a page or cycle Spectrum's three modes; `MIDDLE` pauses/resumes the Spectrum page; in Spectrum FFT modes, `SET` samples about two seconds of ambient sound to capture/replace a statistical baseline and `RESET` removes it. Polled + debounced in `RockerButtonTask`, which pushes `ButtonId` onto the same event queue.
- Config (WiFi, location, server host, VAD threshold): entered via Serial, persisted to NVS (`Preferences`). BLE/phone provisioning deferred.
- OTA updates via `ArduinoOTA` so firmware can be flashed over WiFi.
- LLM responses streamed end-to-end: LM Studio SSE tokens -> FastAPI plain-text chunked stream -> ESP32 reads incrementally via `HTTPClient::getStream()`, appending + auto-scrolling as tokens arrive.
- Latest firmware: `platformio.ini` uses the community `pioarduino` fork of platform-espressif32 (stable release = Arduino-ESP32 core 3.x / ESP-IDF 5.x), because official PlatformIO does not support core 3.x. Audio uses the new `driver/i2s_std.h`. All libs pinned to latest.
- Spectrum analysis uses `kosme/arduinoFFT` with 256 samples at 32 kHz (128 display bins from 0 to 16 kHz), covering the INMP441's approximately 15 kHz response range.

## Hardware
- Board: `seeed_xiao_esp32s3`, `BOARD_HAS_PSRAM`.
- Mic (INMP441): `D8`=WS/LRCLK, `D9`=SD/DOUT (mic->ESP32), `D10`=SCK/BCLK.
- I2C shared bus (`D4`=SDA / `D5`=SCL): SHT31 (0x44), SH110x OLED (0x3C), PCF8574T IO expander (auto-detected `0x20-0x27`) driving the 5D rocker + set/reset button.

## Firmware modules (`src/`)
- `main.cpp` — create FreeRTOS tasks/queues, pin to cores, init Config/Network/OTA.
- `Config.{h,cpp}` — `Preferences`/NVS wrapper (namespace `deskmate`).
- `Log.{h,cpp}` — `Log::info/warn/err` to Serial (standing debug channel).
- `SerialConsole.{h,cpp}` — line commands: `WIFI <ssid> <pass>`, `LOC <lat> <lon>` / `LOC AUTO`, `SERVER <host>`, `STATUS`, `RESET`, `HELP`.
- `RockerButtonTask.{h,cpp}` — polls the PCF8574T button expander, debounces, pushes `ButtonId` onto the button queue.
- `NetManager.{h,cpp}` (namespace `Net`) — WiFi connect/retry, mDNS, NTP, resolve companion server. Named `Net`/`NetManager` to avoid clashing with the Arduino core 3.x global `Network`/`NetworkManager`.
- `OtaManager.{h,cpp}` — `ArduinoOTA` wrapper; `[env:deskmate_ota]` uses `espota`.
- `Display.{h,cpp}` — owns U8g2 (SH1106/SH1107 128x64 I2C) + generic word-wrap/scroll helpers.
- `Page.h` — abstract page interface (`name/onEnter/onExit/onButton/render`).
- `PageManager.{h,cpp}` — ordered `Page*` registry; LEFT/RIGHT change page, everything else -> page context action.
- `SensorTask.{h,cpp}` — poll SHT31 ~2s, share latest reading (mutex).
- `WeatherTask.{h,cpp}` — ip-api.com geolocation fallback + Open-Meteo periodic current/daily fetch with caching (temperature, day/night, humidity, wind speed/direction, high/low, precipitation probability).
- `AudioCapture.{h,cpp}` — `driver/i2s_std.h` RX (D8/D9/D10), PSRAM buffers, RMS VAD endpointing, and exclusive raw PCM streaming for the spectrum analyzer.
- `AssistantTask.{h,cpp}` — listen -> transcribe -> display -> streaming chat -> auto-scroll.
- `SpectrumTask.{h,cpp}` — captures raw 256-sample microphone frames, runs `arduinoFFT`, and publishes normalized magnitudes plus unfiltered dBFS volume. `SpectrumPage` applies a user-calibrated mean-plus-variation baseline only in FFT modes.
- Pages: `ClockPage`, `WeatherPage`, `SpectrumPage`, `AssistantPage`.

## Companion server (`server/`)
- `app.py` — FastAPI:
  - `POST /transcribe` (raw WAV body) -> faster-whisper -> `{"text": ...}`
  - `POST /chat` (`{"prompt": ...}`) -> streaming `text/plain` proxy over LM Studio's OpenAI-compatible `/v1/chat/completions` (`stream:true`), parsing SSE deltas and yielding raw token text.
  - best-effort zeroconf `_http._tcp` advertisement; host resolution normally via the Mac's own Bonjour name `darksaber.local`.
- `requirements.txt`, `README.md`.

## NVS keys (namespace `deskmate`)
`wifi_ssid`, `wifi_pass`, `loc_mode` (auto|manual), `loc_lat`, `loc_lon`, `server_host` (default from `DESKMATE_SERVER_HOST` build flag = `darksaber`), `vad_thresh`.
