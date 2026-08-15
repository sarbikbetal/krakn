# Graph Report - deskmate  (2026-08-02)

## Corpus Check
- 105 files · ~177,238 words
- Verdict: corpus is large enough that graph structure adds value.

## Summary
- 912 nodes · 1575 edges · 45 communities (44 shown, 1 thin omitted)
- Extraction: 90% EXTRACTED · 10% INFERRED · 0% AMBIGUOUS · INFERRED: 152 edges (avg confidence: 0.81)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `5f72c6a0`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- AppState.cpp
- server/app.py (FastAPI)
- Page
- PwnagotchiPage
- HandshakeSniffer
- Config
- ClockPage.cpp
- AssistantTask.cpp
- SpectrumPage
- app.py
- NetManager.cpp
- PcapStore
- LootServer.cpp
- ChannelHistogramPage
- Display.cpp
- AssistantPage.cpp
- Log.{h,cpp}
- SignalWaterfallPage
- PacketPulsePage
- WifiChannelScanner.cpp
- ApListView
- StationSniffer
- WifiScannerPage
- ApInfo
- Display.h
- HandshakeSniffer.cpp
- WifiChannelScanner
- Config.h
- HotspotPage.cpp
- String
- AudioCapture.cpp
- ChannelCongestionPage
- NetManager.h
- WeatherTask.cpp
- Log.cpp
- drawFace
- note
- OtaPage.cpp
- beginTargeted
- RingEntry
- draw

## God Nodes (most connected - your core abstractions)
1. `WifiScannerPage` - 59 edges
2. `HandshakeSniffer` - 51 edges
3. `PwnagotchiPage` - 32 edges
4. `Page` - 31 edges
5. `WifiChannelScanner` - 30 edges
6. `SpectrumPage` - 27 edges
7. `PacketPulsePage` - 25 edges
8. `ApInfo` - 24 edges
9. `ChannelHistogramPage` - 24 edges
10. `SignalWaterfallPage` - 23 edges

## Surprising Connections (you probably didn't know these)
- `requests>=2.31` --semantically_similar_to--> `ip-api.com auto-geolocation`  [AMBIGUOUS] [semantically similar]
  server/requirements.txt → PLAN.md
- `Environment variable configuration (DESKMATE_*)` --conceptually_related_to--> `pioarduino fork of platform-espressif32`  [AMBIGUOUS]
  server/README.md → PLAN.md
- `fastapi>=0.115,<1.0` --shares_data_with--> `server/app.py (FastAPI)`  [INFERRED]
  server/requirements.txt → PLAN.md
- `uvicorn>=0.30` --shares_data_with--> `server/app.py (FastAPI)`  [INFERRED]
  server/requirements.txt → PLAN.md
- `faster-whisper>=1.0` --shares_data_with--> `POST /transcribe endpoint`  [INFERRED]
  server/requirements.txt → PLAN.md

## Import Cycles
- None detected.

## Hyperedges (group relationships)
- **Local voice-assistant AI pipeline (STT + LLM + streaming)** — plan_faster_whisper, plan_lm_studio, plan_streaming_llm_pipeline, plan_companion_server, plan_assistanttask_module [INFERRED 0.85]
- **Firmware pages implementing the Page interface** — plan_page_interface, plan_clockpage, plan_weatherpage, plan_assistantpage, plan_pagemanager_module [INFERRED 0.85]
- **Server discovery & configuration flow (mDNS + serial + NVS)** — plan_mdns_discovery, plan_netmanager_module, plan_serialconsole_module, plan_config_module, plan_nvs_keys [INFERRED 0.85]

## Communities (45 total, 1 thin omitted)

### Community 0 - "AppState.cpp"
Cohesion: 0.06
Nodes (45): SemaphoreHandle_t, assistantCopy(), give(), i2cLock(), i2cUnlock(), lockAssistant(), sensor(), SensorReading (+37 more)

### Community 1 - "server/app.py (FastAPI)"
Cohesion: 0.06
Nodes (49): server/app.py (FastAPI), AssistantPage, AssistantTask.{h,cpp}, AudioCapture.{h,cpp}, Button event queue (B1/B2, Serial-emulated), POST /chat endpoint, ClockPage, FastAPI companion server (server/) (+41 more)

### Community 2 - "Page"
Cohesion: 0.06
Nodes (48): DrawRow, ButtonId, U8G2, Level, NavMenu, begin, categories_, categoryCount_ (+40 more)

### Community 3 - "PwnagotchiPage"
Cohesion: 0.10
Nodes (33): ButtonId, Mood, U8G2, Backend, HandshakeSniffer, Phase, String, PwnagotchiPage (+25 more)

