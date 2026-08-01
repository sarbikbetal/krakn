# Graph Report - deskmate  (2026-08-01)

## Corpus Check
- 75 files · ~139,678 words
- Verdict: corpus is large enough that graph structure adds value.

## Summary
- 608 nodes · 1028 edges · 27 communities (26 shown, 1 thin omitted)
- Extraction: 92% EXTRACTED · 8% INFERRED · 0% AMBIGUOUS · INFERRED: 80 edges (avg confidence: 0.82)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `84ac528b`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- AppState.cpp
- server/app.py (FastAPI)
- Page
- ApDetailView
- NavMenu
- Config
- ClockPage.cpp
- AssistantTask.cpp
- SpectrumPage
- app.py
- NetManager.cpp
- AssistantState
- main.cpp
- ChannelHistogramPage
- WifiScannerPage
- Display.cpp
- Log.{h,cpp}
- SignalWaterfallPage
- PacketPulsePage
- WifiChannelScanner.cpp
- WifiChannelScanner
- AudioCapture.cpp
- ApInfo
- RockerButtonTask.cpp
- render
- OverlapChartPage
- String

## God Nodes (most connected - your core abstractions)
1. `WifiChannelScanner` - 30 edges
2. `Page` - 29 edges
3. `SpectrumPage` - 27 edges
4. `ChannelHistogramPage` - 24 edges
5. `SignalWaterfallPage` - 23 edges
6. `NavMenu` - 22 edges
7. `PacketPulsePage` - 22 edges
8. `ApInfo` - 21 edges
9. `Config` - 20 edges
10. `WeatherData` - 15 edges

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

## Communities (27 total, 1 thin omitted)

### Community 0 - "AppState.cpp"
Cohesion: 0.08
Nodes (35): SemaphoreHandle_t, assistantCopy(), give(), lockAssistant(), sensor(), SensorReading, humidity, tempC (+27 more)

### Community 1 - "server/app.py (FastAPI)"
Cohesion: 0.06
Nodes (49): server/app.py (FastAPI), AssistantPage, AssistantTask.{h,cpp}, AudioCapture.{h,cpp}, Button event queue (B1/B2, Serial-emulated), POST /chat endpoint, ClockPage, FastAPI companion server (server/) (+41 more)

### Community 2 - "Page"
Cohesion: 0.08
Nodes (24): ButtonId, Page, render, ButtonId, EntryMode, U8G2, EntryMode, PageManager (+16 more)

### Community 3 - "ApDetailView"
Cohesion: 0.22
Nodes (9): ApDetailView, lastScrollMs_, LINE_COUNT, MAX_LINES, onButton, scrollBssid_, scrollLine_, scrollOffset_ (+1 more)

### Community 4 - "NavMenu"
Cohesion: 0.12
Nodes (28): DrawRow, ButtonId, U8G2, Level, NavMenu, begin, categories_, categoryCount_ (+20 more)

### Community 5 - "Config"
Cohesion: 0.17
Nodes (13): Config, begin, locAuto_, reset, save, setLocationAuto, setLocationManual, setServerHost (+5 more)

### Community 6 - "ClockPage.cpp"
Cohesion: 0.09
Nodes (27): GFXfont, U8G2, drawGfxText(), gfxStrWidth(), ClockPage, onButton, render, showCalendar_ (+19 more)

### Community 7 - "AssistantTask.cpp"
Cohesion: 0.19
Nodes (15): HTTPClient, appendAnswer(), chatStream(), AssistantPhase, String, NetHold, readChunkedData(), readChunkedLine() (+7 more)

### Community 8 - "SpectrumPage"
Cohesion: 0.10
Nodes (27): Mode, ButtonId, U8G2, magnitudeToY(), SpectrumPage, appendVolume, baseline_, baselineFrames_ (+19 more)

### Community 9 - "app.py"
Cohesion: 0.17
Nodes (16): get, on_event, post, Request, chat(), get_model(), health(), local_ip() (+8 more)

### Community 10 - "NetManager.cpp"
Cohesion: 0.10
Nodes (18): IPAddress, err(), info(), vlog(), warn(), String, disconnectNow(), localIp() (+10 more)

### Community 11 - "AssistantState"
Cohesion: 0.25
Nodes (8): AssistantState, answer, error, phase, scrollLine, streaming, transcript, AssistantPhase

### Community 12 - "main.cpp"
Cohesion: 0.11
Nodes (3): publishSpectrum(), sampleRms(), task()

### Community 13 - "ChannelHistogramPage"
Cohesion: 0.14
Nodes (21): ChannelHistogramPage, apDetail_, cursor_, filteredIndices, hasApSelection_, level_, onButton, onEnter (+13 more)

### Community 14 - "WifiScannerPage"
Cohesion: 0.19
Nodes (11): ButtonId, U8G2, WifiScannerPage, apDetail_, detailOpen_, list_, onButton, onEnter (+3 more)

