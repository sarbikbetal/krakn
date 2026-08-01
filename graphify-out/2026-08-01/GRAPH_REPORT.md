# Graph Report - deskmate  (2026-08-01)

## Corpus Check
- 67 files · ~24,128 words
- Verdict: corpus is large enough that graph structure adds value.

## Summary
- 556 nodes · 948 edges · 26 communities (25 shown, 1 thin omitted)
- Extraction: 91% EXTRACTED · 8% INFERRED · 0% AMBIGUOUS · INFERRED: 79 edges (avg confidence: 0.82)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `ba3520bf`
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
- WeatherPage.cpp
- main.cpp
- ChannelHistogramPage
- WifiScannerPage
- Display.cpp
- Log.{h,cpp}
- SignalWaterfallPage
- OverlapChartPage
- WifiChannelScanner.cpp
- ApListView
- AudioCapture.cpp
- ApInfo
- RockerButtonTask.cpp
- WifiChannelScanner
- Log.cpp

## God Nodes (most connected - your core abstractions)
1. `WifiChannelScanner` - 28 edges
2. `SpectrumPage` - 27 edges
3. `Page` - 26 edges
4. `ChannelHistogramPage` - 24 edges
5. `SignalWaterfallPage` - 23 edges
6. `NavMenu` - 22 edges
7. `ApInfo` - 21 edges
8. `Config` - 20 edges
9. `WeatherData` - 15 edges
10. `ApListView` - 14 edges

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

## Communities (26 total, 1 thin omitted)

### Community 0 - "AppState.cpp"
Cohesion: 0.08
Nodes (35): SemaphoreHandle_t, assistantCopy(), give(), lockAssistant(), sensor(), SensorReading, humidity, tempC (+27 more)

### Community 1 - "server/app.py (FastAPI)"
Cohesion: 0.06
Nodes (49): server/app.py (FastAPI), AssistantPage, AssistantTask.{h,cpp}, AudioCapture.{h,cpp}, Button event queue (B1/B2, Serial-emulated), POST /chat endpoint, ClockPage, FastAPI companion server (server/) (+41 more)

### Community 2 - "Page"
Cohesion: 0.10
Nodes (20): ButtonId, Page, render, ButtonId, EntryMode, U8G2, EntryMode, PageManager (+12 more)

### Community 3 - "ApDetailView"
Cohesion: 0.08
Nodes (24): AssistantState, answer, error, phase, scrollLine, streaming, transcript, AssistantPhase (+16 more)

### Community 4 - "NavMenu"
Cohesion: 0.12
Nodes (28): DrawRow, ButtonId, U8G2, Level, NavMenu, begin, categories_, categoryCount_ (+20 more)

### Community 5 - "Config"
Cohesion: 0.17
Nodes (13): Config, begin, locAuto_, reset, save, setLocationAuto, setLocationManual, setServerHost (+5 more)

### Community 6 - "ClockPage.cpp"
Cohesion: 0.13
Nodes (15): GFXfont, U8G2, drawGfxText(), gfxStrWidth(), ClockPage, onButton, render, showCalendar_ (+7 more)

### Community 7 - "AssistantTask.cpp"
Cohesion: 0.22
Nodes (14): HTTPClient, appendAnswer(), chatStream(), AssistantPhase, String, readChunkedData(), readChunkedLine(), resetState() (+6 more)

### Community 8 - "SpectrumPage"
Cohesion: 0.10
Nodes (27): Mode, ButtonId, U8G2, magnitudeToY(), SpectrumPage, appendVolume, baseline_, baselineFrames_ (+19 more)

### Community 9 - "app.py"
Cohesion: 0.17
Nodes (16): get, on_event, post, Request, chat(), get_model(), health(), local_ip() (+8 more)

### Community 10 - "NetManager.cpp"
Cohesion: 0.09
Nodes (20): IPAddress, begin(), String, localIp(), loop(), onConnected(), reconnect(), resolveServer() (+12 more)

### Community 11 - "WeatherPage.cpp"
Cohesion: 0.15
Nodes (16): adafruitGlyph(), codeToText(), U8G2, drawAdafruitText(), drawBitmap(), drawConditionIcon(), WeatherPage, conditionCode_ (+8 more)

### Community 12 - "main.cpp"
Cohesion: 0.09
Nodes (12): AssistantPage, onButton, onEnter, onExit, render, ButtonId, String, U8G2 (+4 more)

### Community 13 - "ChannelHistogramPage"
Cohesion: 0.14
Nodes (21): ChannelHistogramPage, apDetail_, cursor_, filteredIndices, hasApSelection_, level_, onButton, onEnter (+13 more)

