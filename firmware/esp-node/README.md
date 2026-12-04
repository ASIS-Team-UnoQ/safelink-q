# firmware/esp-node — ESP32-CAM forklift node (Owner: A)

**Person A** owns all ESP32-CAM firmware in this directory. Person **B** must not commit here.
Contract: [`docs/PROTOCOL.md`](../../docs/PROTOCOL.md) v1 · Network: [`docs/network-plan.md`](../../docs/network-plan.md)

## What it does

| Direction | Port | Payload |
|-----------|------|---------|
| Node → Terminal | UDP **5005** | QVGA (320×240) JPEG, one per datagram (`FF D8…FF D9`), ~5 fps |
| Node → Terminal | UDP **5005** | `{"type":"hb","node_id":"forklift-1","seq":N,"ts_ms":N}` every 300 ms |
| Terminal → Node | UDP **5006** | `WARN_CLEAR` \| `WARN_YELLOW` \| `WARN_ORANGE` \| `WARN_RED` → local LED + buzzer |

Wi‑Fi WARN is **not** an e-stop. The node only shows and beeps. The relay is wired on the UNO Q panel.

### Local alarm

| State | RGB LED | Buzzer |
|-------|---------|--------|
| Booting / Wi‑Fi connecting | solid blue | — |
| `WARN_CLEAR` | dim green | silent |
| `WARN_YELLOW` | yellow | slow beep (1×/s) |
| `WARN_ORANGE` | orange | fast beep (~3×/s) |
| `WARN_RED` | red | continuous |
| LINK LOST | blinking blue | double chirp every 2 s |

On-board red LED (GPIO 33): solid when Wi‑Fi is connected, blinking while it is not.

## Hardware

- **ESP32-CAM (AI Thinker) + RHYX M21-45 camera.** The RHYX M21-45 uses the **GC2145** sensor, which has **no hardware JPEG**. The firmware captures RGB565 and encodes the JPEG in software (`frame2jpg`), with quality auto-tuned to keep each frame ≲14 KB. If you swap in an OV2640/OV5640, the firmware detects it and switches to native JPEG by itself.
- 5 V **≥ 2 A** supply. Brownout resets on Wi‑Fi start almost always mean a weak supply or a long, thin USB cable.

### Wiring (SD card slot unused)

| Part | ESP32-CAM pin | Note |
|------|---------------|------|
| Buzzer (passive) | **GPIO 13** | Through an NPN transistor (BC547/2N2222, 1 kΩ base). A bare magnetic buzzer draws too much for a GPIO. |
| RGB red | **GPIO 14** | Common cathode, 330 Ω per leg, cathode → GND |
| RGB green | **GPIO 15** | Same |
| RGB blue | **GPIO 2** | Same. GPIO 2 must be LOW/floating while flashing; the LED + resistor to GND is fine. |
| GND | GND | Shared ground |

Left free on purpose: GPIO 12 (boot strap: must be LOW at boot), GPIO 4 (bright flash LED), GPIO 16 (PSRAM).
For a common-anode RGB, set `RGB_COMMON_ANODE 1` in `config.h`.

### Flashing with FTDI (3.3 V/5 V adapter)

| FTDI | ESP32-CAM |
|------|-----------|
| 5V | 5V |
| GND | GND |
| TX | U0R |
| RX | U0T |
| — | **IO0 → GND** while uploading; remove it and press RST to run |

## Build (Arduino IDE 2)

1. Boards Manager: install **esp32 by Espressif Systems**. Compile-checked on **4.0.0**.
2. Tools → Board → **AI Thinker ESP32-CAM** (PSRAM is enabled by this preset).
3. Copy `wifi_secrets.h.example` → `wifi_secrets.h` and fill in SSID, password, `TERMINAL_IP` (UNO Q) and the node's static IP. This file is gitignored.
4. Open `esp-node.ino`, Upload, then Serial Monitor at **115200**.

Expected boot log:

```text
[SLQ] SafeLink Q ESP32-CAM node, PROTOCOL v1
[cam] sensor=GC2145 mode=RGB565 + software JPEG QVGA
[net] STA ssid=... -> terminal 192.168.1.50:5005, listen :5006
[net] Wi-Fi up, ip=192.168.1.60 rssi=-55
[status] wifi=1 link=OK warn=CLEAR cam=GC2145 frames ok=25 fail=0 last=11234B q=60 hb=17
```

## Tests

### 1. Bench (no network, no UNO Q)

In Serial Monitor (115200, newline on), type:

- `BENCH` disables LINK LOST so you can test without Wi‑Fi.
- `RED`, `ORANGE`, `YELLOW`, `CLEAR` (or the full `WARN_*`) check the LED colours and beep patterns.

### 2. Laptop dry-run (instead of the UNO Q)

Set `TERMINAL_IP` to your laptop's IP, flash, then on the laptop:

```bash
cd linux && BRIDGE_ENABLED=0 python main.py          # receives 5005, web on :8080
python -m tools.send_fake_warn RED --ip <ESP_IP>      # node goes red + continuous alarm
python -m tools.send_fake_warn CLEAR --ip <ESP_IP>    # node back to green
```

Open `http://localhost:8080` to see the live frame. The macOS firewall must allow incoming UDP 5005 for Python.

Note: with B's default `DETECTOR=stub`, **every** frame counts as a person in the RED band. So the node should go red on its own as soon as frames reach `main.py`, which is itself a good end-to-end check. For real detection, use `DETECTOR=mobilenet_ssd` after `python -m tools.download_models`.

### 3. Fake WARN day with B

Follow the agenda in [`docs/PROTOCOL-FREEZE.md`](../../docs/PROTOCOL-FREEZE.md).

## Tuning (`config.h`)

| Setting | Default | Why change |
|---------|---------|------------|
| `FRAME_INTERVAL_MS` | 200 | Lower = more fps (and more Wi‑Fi load) |
| `JPEG_TARGET_BYTES` | 14000 | Lower if frames get lost on a busy Wi‑Fi |
| `CAM_VFLIP` / `CAM_HMIRROR` | 0 | Match the physical camera mounting |
| `TERMINAL_KEEPALIVE_EXPECTED` | **0** | Set to 1 once the terminal re-sends WARN_* periodically (see below) |
| `LINK_LOST_MS` | 1000 | Node-side silence threshold (only when keepalive is on) |

## Known limits / open items

- **Node-side "terminal silent" detection needs a keepalive.** The terminal currently sends `WARN_*` only when the level changes, so silence on 5006 is normal and the node can't tell it apart from a dead terminal. Until B re-sends the current `WARN_*` every ~300 ms (no new strings or ports needed), the node raises LINK LOST only when **Wi‑Fi drops**. The keepalive also fixes a lost `WARN_CLEAR` leaving the alarm stuck on.
- GC2145 colours can look slightly off in software-JPEG mode. Person detection is not sensitive to this, but check one frame on the web UI.
- Compile-checked only (arduino-esp32 4.0.0). Not yet run on the real board.
