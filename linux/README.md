# linux/ — Owned by B (UNO Q Linux)

Human detection, fixed lanes, UDP terminal, Bridge RPC client, event log, light web UI.

## Setup (on UNO Q Debian)

```bash
cd linux
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
cp .env.example .env   # set ESP_IP
```

## Run

```bash
# Main pipeline (UDP 5005 → detect → WARN 5006 + Bridge)
python main.py

# Fake WARN without AI (integration with A)
python -m tools.send_fake_warn RED

# Web UI (events + latest frame) — run alongside main in another shell,
# or import SHARED from a process supervisor later
python web/app.py
```

## Detector

| `DETECTOR` | Behavior |
|------------|----------|
| `stub` (default) | Fake box in RED band — good for demo fallback |
| `mobilenet_ssd` | OpenCV DNN; needs files under `models/` |

## Protocol

See [docs/PROTOCOL.md](../docs/PROTOCOL.md).
