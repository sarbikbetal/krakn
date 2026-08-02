# Graph Report - deskmate  (2026-08-02)

## Corpus Check
- 95 files · ~161,307 words
- Verdict: corpus is large enough that graph structure adds value.

## Summary
- 870 nodes · 1497 edges · 36 communities (35 shown, 1 thin omitted)
- Extraction: 90% EXTRACTED · 10% INFERRED · 0% AMBIGUOUS · INFERRED: 143 edges (avg confidence: 0.81)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `db6e8e6b`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- AppState.h
- server/app.py (FastAPI)
- PageManager
- PwnagotchiPage
- HandshakeSniffer
- Config
- ClockPage.cpp
- AssistantTask.cpp
- SpectrumPage
- app.py
- NetManager.cpp
- PcapStore
- ChannelHistogramPage
- ApDetailView
- AssistantPage.cpp
- Log.{h,cpp}
- SignalWaterfallPage
- PacketPulsePage
- NavMenu
- WifiChannelScanner
- StationSniffer
- WifiScannerPage
- NavMenu.cpp
- Display.h
- DeauthFlood
- Category
- SerialConsole.cpp
- LootServer.cpp
- ChannelCongestionPage
- OverlapChartPage
- Page
- drawFace
- OtaPage.cpp

## God Nodes (most connected - your core abstractions)
1. `WifiScannerPage` - 52 edges
2. `HandshakeSniffer` - 47 edges
3. `PwnagotchiPage` - 33 edges
4. `Page` - 30 edges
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

## Communities (36 total, 1 thin omitted)

### Community 0 - "AppState.h"
Cohesion: 0.06
Nodes (43): SemaphoreHandle_t, assistantCopy(), AssistantState, answer, error, phase, scrollLine, streaming (+35 more)

### Community 1 - "server/app.py (FastAPI)"
Cohesion: 0.06
Nodes (49): server/app.py (FastAPI), AssistantPage, AssistantTask.{h,cpp}, AudioCapture.{h,cpp}, Button event queue (B1/B2, Serial-emulated), POST /chat endpoint, ClockPage, FastAPI companion server (server/) (+41 more)

### Community 2 - "PageManager"
Cohesion: 0.18
Nodes (14): ButtonId, EntryMode, U8G2, EntryMode, PageManager, active_, begin, cycleFavorite (+6 more)

### Community 3 - "PwnagotchiPage"
Cohesion: 0.08
Nodes (37): String, U8G2, draw(), ButtonId, Mood, U8G2, Backend, HandshakeSniffer (+29 more)

### Community 4 - "HandshakeSniffer"
Cohesion: 0.05
Nodes (55): EapolMsg, classifyEapol(), Backend, Target, wifi_promiscuous_pkt_type_t, dataHeaderLen(), eapolM1HasPmkid(), frameMentionsBssid() (+47 more)

### Community 5 - "Config"
Cohesion: 0.10
Nodes (19): convertSample(), frameRms(), readFrame(), record(), streamRead(), writeWavHeader(), Config, begin (+11 more)

### Community 6 - "ClockPage.cpp"
Cohesion: 0.07
Nodes (31): GFXfont, U8G2, drawGfxText(), gfxStrWidth(), ClockPage, onButton, render, showCalendar_ (+23 more)

### Community 7 - "AssistantTask.cpp"
Cohesion: 0.12
Nodes (18): HTTPClient, appendAnswer(), chatStream(), AssistantPhase, String, NetHold, readChunkedData(), readChunkedLine() (+10 more)

### Community 8 - "SpectrumPage"
Cohesion: 0.10
Nodes (27): Mode, ButtonId, U8G2, magnitudeToY(), SpectrumPage, appendVolume, baseline_, baselineFrames_ (+19 more)

### Community 9 - "app.py"
Cohesion: 0.17
Nodes (16): get, on_event, post, Request, chat(), get_model(), health(), local_ip() (+8 more)

### Community 10 - "NetManager.cpp"
Cohesion: 0.08
Nodes (22): IPAddress, err(), info(), vlog(), warn(), String, disconnectNow(), localIp() (+14 more)

### Community 11 - "PcapStore"
Cohesion: 0.06
Nodes (35): File, Backend, String, Backend, String, PcapGlobalHeader, magic, network (+27 more)

### Community 13 - "ChannelHistogramPage"
Cohesion: 0.14
Nodes (21): ChannelHistogramPage, apDetail_, cursor_, filteredIndices, hasApSelection_, level_, onButton, onEnter (+13 more)

### Community 14 - "ApDetailView"
Cohesion: 0.11
Nodes (21): ApDetailView, lastScrollMs_, LINE_COUNT, MAX_LINES, onButton, render, reset, scrollBssid_ (+13 more)

### Community 15 - "AssistantPage.cpp"
Cohesion: 0.22
Nodes (9): AssistantPage, onButton, onEnter, onExit, render, ButtonId, String, U8G2 (+1 more)

### Community 17 - "SignalWaterfallPage"
Cohesion: 0.13
Nodes (21): String, ButtonId, U8G2, SignalWaterfallPage, hasTracked_, history_, HISTORY_LEN, historyCount_ (+13 more)

### Community 18 - "PacketPulsePage"
Cohesion: 0.09
Nodes (27): ButtonId, U8G2, wifi_promiscuous_pkt_type_t, onPromiscuousPacket(), PacketPulsePage, ALERT_HOLD_MS, channel_, CHANNEL_HOLD_MS (+19 more)

