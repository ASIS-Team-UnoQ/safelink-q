# linux/ — UNO Q Linux terminal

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

Simulates the ESP32-CAM node on localhost so you can exercise the full terminal path without ESP or panel parts.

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

## UNO Q Linux runbook (real ESP + panel)

No Docker — a plain venv on the board's Debian is enough.

**1. Install while the board still has internet** (before joining the ESP hotspot, which has no uplink):

```bash
cd ~/safelink-q/linux
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
python -m tools.download_models
python -m tools.test_detector      # expect: OK: N person box(es)
```

**2. Join the ESP hotspot with a static IP** (`SafeLink-Q`, ESP = `192.168.4.1`, terminal = `192.168.4.2`):

```bash
nmcli dev wifi connect "SafeLink-Q" password "<hotspot password>" name safelink-q
nmcli con mod safelink-q ipv4.method manual ipv4.addresses 192.168.4.2/24 ipv4.gateway ""
nmcli con up safelink-q
ping -c 3 192.168.4.1
```

**3. `.env`** (`cp .env.example .env`, then check):

```env
ESP_IP=192.168.4.1
BRIDGE_ENABLED=1
DETECTOR=mobilenet_ssd
WEB_HOST=0.0.0.0
```

**4. Run:**

```bash
python main.py
# expect: link → LINK_OK, then warn → … as people enter the lanes
# browser from a laptop on the hotspot: http://192.168.4.2:8080
```

With `BRIDGE_ENABLED=1` the terminal talks MessagePack-RPC to the MCU over `/var/run/arduino-router.sock` (`ROUTER_SOCK`). The method names in `bridge_client.py` (`set_warn_level`, `set_link_lost`, `get_state`, `get_stop_zone`) were checked against `Bridge.provide(...)` in `firmware/unoq-mcu/bridge_rpc.cpp`. If the socket is missing, `main.py` logs a Bridge warning, disables Bridge for that run and keeps sending WARN to the ESP — flash the sketch first, then restart `main.py`.

## Run (on UNO Q with real ESP)

```bash
# Main pipeline (UDP 5005 → detect → WARN 5006 + Bridge); web on :8080 by default
python main.py

# Fake WARN without AI (ESP integration test); stop main.py first or keepalive overrides it
python -m tools.send_fake_warn RED --ip 192.168.4.1

# Standalone web only (shares state only if same process — prefer main.py)
python web/app.py
```

## Detector

| `DETECTOR` | Behavior |
|------------|----------|
| `stub` (code default) | Fake box in RED band — good for demo / dry-run |
| `mobilenet_ssd` (`.env.example` default) | OpenCV DNN; needs files under `models/` |

## Tuning (env)

Defaults are tuned for the RHYX M21-45 feed (QVGA, soft JPEG, ~9–10 fps).

| Env | Default | Effect |
|-----|---------|--------|
| `ESP_IP` | `192.168.4.1` | ESP hotspot address (WARN target) |
| `WARN_KEEPALIVE_MS` | `300` | Re-send current `WARN_*` to the ESP |
| `BRIDGE_SYNC_MS` | `1000` | Re-sync `set_warn_level` / `set_link_lost` to the MCU |
| `DETECT_CONF` | `0.45` | MobileNet person confidence |
| `DETECT_NMS` | `0.4` | NMS IoU threshold (merge duplicate boxes) |
| `DETECT_MIN_BOX_H_FRAC` | `0.08` | Drop boxes shorter than this × frame height |
| `LEVEL_RAISE_FRAMES` | `2` | Frames a higher level must hold before raising |
| `LEVEL_CLEAR_FRAMES` | `6` | Frames a lower level must hold before lowering |
| `LANE_RED_MAX` / `LANE_ORANGE_MAX` / `LANE_YELLOW_MAX` | `0.25` / `0.45` / `0.70` | AI lane bands, fraction from bottom |

Lane calibration with the web overlay: [docs/lanes.md](../docs/lanes.md).

## Protocol

See [docs/PROTOCOL.md](../docs/PROTOCOL.md). Test results: [docs/tests.md](../docs/tests.md).
