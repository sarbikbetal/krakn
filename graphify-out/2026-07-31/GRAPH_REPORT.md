# Graph Report - deskmate  (2026-07-31)

## Corpus Check
- 52 files · ~18,400 words
- Verdict: corpus is large enough that graph structure adds value.

## Summary
- 417 nodes · 685 edges · 22 communities (21 shown, 1 thin omitted)
- Extraction: 93% EXTRACTED · 7% INFERRED · 0% AMBIGUOUS · INFERRED: 49 edges (avg confidence: 0.84)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `abc87e8d`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- AppState.cpp
- server/app.py (FastAPI)
- Page
- AudioCapture.cpp
- WifiScannerPage
- Config
- ClockPage.cpp
- AssistantTask.cpp
- toApInfo
- app.py
- NetManager.cpp
- WeatherPage.cpp
- ApInfo
- SpectrumPage
- WifiScannerPage.cpp
- Log.cpp
- Log.{h,cpp}
- Display.cpp
- main.cpp
- OuiEntry
- AssistantState
- render

## God Nodes (most connected - your core abstractions)
1. `WifiScannerPage` - 31 edges
2. `SpectrumPage` - 26 edges
3. `Config` - 18 edges
4. `WeatherData` - 15 edges
5. `Page` - 15 edges
6. `ApInfo` - 15 edges
7. `PageManager` - 12 edges
8. `take()` - 10 edges
9. `give()` - 10 edges
10. `AssistantState` - 10 edges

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

## Communities (22 total, 1 thin omitted)

### Community 0 - "AppState.cpp"
Cohesion: 0.08
Nodes (35): SemaphoreHandle_t, assistantCopy(), give(), lockAssistant(), sensor(), SensorReading, humidity, tempC (+27 more)

### Community 1 - "server/app.py (FastAPI)"
Cohesion: 0.06
Nodes (49): server/app.py (FastAPI), AssistantPage, AssistantTask.{h,cpp}, AudioCapture.{h,cpp}, Button event queue (B1/B2, Serial-emulated), POST /chat endpoint, ClockPage, FastAPI companion server (server/) (+41 more)

### Community 2 - "Page"
Cohesion: 0.11
Nodes (16): ButtonId, Page, name, render, ButtonId, U8G2, PageManager, add (+8 more)

### Community 3 - "AudioCapture.cpp"
Cohesion: 0.14
Nodes (9): convertSample(), frameRms(), readFrame(), record(), streamRead(), writeWavHeader(), publishSpectrum(), sampleRms() (+1 more)

### Community 4 - "WifiScannerPage"
Cohesion: 0.10
Nodes (19): WifiScannerPage, apCount_, aps_, APS_PER_PAGE, DETAIL_LINE_COUNT, DETAIL_MAX_LINES, detailOpen_, detailScrollLine_ (+11 more)

### Community 5 - "Config"
Cohesion: 0.18
Nodes (12): Config, begin, locAuto_, reset, save, setLocationAuto, setLocationManual, setServerHost (+4 more)

### Community 6 - "ClockPage.cpp"
Cohesion: 0.13
Nodes (15): GFXfont, U8G2, drawGfxText(), gfxStrWidth(), ClockPage, onButton, render, showCalendar_ (+7 more)

### Community 7 - "AssistantTask.cpp"
Cohesion: 0.24
Nodes (14): HTTPClient, appendAnswer(), chatStream(), AssistantPhase, String, readChunkedData(), readChunkedLine(), resetState() (+6 more)

### Community 8 - "toApInfo"
Cohesion: 0.29
Nodes (7): classifySecurity(), ApSecurity, securityName(), toApInfo(), driveScanCycle, wifi_ap_record_t, wifi_auth_mode_t

### Community 9 - "app.py"
Cohesion: 0.17
Nodes (16): get, on_event, post, Request, chat(), get_model(), health(), local_ip() (+8 more)

### Community 10 - "NetManager.cpp"
Cohesion: 0.22
Nodes (11): IPAddress, begin(), String, localIp(), loop(), onConnected(), reconnect(), resolveServer() (+3 more)

