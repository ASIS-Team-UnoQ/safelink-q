# linux/ — Owned by B (UNO Q Linux)

Human detection, fixed lanes, UDP terminal, Bridge RPC client, event log, light web UI.

## Setup

```bash
cd linux
python3 -m venv .venv
source .venv/bin/activate          # Windows: .\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
cp .env.example .env               # Windows: copy .env.example .env
```

Edit `.env` as needed. For **offline PC** dry-run set:

```env
ESP_IP=127.0.0.1
DETECTOR=stub
BRIDGE_ENABLED=0
WEB_HOST=127.0.0.1
```

## Dry-run (no hardware) — under 5 minutes

Simulates Person A’s node on localhost so you can exercise the full terminal path without ESP or panel parts.

### PowerShell

```powershell
cd linux
python -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
copy .env.example .env
# edit .env: ESP_IP=127.0.0.1, DETECTOR=stub, BRIDGE_ENABLED=0, WEB_HOST=127.0.0.1

# Terminal A — fake node (hb + JPEG on 5005, listens WARN on 5006)
python -m tools.sim_node

# Terminal B — terminal pipeline + embedded web UI
python main.py
# expect log: warn → RED
# browser: http://127.0.0.1:8080

# Terminal C — manual WARN (sim_node should print WARN_RED)
python -m tools.send_fake_warn RED --ip 127.0.0.1

python -m tools.test_zones
```

### Bash

```bash
cd linux
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
cp .env.example .env
# edit .env as above

python -m tools.sim_node          # terminal A
python main.py                    # terminal B
python -m tools.send_fake_warn RED --ip 127.0.0.1
python -m tools.test_zones
```

### LINK LOST dry test

Leave `main.py` running, then either:

- Ctrl+C the simulator, or
- `python -m tools.sim_node --stop-after 2` (stops TX after 2s; WARN listener stays up)

Watch `main` log `link_change` / `LINK_LOST` and web status `link_lost=true`. **Does not cut a relay** (no hardware claim).

### `sim_node` flags

```text
python -m tools.sim_node
  --target-host 127.0.0.1 --target-port 5005
  --warn-bind 0.0.0.0 --warn-port 5006
  --interval-hb 0.3
  --jpeg-every 0.5
  --stop-after 0
  --no-listen-warn
  --jpeg-file models\sample_person.jpg
```

## Offline AI (MobileNet-SSD on PC)

No UNO Q / ESP required. Requires `opencv-python-headless>=4.8,<5` (Caffe DNN).

```powershell
cd linux
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
python -m tools.download_models
python -m tools.test_detector
# expect: OK: N person box(es)

# Optional E2E (edit .env):
# DETECTOR=mobilenet_ssd
# ESP_IP=127.0.0.1
# BRIDGE_ENABLED=0
python -m tools.sim_node --jpeg-file models\sample_person.jpg
# other terminal: python main.py
```

Blank synthetic `sim_node` frames usually detect **nobody** — that is expected. Use `--jpeg-file` or stub for WARN demos. Details: [models/README.md](models/README.md).

## Run (on UNO Q with real ESP)

```bash
# Main pipeline (UDP 5005 → detect → WARN 5006 + Bridge); web on :8080 by default
python main.py

# Fake WARN without AI (integration with A)
python -m tools.send_fake_warn RED

# Standalone web only (shares state only if same process — prefer main.py)
python web/app.py
```

## Detector

| `DETECTOR` | Behavior |
|------------|----------|
| `stub` (default) | Fake box in RED band — good for demo / dry-run |
| `mobilenet_ssd` | OpenCV DNN; needs files under `models/` |

## Protocol

See [docs/PROTOCOL.md](../docs/PROTOCOL.md). Backbone TODO: [docs/TODO-B.md](../docs/TODO-B.md).