### Community 14 - "WifiScannerPage"
Cohesion: 0.19
Nodes (11): ButtonId, U8G2, WifiScannerPage, apDetail_, detailOpen_, list_, onButton, onEnter (+3 more)

### Community 15 - "Display.cpp"
Cohesion: 0.25
Nodes (5): String, drawHeader(), drawWrappedLines(), wrapText(), vector

### Community 17 - "SignalWaterfallPage"
Cohesion: 0.14
Nodes (20): ButtonId, U8G2, SignalWaterfallPage, hasTracked_, history_, HISTORY_LEN, historyCount_, lastSampleMs_ (+12 more)

### Community 18 - "OverlapChartPage"
Cohesion: 0.28
Nodes (7): U8G2, OverlapChartPage, MAX_OVERLAP_APS, onEnter, onExit, render, scanner_

### Community 19 - "WifiChannelScanner.cpp"
Cohesion: 0.15
Nodes (18): arduino_event_id_t, render, U8G2, ApAuthMechanismName(), ApAuthModeName(), ApCipherName(), ApSecurityName(), classifySecurity() (+10 more)

### Community 20 - "ApListView"
Cohesion: 0.21
Nodes (14): ApListView, APS_PER_PAGE, lastScrollMs_, onButton, render, reset, scrollBssid_, scrollOffset_ (+6 more)

### Community 21 - "AudioCapture.cpp"
Cohesion: 0.27
Nodes (6): convertSample(), frameRms(), readFrame(), record(), streamRead(), writeWavHeader()

### Community 22 - "ApInfo"
Cohesion: 0.12
Nodes (16): ApInfo, authMode, bssid, channel, groupCipher, lastSeenMs, pairwiseCipher, phy11ax (+8 more)

### Community 23 - "RockerButtonTask.cpp"
Cohesion: 0.24
Nodes (10): i2cLock(), i2cUnlock(), uiTask(), buttonName(), ButtonId, pushButton(), readPort(), scanForExpander() (+2 more)

### Community 24 - "WifiChannelScanner"
Cohesion: 0.17
Nodes (9): WifiChannelScanner, apCount_, aps_, lastScanStartMs_, MAX_APS, MAX_CHANNEL, MIN_CHANNEL, scanChannel_ (+1 more)

### Community 25 - "Log.cpp"
Cohesion: 0.43
Nodes (5): err(), info(), vlog(), warn(), va_list

## Ambiguous Edges - Review These
- `ip-api.com auto-geolocation` → `requests>=2.31`  [AMBIGUOUS]
  server/requirements.txt · relation: semantically_similar_to
- `pioarduino fork of platform-espressif32` → `Environment variable configuration (DESKMATE_*)`  [AMBIGUOUS]
  server/README.md · relation: conceptually_related_to

## Knowledge Gaps
- **134 isolated node(s):** `tempC`, `humidity`, `valid`, `ts`, `valid` (+129 more)
  These have ≤1 connection - possible missing edges or undocumented components.
- **1 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **What is the exact relationship between `ip-api.com auto-geolocation` and `requests>=2.31`?**
  _Edge tagged AMBIGUOUS (relation: semantically_similar_to) - confidence is low._
- **What is the exact relationship between `pioarduino fork of platform-espressif32` and `Environment variable configuration (DESKMATE_*)`?**
  _Edge tagged AMBIGUOUS (relation: conceptually_related_to) - confidence is low._
- **Why does `Page` connect `Page` to `NavMenu`, `ClockPage.cpp`, `SpectrumPage`, `NetManager.cpp`, `WeatherPage.cpp`, `main.cpp`, `ChannelHistogramPage`, `WifiScannerPage`, `SignalWaterfallPage`, `OverlapChartPage`?**
  _High betweenness centrality (0.171) - this node is a cross-community bridge._
- **Why does `WifiChannelScanner` connect `WifiChannelScanner` to `main.cpp`, `ChannelHistogramPage`, `WifiScannerPage`, `SignalWaterfallPage`, `OverlapChartPage`, `WifiChannelScanner.cpp`, `ApListView`, `ApInfo`?**
  _High betweenness centrality (0.080) - this node is a cross-community bridge._
- **Why does `ChannelHistogramPage` connect `ChannelHistogramPage` to `WifiChannelScanner`, `Page`, `ApDetailView`, `main.cpp`?**
  _High betweenness centrality (0.071) - this node is a cross-community bridge._
- **What connects `tempC`, `humidity`, `valid` to the rest of the system?**
  _134 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `AppState.cpp` be split into smaller, more focused modules?**
  _Cohesion score 0.08408408408408409 - nodes in this community are weakly interconnected._