### Community 11 - "WeatherPage.cpp"
Cohesion: 0.15
Nodes (16): adafruitGlyph(), codeToText(), U8G2, drawAdafruitText(), drawBitmap(), drawConditionIcon(), WeatherPage, conditionCode_ (+8 more)

### Community 12 - "ApInfo"
Cohesion: 0.17
Nodes (12): ApInfo, bssid, channel, lastSeenMs, phy11b, phy11g, phy11n, rssi (+4 more)

### Community 13 - "SpectrumPage"
Cohesion: 0.11
Nodes (27): Mode, ButtonId, U8G2, magnitudeToY(), SpectrumPage, appendVolume, baseline_, baselineFrames_ (+19 more)

### Community 14 - "WifiScannerPage.cpp"
Cohesion: 0.27
Nodes (10): arduino_event_id_t, ButtonId, onWifiScanEvent(), findByBssid, mergeResult, onButton, onEnter, onExit (+2 more)

### Community 15 - "Log.cpp"
Cohesion: 0.43
Nodes (5): err(), info(), vlog(), warn(), va_list

### Community 17 - "Display.cpp"
Cohesion: 0.12
Nodes (14): String, drawHeader(), drawWrappedLines(), wrapText(), AssistantPage, onButton, onEnter, onExit (+6 more)

### Community 18 - "main.cpp"
Cohesion: 0.07
Nodes (18): i2cLock(), i2cUnlock(), uiTask(), buttonName(), ButtonId, pushButton(), readPort(), scanForExpander() (+10 more)

### Community 19 - "OuiEntry"
Cohesion: 0.67
Nodes (3): OuiEntry, oui, vendor

### Community 20 - "AssistantState"
Cohesion: 0.22
Nodes (9): AssistantState, answer, error, phase, scrollLine, streaming, transcript, AssistantPhase (+1 more)

### Community 21 - "render"
Cohesion: 0.50
Nodes (5): String, U8G2, drawStatusBar(), vendorForBssid(), render

## Ambiguous Edges - Review These
- `ip-api.com auto-geolocation` → `requests>=2.31`  [AMBIGUOUS]
  server/requirements.txt · relation: semantically_similar_to
- `pioarduino fork of platform-espressif32` → `Environment variable configuration (DESKMATE_*)`  [AMBIGUOUS]
  server/README.md · relation: conceptually_related_to

## Knowledge Gaps
- **94 isolated node(s):** `tempC`, `humidity`, `valid`, `ts`, `valid` (+89 more)
  These have ≤1 connection - possible missing edges or undocumented components.
- **1 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **What is the exact relationship between `ip-api.com auto-geolocation` and `requests>=2.31`?**
  _Edge tagged AMBIGUOUS (relation: semantically_similar_to) - confidence is low._
- **What is the exact relationship between `pioarduino fork of platform-espressif32` and `Environment variable configuration (DESKMATE_*)`?**
  _Edge tagged AMBIGUOUS (relation: conceptually_related_to) - confidence is low._
- **Why does `WifiScannerPage` connect `WifiScannerPage` to `Page`, `toApInfo`, `ApInfo`, `WifiScannerPage.cpp`, `main.cpp`, `render`?**
  _High betweenness centrality (0.102) - this node is a cross-community bridge._
- **Why does `Page` connect `Page` to `WifiScannerPage`, `ClockPage.cpp`, `WeatherPage.cpp`, `SpectrumPage`, `Display.cpp`, `main.cpp`?**
  _High betweenness centrality (0.102) - this node is a cross-community bridge._
- **Why does `SpectrumPage` connect `SpectrumPage` to `main.cpp`, `Page`?**
  _High betweenness centrality (0.073) - this node is a cross-community bridge._
- **What connects `tempC`, `humidity`, `valid` to the rest of the system?**
  _94 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `AppState.cpp` be split into smaller, more focused modules?**
  _Cohesion score 0.08408408408408409 - nodes in this community are weakly interconnected._