# Krakn

A pocket 2.4 GHz desk assistant and Wi-Fi toolkit on the Seeed XIAO ESP32-S3.
A 128×64 OLED, SHT31, INMP441 mic, and 5D rocker sit on a shared I2C bus; Wi-Fi
comes up on demand so analyzer and capture tools can own the radio.

For architecture details see [PLAN.md](PLAN.md). For the Mac companion server
(speech-to-text + LLM) see [server/README.md](server/README.md). To convert
Brucegotchi `.pcap` loot and crack it with hashcat, see [decrypt.md](decrypt.md).

## Hardware

- Seeed XIAO ESP32-S3 (8 MB PSRAM)
- SH1106 128×64 OLED, SHT31 temp/humidity, INMP441 I2S mic
- PCF8574T I2C expander: 5D rocker + SET/RESET (address auto-detected `0x20`–`0x27`)
- Optional SD card (SPI) for Brucegotchi `/loot/*.pcap`

The ESP32-S3 radio is **2.4 GHz only** (channels 1–14). There is no 5/6 GHz.

## Navigation

**Clock** is home. **Assistant** is permanently pinned on the LEFT/RIGHT ring
(always one press away; it is not in the Nav Menu and cannot be unfavorited).

| Button | Where | Action |
|---|---|---|
| `MIDDLE` | Clock | Open the Nav Menu at the category list. |
| `LEFT` / `RIGHT` | Clock, Assistant, or a favorited tool | Cycle the ring: Clock ↔ Assistant ↔ starred tools. |
| `LEFT` | Tool opened from the menu | Back to the Nav Menu, focused on that tool. |
| `UP` / `DOWN` / `SET` / `RESET` | Most pages | Page-specific (see below). |
| Hold `UP` / `DOWN` / `LEFT` / `RIGHT` | Anywhere | Repeat after a short delay. |

Nav Menu (two levels: categories, then tools):

- `UP` / `DOWN` move the cursor; `MIDDLE` / `RIGHT` drill in or open a tool.
- `LEFT` goes up a level; at the category list it closes the menu back to Clock.
- `SET` favorites the highlighted tool (star); `RESET` unfavorites it.
- Favorites persist in NVS and appear on the Clock LEFT/RIGHT ring.

Bluetooth is a placeholder category with no tools yet.

## Features

### Clock (home)

NTP time and date, SHT31 temperature and humidity. `UP` / `DOWN` toggle this
month’s calendar.

### Assistant (pinned)

No-wake-word voice assistant. Opening the page starts recording; VAD stops at
end of speech. Audio is sent to the companion server for transcription and an
LLM reply, which streams onto a scrollable OLED (`UP` / `DOWN`). Leaving the
page cancels an in-progress capture.

### Weather

Open-Meteo dashboard: day/night-aware WMO icon, condition text, temperature,
high/low, humidity, wind direction, and precipitation probability. Location is
auto (ip-api) or a serial `LOC` override.

### Audio

Three separate tools (pick the view in the menu; `MIDDLE` pauses/resumes):

| Tool | What it shows |
|---|---|
| Spectrum 8 kHz | Live FFT of the INMP441, 0–8 kHz. |
| Spectrum 16 kHz | Live FFT, 0–16 kHz. |
| Time series volume | Volume history with current dBFS and a loudness gauge. |

In FFT modes, `SET` samples about two seconds of ambient sound and replaces the
baseline (`CAL` while sampling); `RESET` clears that baseline.

### Wifi

All of these park STA Wi-Fi so they can hop or lock the 2.4 GHz radio.

**Scanner** — live AP list (RSSI-sorted). `RESET` pauses scanning, `SET` resumes.
`SET` on an AP opens detail; from there an attack menu:

- **Deauth Flood** — continuous deauth/disassoc against that BSSID.
- **Brucegotchi** — handshake capture locked to that AP (same loot path as the
  hopping Brucegotchi tool).
- **Station Scan** — promiscuous client discovery; `SET` on a STA offers
  **Deauth client** or **Capture HS** (unicast deauth + locked capture).

**Overlap Chart** — bell curves of RSSI vs channel for the strongest nearby APs,
showing ~20 MHz 802.11 b/g/n bleed across channels 1–14.

**Channel Histogram** — bar per channel by on-channel AP count. `LEFT` / `RIGHT`
move the cursor; `MIDDLE` drills into that channel’s AP list, then AP detail.

**Channel Congestion** — glanceable histogram where each AP also contributes to
neighbor channels, weighted by RSSI (adjacent-channel bleed).

**Signal Waterfall** — pick an AP, then a 60-second scrolling RSSI history.

**Pulse Monitor** — promiscuous packet-rate waveform while hopping 1–14.
Deauth/disassoc frames are counted separately and raise an on-screen alert.
`MIDDLE` pauses/resumes.

**Brucegotchi** — hopping handshake hunter (beacon scoring, deauth bursts,
EAPOL/PMKID). `MIDDLE` toggles attack vs passive; `SET` stops and exfils;
`RESET` starts a new session.

- SD present: pcaps written to `/loot/<SSID>-<BSSID>.pcap`.
- No SD: pcaps stay in PSRAM; after stop, loot is served over HTTP (saved STA
  Wi-Fi if configured, otherwise SoftAP `DeskMate` / `loot1234`) with a QR to
  the download page. System → WiFi Hotspot serves the same files.

Use deauth and handshake capture only on networks you own or have permission
to test.

### System

**OTA Update** — holds Wi-Fi up so `pio run -e deskmate_ota -t upload` can
reach `deskmate.local`. Leaving the page releases the radio.

**WiFi Hotspot** — SoftAP + loot HTTP server for PSRAM captures and SD `/loot`.
`RESET` clears resident PSRAM loot.

## Build & flash

```bash
# USB (wired) upload
~/.platformio/penv/bin/pio run -e seeed_xiao_esp32s3 -t upload

# Wireless (OTA): open System → OTA Update on the device first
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
- Wi-Fi is idle by default. Weather/NTP/OTA/loot acquire it when needed; the
  analyzer and capture tools park STA so they can hop channels.