### Community 4 - "HandshakeSniffer"
Cohesion: 0.06
Nodes (20): Backend, Phase, Target, HandshakeSniffer, activeTarget_, backend_, channel_, deauthsSentTotal_ (+12 more)

### Community 5 - "Config"
Cohesion: 0.17
Nodes (13): Config, begin, locAuto_, reset, save, setLocationAuto, setLocationManual, setServerHost (+5 more)

### Community 6 - "ClockPage.cpp"
Cohesion: 0.07
Nodes (31): GFXfont, U8G2, drawGfxText(), gfxStrWidth(), ClockPage, onButton, render, showCalendar_ (+23 more)

### Community 7 - "AssistantTask.cpp"
Cohesion: 0.20
Nodes (15): HTTPClient, appendAnswer(), chatStream(), AssistantPhase, String, NetHold, readChunkedData(), readChunkedLine() (+7 more)

### Community 8 - "SpectrumPage"
Cohesion: 0.10
Nodes (27): Mode, ButtonId, U8G2, magnitudeToY(), SpectrumPage, appendVolume, baseline_, baselineFrames_ (+19 more)

### Community 9 - "app.py"
Cohesion: 0.17
Nodes (16): get, on_event, post, Request, chat(), get_model(), health(), local_ip() (+8 more)

### Community 10 - "NetManager.cpp"
Cohesion: 0.15
Nodes (14): IPAddress, String, disconnectNow(), localIp(), loop(), onConnected(), parkRadio(), reconnect() (+6 more)

### Community 11 - "PcapStore"
Cohesion: 0.06
Nodes (35): File, Backend, String, Backend, String, PcapGlobalHeader, magic, network (+27 more)

### Community 12 - "LootServer.cpp"
Cohesion: 0.20
Nodes (8): begin(), Backend, HandshakeSniffer, String, end(), handleIndex(), HandshakeSniffer, htmlEscape()

### Community 13 - "ChannelHistogramPage"
Cohesion: 0.14
Nodes (21): ChannelHistogramPage, apDetail_, cursor_, filteredIndices, hasApSelection_, level_, onButton, onEnter (+13 more)

### Community 14 - "Display.cpp"
Cohesion: 0.27
Nodes (5): String, drawHeader(), drawWrappedLines(), wrapText(), vector

### Community 15 - "AssistantPage.cpp"
Cohesion: 0.22
Nodes (9): AssistantPage, onButton, onEnter, onExit, render, ButtonId, String, U8G2 (+1 more)

### Community 17 - "SignalWaterfallPage"
Cohesion: 0.14
Nodes (20): ButtonId, U8G2, SignalWaterfallPage, hasTracked_, history_, HISTORY_LEN, historyCount_, lastSampleMs_ (+12 more)

### Community 18 - "PacketPulsePage"
Cohesion: 0.09
Nodes (27): ButtonId, U8G2, wifi_promiscuous_pkt_type_t, onPromiscuousPacket(), PacketPulsePage, ALERT_HOLD_MS, channel_, CHANNEL_HOLD_MS (+19 more)

### Community 19 - "WifiChannelScanner.cpp"
Cohesion: 0.15
Nodes (18): arduino_event_id_t, render, U8G2, ApAuthMechanismName(), ApAuthModeName(), ApCipherName(), ApSecurityName(), classifySecurity() (+10 more)

### Community 20 - "ApListView"
Cohesion: 0.21
Nodes (14): ApListView, APS_PER_PAGE, lastScrollMs_, onButton, render, reset, scrollBssid_, scrollOffset_ (+6 more)

### Community 21 - "StationSniffer"
Cohesion: 0.11
Nodes (22): Client, wifi_promiscuous_pkt_type_t, Client, isBroadcastOrZero(), isUnicastStaMac(), macEq(), onStaFrame(), pushSta() (+14 more)

### Community 22 - "WifiScannerPage"
Cohesion: 0.07
Nodes (53): ButtonId, U8G2, Backend, HandshakeSniffer, String, WifiScannerPage, apDetail_, attackAp_ (+45 more)

### Community 23 - "ApInfo"
Cohesion: 0.12
Nodes (16): ApInfo, authMode, bssid, channel, groupCipher, lastSeenMs, pairwiseCipher, phy11ax (+8 more)

### Community 24 - "Display.h"
Cohesion: 0.24
Nodes (7): U8G2, OverlapChartPage, MAX_OVERLAP_APS, onEnter, onExit, render, scanner_

### Community 25 - "HandshakeSniffer.cpp"
Cohesion: 0.24
Nodes (14): EapolMsg, classifyEapol(), wifi_promiscuous_pkt_type_t, dataHeaderLen(), eapolM1HasPmkid(), frameMentionsBssid(), drainQueue, findOrAddTarget (+6 more)

