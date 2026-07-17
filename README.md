# DeskMate

A three-page desk assistant on the Seeed XIAO ESP32-S3:

1. **Clock** — time/date (NTP) + SHT31 temperature & humidity
2. **Weather** — internet weather via Open-Meteo
3. **Assistant** — no-wake-word voice assistant (records on page open, transcribes,
   and streams an LLM answer to a scrollable OLED)

For architecture details see [PLAN.md](PLAN.md). For the Mac companion server
(speech-to-text + LLM) see [server/README.md](server/README.md).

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
| `B1` | — | Emulates button 1: advance to the next page (wraps around). |
| `B2` | — | Emulates button 2: context action on the active page (on the Assistant page, scrolls the answer). |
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
B1
B2
```

### Notes

- `WIFI` takes exactly two space-separated tokens; SSIDs or passwords containing
  spaces are not supported via this command.
- After `WIFI`, watch the log for `WiFi connected: <ip>` and, once resolved,
  `Server '<host>.local' -> <ip>`.
- The Assistant page starts listening as soon as you navigate to it (via `B1`);
  leaving the page cancels any in-progress capture.
- Buttons are not wired yet — `B1`/`B2` over serial exercise the exact same event
  path that physical GPIO buttons will use later.
