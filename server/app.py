"""DeskMate companion server.

Runs on the LAN (e.g. your MacBook) and provides the ESP32-S3 with:
  POST /transcribe : speech-to-text via faster-whisper (raw WAV body)
  POST /chat       : streaming LLM answer via LM Studio (OpenAI-compatible API)

The device resolves this machine over mDNS/Bonjour (default ``darksaber.local``,
which is typically the Mac's own hostname). A best-effort ``_http._tcp`` service
is also advertised for discovery.
"""
from __future__ import annotations  # allow "X | None" hints on Python 3.9

import json
import socket
import tempfile
import time
import os

import requests
from fastapi import FastAPI, Request
from fastapi.responses import JSONResponse, StreamingResponse
from faster_whisper import WhisperModel
from zeroconf import ServiceInfo, Zeroconf

# ---- Configuration (override via environment) --------------------------------
WHISPER_MODEL = os.environ.get("DESKMATE_WHISPER_MODEL", "base.en")
WHISPER_DEVICE = os.environ.get("DESKMATE_WHISPER_DEVICE", "cpu")
WHISPER_COMPUTE = os.environ.get("DESKMATE_WHISPER_COMPUTE", "int8")
# LM Studio exposes an OpenAI-compatible server (default port 1234). Load a
# model in LM Studio and start its local server first.
LMSTUDIO_URL = os.environ.get("DESKMATE_LMSTUDIO_URL", "http://localhost:1234/v1")
# "model" identifier as shown in LM Studio; many builds accept any string and
# use the currently loaded model.
LMSTUDIO_MODEL = os.environ.get("DESKMATE_LMSTUDIO_MODEL", "huihui-qwythos-9b-claude-mythos-5-1m-abliterated")
SERVER_PORT = int(os.environ.get("DESKMATE_PORT", "8000"))
MDNS_NAME = os.environ.get("DESKMATE_MDNS_NAME", "darksaber")

SYSTEM_PROMPT = (
    "You are DeskMate, a helpful voice assistant shown on a tiny 128x64 OLED. "
    "Answer in plain text, concisely, ideally under 60 words. No markdown."
)

REQUEST_TIMEOUT = 120

app = FastAPI()
_model: WhisperModel | None = None
_zeroconf: Zeroconf | None = None
_service_info: ServiceInfo | None = None


def get_model() -> WhisperModel:
    global _model
    if _model is None:
        print(f"[deskmate] loading whisper model '{WHISPER_MODEL}' "
              f"({WHISPER_DEVICE}/{WHISPER_COMPUTE})...")
        _model = WhisperModel(WHISPER_MODEL, device=WHISPER_DEVICE,
                              compute_type=WHISPER_COMPUTE)
        print("[deskmate] whisper model ready")
    return _model


def local_ip() -> str:
    """Best-effort primary LAN IP."""
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("8.8.8.8", 80))
        return s.getsockname()[0]
    except Exception:
        return "127.0.0.1"
    finally:
        s.close()


@app.on_event("startup")
def _startup() -> None:
    get_model()

    global _zeroconf, _service_info
    ip = local_ip()
    # Best-effort service advertisement. When MDNS_NAME matches this machine's
    # own Bonjour hostname (e.g. darksaber.local), the OS already answers the A
    # record, so a conflict here is harmless and safely ignored.
    try:
        _zeroconf = Zeroconf()
        _service_info = ServiceInfo(
            "_http._tcp.local.",
            f"{MDNS_NAME}-deskmate._http._tcp.local.",
            addresses=[socket.inet_aton(ip)],
            port=SERVER_PORT,
            properties={},
            server=f"{MDNS_NAME}.local.",
        )
        _zeroconf.register_service(_service_info)
        print(f"[deskmate] mDNS service advertised for {MDNS_NAME}.local "
              f"-> {ip}:{SERVER_PORT}")
    except Exception as exc:  # pragma: no cover - environment dependent
        print(f"[deskmate] mDNS advertise skipped ({exc}); relying on OS "
              f"Bonjour for {MDNS_NAME}.local")
    print(f"[deskmate] resolve target: {MDNS_NAME}.local:{SERVER_PORT}")
    print(f"[deskmate] listening — device should reach "
          f"http://{ip}:{SERVER_PORT} (health: /health)", flush=True)