### Community 26 - "WifiChannelScanner"
Cohesion: 0.17
Nodes (9): WifiChannelScanner, apCount_, aps_, lastScanStartMs_, MAX_APS, MAX_CHANNEL, MIN_CHANNEL, scanChannel_ (+1 more)

### Community 27 - "Config.h"
Cohesion: 0.29
Nodes (6): name, String, handleLine(), printHelp(), printStatus(), task()

### Community 28 - "HotspotPage.cpp"
Cohesion: 0.21
Nodes (9): ButtonId, U8G2, String, HotspotPage, ipStr_, onButton, onEnter, onExit (+1 more)

### Community 31 - "String"
Cohesion: 0.05
Nodes (36): esp_err_t, AssistantState, answer, error, phase, scrollLine, streaming, transcript (+28 more)

### Community 32 - "AudioCapture.cpp"
Cohesion: 0.14
Nodes (9): convertSample(), frameRms(), readFrame(), record(), streamRead(), writeWavHeader(), publishSpectrum(), sampleRms() (+1 more)

### Community 34 - "ChannelCongestionPage"
Cohesion: 0.29
Nodes (7): ChannelCongestionPage, onEnter, onExit, render, scanner_, computeChannelScores(), U8G2

### Community 35 - "NetManager.h"
Cohesion: 0.25
Nodes (4): String, U8G2, ip(), renderReady()

### Community 36 - "WeatherTask.cpp"
Cohesion: 0.47
Nodes (3): fetchWeather(), geolocate(), task()

### Community 37 - "Log.cpp"
Cohesion: 0.43
Nodes (5): err(), info(), vlog(), warn(), va_list

### Community 38 - "drawFace"
Cohesion: 0.50
Nodes (6): blinking(), Mood, U8G2, drawEye(), drawFace(), drawMouth()

### Community 39 - "note"
Cohesion: 0.32
Nodes (8): Target, hop, note, persistFrame, pickTarget, sendDeauth, setDeauthEnabled, tick

### Community 40 - "OtaPage.cpp"
Cohesion: 0.36
Nodes (5): U8G2, OtaPage, onEnter, onExit, render

### Community 41 - "beginTargeted"
Cohesion: 0.43
Nodes (7): Backend, begin, beginTargeted, clearDeauthDest, clearTargets, end, setDeauthDest

### Community 42 - "RingEntry"
Cohesion: 0.29
Nodes (7): RingEntry, channel, data, isEapol, isRealBeacon, len, rssi

### Community 44 - "draw"
Cohesion: 0.40
Nodes (3): String, U8G2, draw()

## Ambiguous Edges - Review These
- `ip-api.com auto-geolocation` → `requests>=2.31`  [AMBIGUOUS]
  server/requirements.txt · relation: semantically_similar_to
- `pioarduino fork of platform-espressif32` → `Environment variable configuration (DESKMATE_*)`  [AMBIGUOUS]
  server/README.md · relation: conceptually_related_to

## Knowledge Gaps
- **232 isolated node(s):** `tempC`, `humidity`, `valid`, `ts`, `valid` (+227 more)
  These have ≤1 connection - possible missing edges or undocumented components.
- **1 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **What is the exact relationship between `ip-api.com auto-geolocation` and `requests>=2.31`?**
  _Edge tagged AMBIGUOUS (relation: semantically_similar_to) - confidence is low._
- **What is the exact relationship between `pioarduino fork of platform-espressif32` and `Environment variable configuration (DESKMATE_*)`?**
  _Edge tagged AMBIGUOUS (relation: conceptually_related_to) - confidence is low._
- **Why does `Page` connect `Page` to `main.cpp`, `ChannelCongestionPage`, `PwnagotchiPage`, `ClockPage.cpp`, `SpectrumPage`, `OtaPage.cpp`, `ChannelHistogramPage`, `AssistantPage.cpp`, `SignalWaterfallPage`, `PacketPulsePage`, `WifiScannerPage`, `Display.h`, `Config.h`, `HotspotPage.cpp`?**
  _High betweenness centrality (0.166) - this node is a cross-community bridge._
- **Why does `WifiScannerPage` connect `WifiScannerPage` to `main.cpp`, `Page`, `ApListView`, `StationSniffer`, `ApInfo`, `WifiChannelScanner`, `String`?**
  _High betweenness centrality (0.136) - this node is a cross-community bridge._
- **Why does `HandshakeSniffer` connect `HandshakeSniffer` to `main.cpp`, `note`, `HandshakeSniffer.cpp`, `beginTargeted`?**
  _High betweenness centrality (0.067) - this node is a cross-community bridge._
- **What connects `tempC`, `humidity`, `valid` to the rest of the system?**
  _232 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `AppState.cpp` be split into smaller, more focused modules?**
  _Cohesion score 0.06285714285714286 - nodes in this community are weakly interconnected._