### Community 15 - "Display.cpp"
Cohesion: 0.12
Nodes (14): String, drawHeader(), drawWrappedLines(), wrapText(), AssistantPage, onButton, onEnter, onExit (+6 more)

### Community 17 - "SignalWaterfallPage"
Cohesion: 0.14
Nodes (20): ButtonId, U8G2, SignalWaterfallPage, hasTracked_, history_, HISTORY_LEN, historyCount_, lastSampleMs_ (+12 more)

### Community 18 - "PacketPulsePage"
Cohesion: 0.09
Nodes (24): ButtonId, U8G2, onPromiscuousPacket(), PacketPulsePage, ALERT_HOLD_MS, channel_, CHANNEL_HOLD_MS, deauthAt_ (+16 more)

### Community 19 - "WifiChannelScanner.cpp"
Cohesion: 0.20
Nodes (13): arduino_event_id_t, ApSecurityName(), classifySecurity(), ApSecurity, onWifiScanEvent(), toApInfo(), begin, end (+5 more)

### Community 20 - "WifiChannelScanner"
Cohesion: 0.08
Nodes (30): ApListView, APS_PER_PAGE, lastScrollMs_, onButton, render, reset, scrollBssid_, scrollOffset_ (+22 more)

### Community 21 - "AudioCapture.cpp"
Cohesion: 0.08
Nodes (20): convertSample(), frameRms(), readFrame(), record(), streamRead(), writeWavHeader(), name, U8G2 (+12 more)

### Community 22 - "ApInfo"
Cohesion: 0.12
Nodes (16): ApInfo, authMode, bssid, channel, groupCipher, lastSeenMs, pairwiseCipher, phy11ax (+8 more)

### Community 23 - "RockerButtonTask.cpp"
Cohesion: 0.24
Nodes (10): i2cLock(), i2cUnlock(), uiTask(), buttonName(), ButtonId, pushButton(), readPort(), scanForExpander() (+2 more)

### Community 24 - "render"
Cohesion: 0.40
Nodes (5): render, U8G2, ApAuthMechanismName(), ApAuthModeName(), ApCipherName()

### Community 25 - "OverlapChartPage"
Cohesion: 0.28
Nodes (7): U8G2, OverlapChartPage, MAX_OVERLAP_APS, onEnter, onExit, render, scanner_

### Community 26 - "String"
Cohesion: 0.25
Nodes (7): String, reset, String, OuiEntry, oui, vendor, vendorForBssid()

## Ambiguous Edges - Review These
- `ip-api.com auto-geolocation` → `requests>=2.31`  [AMBIGUOUS]
  server/requirements.txt · relation: semantically_similar_to
- `pioarduino fork of platform-espressif32` → `Environment variable configuration (DESKMATE_*)`  [AMBIGUOUS]
  server/README.md · relation: conceptually_related_to

## Knowledge Gaps
- **149 isolated node(s):** `tempC`, `humidity`, `valid`, `ts`, `valid` (+144 more)
  These have ≤1 connection - possible missing edges or undocumented components.
- **1 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **What is the exact relationship between `ip-api.com auto-geolocation` and `requests>=2.31`?**
  _Edge tagged AMBIGUOUS (relation: semantically_similar_to) - confidence is low._
- **What is the exact relationship between `pioarduino fork of platform-espressif32` and `Environment variable configuration (DESKMATE_*)`?**
  _Edge tagged AMBIGUOUS (relation: conceptually_related_to) - confidence is low._
- **Why does `Page` connect `Page` to `NavMenu`, `ClockPage.cpp`, `SpectrumPage`, `main.cpp`, `ChannelHistogramPage`, `WifiScannerPage`, `Display.cpp`, `SignalWaterfallPage`, `PacketPulsePage`, `WifiChannelScanner`, `AudioCapture.cpp`, `OverlapChartPage`?**
  _High betweenness centrality (0.201) - this node is a cross-community bridge._
- **Why does `WifiChannelScanner` connect `WifiChannelScanner` to `main.cpp`, `ChannelHistogramPage`, `WifiScannerPage`, `SignalWaterfallPage`, `WifiChannelScanner.cpp`, `ApInfo`, `OverlapChartPage`?**
  _High betweenness centrality (0.081) - this node is a cross-community bridge._
- **Why does `ChannelHistogramPage` connect `ChannelHistogramPage` to `Page`, `ApDetailView`, `WifiChannelScanner`, `main.cpp`?**
  _High betweenness centrality (0.066) - this node is a cross-community bridge._
- **What connects `tempC`, `humidity`, `valid` to the rest of the system?**
  _149 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `AppState.cpp` be split into smaller, more focused modules?**
  _Cohesion score 0.08408408408408409 - nodes in this community are weakly interconnected._