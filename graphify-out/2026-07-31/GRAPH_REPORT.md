# Graph Report - deskmate  (2026-07-31)

## Corpus Check
- 49 files · ~13,968 words
- Verdict: corpus is large enough that graph structure adds value.

## Summary
- 312 nodes · 519 edges · 17 communities (16 shown, 1 thin omitted)
- Extraction: 93% EXTRACTED · 7% INFERRED · 0% AMBIGUOUS · INFERRED: 34 edges (avg confidence: 0.85)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `b8076147`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- AppState.h
- server/app.py (FastAPI)
- Page
- AudioCapture.cpp
- main.cpp
- Config
- ClockPage.cpp
- AssistantTask.cpp
- Display.cpp
- app.py
- NetManager.cpp
- AssistantPage.cpp
- RockerButtonTask.cpp
- SpectrumPage.cpp
- AssistantState
- Log.cpp
- Log.{h,cpp}

## God Nodes (most connected - your core abstractions)
1. `Config` - 18 edges
2. `Page` - 14 edges
3. `PageManager` - 12 edges
4. `take()` - 10 edges
5. `give()` - 10 edges
6. `AssistantState` - 10 edges
7. `WeatherData` - 9 edges
8. `SensorReading` - 8 edges
9. `render` - 8 edges
10. `SpectrumPage` - 8 edges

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

## Communities (17 total, 1 thin omitted)

### Community 0 - "AppState.h"
Cohesion: 0.12
Nodes (27): SemaphoreHandle_t, assistantCopy(), give(), lockAssistant(), sensor(), SensorReading, humidity, tempC (+19 more)

### Community 1 - "server/app.py (FastAPI)"
Cohesion: 0.06
Nodes (49): server/app.py (FastAPI), AssistantPage, AssistantTask.{h,cpp}, AudioCapture.{h,cpp}, Button event queue (B1/B2, Serial-emulated), POST /chat endpoint, ClockPage, FastAPI companion server (server/) (+41 more)

### Community 2 - "Page"
Cohesion: 0.09
Nodes (20): ButtonId, Page, name, render, ButtonId, U8G2, PageManager, add (+12 more)

### Community 3 - "AudioCapture.cpp"
Cohesion: 0.15
Nodes (8): convertSample(), frameRms(), readFrame(), record(), streamRead(), writeWavHeader(), publishSpectrum(), task()

### Community 4 - "main.cpp"
Cohesion: 0.11
Nodes (8): String, handleLine(), printHelp(), printStatus(), task(), fetchWeather(), geolocate(), task()

### Community 5 - "Config"
Cohesion: 0.18
Nodes (12): Config, begin, locAuto_, reset, save, setLocationAuto, setLocationManual, setServerHost (+4 more)

### Community 6 - "ClockPage.cpp"
Cohesion: 0.18
Nodes (10): GFXfont, U8G2, drawGfxText(), gfxStrWidth(), ClockPage, render, U8G2, drawGfxBitmap() (+2 more)

### Community 7 - "AssistantTask.cpp"
Cohesion: 0.24
Nodes (14): HTTPClient, appendAnswer(), chatStream(), AssistantPhase, String, readChunkedData(), readChunkedLine(), resetState() (+6 more)

### Community 8 - "Display.cpp"
Cohesion: 0.25
Nodes (5): String, drawHeader(), drawWrappedLines(), wrapText(), vector

### Community 9 - "app.py"
Cohesion: 0.17
Nodes (16): get, on_event, post, Request, chat(), get_model(), health(), local_ip() (+8 more)

### Community 10 - "NetManager.cpp"
Cohesion: 0.22
Nodes (11): IPAddress, begin(), String, localIp(), loop(), onConnected(), reconnect(), resolveServer() (+3 more)

### Community 11 - "AssistantPage.cpp"
Cohesion: 0.22
Nodes (9): AssistantPage, onButton, onEnter, onExit, render, ButtonId, String, U8G2 (+1 more)

### Community 12 - "RockerButtonTask.cpp"
Cohesion: 0.24
Nodes (10): i2cLock(), i2cUnlock(), uiTask(), buttonName(), ButtonId, pushButton(), readPort(), scanForExpander() (+2 more)

### Community 13 - "SpectrumPage.cpp"
Cohesion: 0.22
Nodes (9): ButtonId, U8G2, magnitudeToY(), SpectrumPage, onButton, onEnter, onExit, paused_ (+1 more)

### Community 14 - "AssistantState"
Cohesion: 0.22
Nodes (9): AssistantState, answer, error, phase, scrollLine, streaming, transcript, AssistantPhase (+1 more)

### Community 15 - "Log.cpp"
Cohesion: 0.43
Nodes (5): err(), info(), vlog(), warn(), va_list

## Ambiguous Edges - Review These
- `ip-api.com auto-geolocation` → `requests>=2.31`  [AMBIGUOUS]
  server/requirements.txt · relation: semantically_similar_to
- `pioarduino fork of platform-espressif32` → `Environment variable configuration (DESKMATE_*)`  [AMBIGUOUS]
  server/README.md · relation: conceptually_related_to

## Knowledge Gaps
- **37 isolated node(s):** `tempC`, `humidity`, `valid`, `ts`, `valid` (+32 more)
  These have ≤1 connection - possible missing edges or undocumented components.
- **1 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **What is the exact relationship between `ip-api.com auto-geolocation` and `requests>=2.31`?**
  _Edge tagged AMBIGUOUS (relation: semantically_similar_to) - confidence is low._
- **What is the exact relationship between `pioarduino fork of platform-espressif32` and `Environment variable configuration (DESKMATE_*)`?**
  _Edge tagged AMBIGUOUS (relation: conceptually_related_to) - confidence is low._
- **Why does `Page` connect `Page` to `AssistantPage.cpp`, `SpectrumPage.cpp`, `ClockPage.cpp`?**
  _High betweenness centrality (0.057) - this node is a cross-community bridge._
- **Why does `Config` connect `Config` to `main.cpp`?**
  _High betweenness centrality (0.053) - this node is a cross-community bridge._
- **Why does `AssistantState` connect `AssistantState` to `AppState.h`?**
  _High betweenness centrality (0.042) - this node is a cross-community bridge._
- **What connects `tempC`, `humidity`, `valid` to the rest of the system?**
  _37 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `AppState.h` be split into smaller, more focused modules?**
  _Cohesion score 0.11954022988505747 - nodes in this community are weakly interconnected._