# DeskMate

A four-page desk assistant on the Seeed XIAO ESP32-S3:

1. **Clock** — time/date (NTP) + SHT31 temperature & humidity
2. **Weather** — compact Open-Meteo dashboard with day/night-aware WMO condition icon, Picopixel labels, temperature, high/low arrows, humidity, wind direction, and nonzero precipitation probability
3. **Spectrum** — live INMP441 analyzer with 0–8 kHz, 0–16 kHz, and volume-history modes; volume shows current dBFS and a loudness gauge
4. **Assistant** — no-wake-word voice assistant (records on page open, transcribes,
   and streams an LLM answer to a scrollable OLED)

For architecture details see [PLAN.md](PLAN.md). For the Mac companion server
(speech-to-text + LLM) see [server/README.md](server/README.md). To convert
Brucegotchi `.pcap` loot and crack it with hashcat, see [decrypt.md](decrypt.md).

## Build & flash

```bash
# USB (wired) upload
~/.platformio/penv/bin/pio run -e seeed_xiao_esp32s3 -t upload

# Wireless (OTA) once the device is running and on WiFi
~/.platformio/penv/bin/pio run -e deskmate_ota -t upload
```

## Serial console

Connect at **115200 baud** (`pio device monitor`, or any serial terminal).
Commands are case-insensitive, one per line. Send `HELP` at any time to print
the list on-device. All configuration is saved to NVS and survives reboots.

| Command | Arguments | Description |
|---|---|---|
| `WIFI` | `<ssid> <password>` | Save WiFi credentials and immediately (re)connect. |
| `LOC` | `<lat> <lon>` | Set a manual location for the weather page. |
| `LOC` | `AUTO` | Auto-geolocate via ip-api.com (default). |
| `SERVER` | `<hostname>` | Set the companion server mDNS hostname (without `.local`). Default is baked in at build time (`darksaber`). |
| `VAD` | `<n>` | Set the microphone VAD RMS threshold (end-of-speech sensitivity). Lower = more sensitive. Default `600`. |
| `STATUS` | — | Print WiFi state, IP, time-sync status, resolved server URL, current page, latest sensor reading, and saved config. |
| `RESET` | — | Wipe all saved configuration back to defaults. |
| `HELP` | — | Print the command list. |

### Examples

```text
WIFI MyNetwork sup3rs3cret
LOC AUTO
LOC 12.9716 77.5946
SERVER darksaber
VAD 450
STATUS
```

### Notes

- `WIFI` takes exactly two space-separated tokens; SSIDs or passwords containing
  spaces are not supported via this command.
- After `WIFI`, watch the log for `WiFi connected: <ip>` and, once resolved,
  `Server '<host>.local' -> <ip>`.
- The Assistant page starts listening as soon as you navigate to it; leaving
  the page cancels any in-progress capture.

## Buttons

A 5D rocker + set/reset button (7 lines) is wired to a PCF8574T I2C IO
expander on the shared I2C bus. `RockerButtonTask` auto-detects the
expander's address (`0x20`-`0x27`), polls + debounces it, and pushes button
events onto the same queue physical GPIO buttons would use.

| Button | Action |
|---|---|
| `LEFT` / `RIGHT` | Change page (wraps around). |
| `UP` / `DOWN` | On the Clock page, toggle this month's calendar; scroll within text pages; on the Spectrum page, cycle 0–8 kHz FFT, 0–16 kHz FFT, and volume-history modes. |
| `MIDDLE` | Pause or resume the live Spectrum page graph. |
| `SET` | In Spectrum FFT modes, sample about two seconds of ambient sound and replace the baseline; `CAL` is shown while sampling. |
| `RESET` | In Spectrum FFT modes, remove the captured baseline. |