### Community 19 - "NavMenu"
Cohesion: 0.18
Nodes (12): Level, NavMenu, categories_, categoryCount_, categoryCursor_, favoritesMask_, flatIndexOf, level_ (+4 more)

### Community 20 - "WifiChannelScanner"
Cohesion: 0.05
Nodes (52): arduino_event_id_t, ApListView, APS_PER_PAGE, lastScrollMs_, onButton, render, reset, scrollBssid_ (+44 more)

### Community 21 - "StationSniffer"
Cohesion: 0.12
Nodes (18): Client, wifi_promiscuous_pkt_type_t, isBroadcastOrZero(), macEq(), onStaFrame(), pushSta(), StaRingEntry, mac (+10 more)

### Community 22 - "WifiScannerPage"
Cohesion: 0.08
Nodes (46): ButtonId, U8G2, Backend, HandshakeSniffer, String, WifiScannerPage, apDetail_, attackAp_ (+38 more)

### Community 23 - "NavMenu.cpp"
Cohesion: 0.32
Nodes (11): DrawRow, ButtonId, U8G2, favoriteCount, favoritePage, flatIndex, handleButton, isFavoriteFlat (+3 more)

### Community 24 - "Display.h"
Cohesion: 0.12
Nodes (15): i2cLock(), i2cUnlock(), String, drawHeader(), drawWrappedLines(), flush(), wrapText(), buttonName() (+7 more)

### Community 25 - "DeauthFlood"
Cohesion: 0.18
Nodes (11): esp_err_t, DeauthFlood, begin, bssid_, end, lastTxMs_, sendBurst, tick (+3 more)

### Community 26 - "Category"
Cohesion: 0.22
Nodes (8): begin, Category, name, toolCount, tools, Tool, name, page

### Community 27 - "SerialConsole.cpp"
Cohesion: 0.29
Nodes (6): name, String, handleLine(), printHelp(), printStatus(), task()

### Community 28 - "LootServer.cpp"
Cohesion: 0.20
Nodes (8): begin(), Backend, HandshakeSniffer, String, end(), handleIndex(), HandshakeSniffer, htmlEscape()

### Community 31 - "ChannelCongestionPage"
Cohesion: 0.29
Nodes (7): ChannelCongestionPage, onEnter, onExit, render, scanner_, computeChannelScores(), U8G2

### Community 32 - "OverlapChartPage"
Cohesion: 0.27
Nodes (7): U8G2, OverlapChartPage, MAX_OVERLAP_APS, onEnter, onExit, render, scanner_

### Community 33 - "Page"
Cohesion: 0.22
Nodes (3): ButtonId, Page, render

### Community 34 - "drawFace"
Cohesion: 0.50
Nodes (6): blinking(), Mood, U8G2, drawEye(), drawFace(), drawMouth()

### Community 35 - "OtaPage.cpp"
Cohesion: 0.36
Nodes (5): U8G2, OtaPage, onEnter, onExit, render

## Ambiguous Edges - Review These
- `ip-api.com auto-geolocation` → `requests>=2.31`  [AMBIGUOUS]
  server/requirements.txt · relation: semantically_similar_to
- `pioarduino fork of platform-espressif32` → `Environment variable configuration (DESKMATE_*)`  [AMBIGUOUS]
  server/README.md · relation: conceptually_related_to

## Knowledge Gaps
- **227 isolated node(s):** `tempC`, `humidity`, `valid`, `ts`, `valid` (+222 more)
  These have ≤1 connection - possible missing edges or undocumented components.
- **1 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **What is the exact relationship between `ip-api.com auto-geolocation` and `requests>=2.31`?**
  _Edge tagged AMBIGUOUS (relation: semantically_similar_to) - confidence is low._
- **What is the exact relationship between `pioarduino fork of platform-espressif32` and `Environment variable configuration (DESKMATE_*)`?**
  _Edge tagged AMBIGUOUS (relation: conceptually_related_to) - confidence is low._
- **Why does `Page` connect `Page` to `OverlapChartPage`, `PageManager`, `OtaPage.cpp`, `PwnagotchiPage`, `ClockPage.cpp`, `SpectrumPage`, `main.cpp`, `ChannelHistogramPage`, `AssistantPage.cpp`, `SignalWaterfallPage`, `PacketPulsePage`, `NavMenu`, `WifiScannerPage`, `NavMenu.cpp`, `Category`, `SerialConsole.cpp`, `ChannelCongestionPage`?**
  _High betweenness centrality (0.168) - this node is a cross-community bridge._
- **Why does `WifiScannerPage` connect `WifiScannerPage` to `Page`, `main.cpp`, `ApDetailView`, `WifiChannelScanner`, `StationSniffer`, `DeauthFlood`?**
  _High betweenness centrality (0.129) - this node is a cross-community bridge._
- **Why does `HandshakeSniffer` connect `HandshakeSniffer` to `main.cpp`?**
  _High betweenness centrality (0.065) - this node is a cross-community bridge._
- **What connects `tempC`, `humidity`, `valid` to the rest of the system?**
  _227 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `AppState.h` be split into smaller, more focused modules?**
  _Cohesion score 0.061224489795918366 - nodes in this community are weakly interconnected._