@app.on_event("shutdown")
def _shutdown() -> None:
    if _zeroconf and _service_info:
        _zeroconf.unregister_service(_service_info)
        _zeroconf.close()


@app.get("/health")
def health() -> dict:
    return {"status": "ok", "whisper": WHISPER_MODEL, "llm": LMSTUDIO_MODEL}


@app.post("/transcribe")
async def transcribe(request: Request):
    """Accept a raw WAV body (16 kHz / 16-bit / mono) and return the text."""
    client = request.client.host if request.client else "?"
    audio = await request.body()
    print(f"[deskmate] /transcribe from {client}: {len(audio)} bytes", flush=True)
    if not audio:
        return JSONResponse({"error": "empty body"}, status_code=400)

    with tempfile.NamedTemporaryFile(suffix=".wav", delete=False) as f:
        f.write(audio)
        path = f.name
    try:
        t0 = time.time()
        segments, _ = get_model().transcribe(path, beam_size=1, language="en")
        text = "".join(seg.text for seg in segments).strip()
        print(f"[deskmate] transcript ({time.time() - t0:.1f}s): {text!r}",
              flush=True)
    except Exception as exc:
        print(f"[deskmate] transcribe error: {exc}", flush=True)
        return JSONResponse({"error": str(exc)}, status_code=500)
    finally:
        os.unlink(path)

    return {"text": text}


@app.post("/chat")
async def chat(request: Request):
    """Stream the LLM answer as plain text chunks.

    Proxies LM Studio's OpenAI-compatible /chat/completions SSE stream, emitting
    just the delta content so the ESP32 can append raw bytes to the screen.
    """
    client = request.client.host if request.client else "?"
    payload = await request.json()
    prompt = (payload or {}).get("prompt", "").strip()
    print(f"[deskmate] /chat from {client}: {prompt!r}", flush=True)
    if not prompt:
        return JSONResponse({"error": "missing prompt"}, status_code=400)

    def token_stream():
        req = {
            "model": LMSTUDIO_MODEL,
            "messages": [
                {"role": "system", "content": SYSTEM_PROMPT},
                {"role": "user", "content": prompt},
            ],
            "stream": True,
        }
        collected = []
        try:
            with requests.post(f"{LMSTUDIO_URL}/chat/completions", json=req,
                               stream=True, timeout=REQUEST_TIMEOUT) as r:
                r.raise_for_status()
                for line in r.iter_lines(decode_unicode=True):
                    if not line or not line.startswith("data:"):
                        continue
                    data = line[len("data:"):].strip()
                    if data == "[DONE]":
                        break
                    try:
                        obj = json.loads(data)
                    except json.JSONDecodeError:
                        continue
                    delta = obj.get("choices", [{}])[0].get("delta", {})
                    chunk = delta.get("content", "")
                    if chunk:
                        collected.append(chunk)
                        yield chunk
        except Exception as exc:
            print(f"[deskmate] chat/LM Studio error: {exc}", flush=True)
            yield f"[error contacting LLM: {exc}]"
        finally:
            print(f"[deskmate] chat reply: {''.join(collected)!r}", flush=True)

    return StreamingResponse(token_stream(), media_type="text/plain")


if __name__ == "__main__":
    import uvicorn
    print(f"[deskmate] starting on 0.0.0.0:{SERVER_PORT} "
          f"(reachable at http://{local_ip()}:{SERVER_PORT})", flush=True)
    uvicorn.run(app, host="0.0.0.0", port=SERVER_PORT)
