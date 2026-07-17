# DeskMate companion server

Local speech-to-text (faster-whisper) + LLM (LM Studio), exposed to the ESP32-S3
over your LAN. The device resolves this machine over mDNS/Bonjour as
`darksaber.local` (typically the Mac's own hostname).

## Prerequisites

1. **LM Studio** — install from https://lmstudio.ai, download/load a chat model,
   then start its local server (Developer tab -> Start Server). It exposes an
   OpenAI-compatible API on `http://localhost:1234/v1` by default.

2. **Python 3.10+** and the dependencies:
   ```bash
   cd server
   python3 -m venv .venv
   source .venv/bin/activate
   pip install -r requirements.txt
   ```

## Run

```bash
python app.py
```

This binds `0.0.0.0` (all interfaces) so the ESP32 can reach it over the LAN,
and prints the exact URL the device should hit. Equivalent explicit form:

```bash
uvicorn app:app --host 0.0.0.0 --port 8000
```

> Do NOT use the default `uvicorn app:app` without `--host 0.0.0.0` — that binds
> only to `127.0.0.1` and the device will get connection refused (`HTTP -1`).

On first launch it downloads the faster-whisper model (`base.en` by default).

### macOS firewall

If the device still can't connect, allow incoming connections: System Settings ->
Network -> Firewall. Either turn it off on your trusted LAN, or allow the Python
interpreter. Verify from another machine/phone on the same network:

```bash
curl http://<your-mac-ip>:8000/health
```

## Endpoints

- `POST /transcribe` — raw WAV body (16 kHz / 16-bit / mono) -> `{"text": "..."}`
- `POST /chat` — `{"prompt": "..."}` -> streamed `text/plain` answer tokens
- `GET /health` — sanity check

## Configuration (environment variables)

| Variable                   | Default                     | Purpose                     |
|----------------------------|-----------------------------|-----------------------------|
| `DESKMATE_WHISPER_MODEL`   | `base.en`                   | faster-whisper model size   |
| `DESKMATE_WHISPER_DEVICE`  | `cpu`                       | `cpu` (CTranslate2 int8)    |
| `DESKMATE_WHISPER_COMPUTE` | `int8`                      | compute type                |
| `DESKMATE_LMSTUDIO_URL`    | `http://localhost:1234/v1`  | LM Studio OpenAI base URL   |
| `DESKMATE_LMSTUDIO_MODEL`  | `local-model`               | model id (any string; uses loaded model) |
| `DESKMATE_PORT`            | `8000`                      | HTTP port                   |
| `DESKMATE_MDNS_NAME`       | `darksaber`                 | mDNS hostname (`.local`)    |

The device's default server hostname is baked in at build time via
`-DDESKMATE_SERVER_HOST=\"darksaber\"` in `platformio.ini`. Change it at runtime
with the `SERVER <hostname>` serial command, or rebuild with a different flag.
