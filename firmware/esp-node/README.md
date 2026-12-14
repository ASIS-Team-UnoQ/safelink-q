# firmware/esp-node — ESP32-CAM forklift node (Owner: A)

**Person A** owns all ESP32-CAM firmware in this directory. Person **B** must not commit here.
Contract: [`docs/PROTOCOL.md`](../../docs/PROTOCOL.md) v1 · Network: [`docs/network-plan.md`](../../docs/network-plan.md)

## Network: the ESP32 is the hotspot

No router or phone hotspot is needed. The ESP32-CAM creates its own Wi‑Fi network and the UNO Q joins it.

```text
ESP32-CAM  = hotspot "SafeLink-Q"   192.168.4.1   (always)
UNO Q      = joins the hotspot      192.168.4.2   (static, set on the UNO Q)
laptop/phone (optional, web UI)    192.168.4.10+ (DHCP)
```

| Who | Setting | Value |
|-----|---------|-------|
| A — `wifi_secrets.h` | `AP_SSID` / `AP_PASSWORD` | hotspot name + password (8–63 chars) |
| A — `wifi_secrets.h` | `TERMINAL_IP` | `192.168.4.2` |
| B — `linux/.env` | `ESP_IP` | `192.168.4.1` |
| B — UNO Q Wi‑Fi | manual IP | `192.168.4.2/24`, no gateway |

The UNO Q has **no internet** while it is on the hotspot. Run `pip install` and `python -m tools.download_models` before joining.

### Joining from the UNO Q (Linux side, NetworkManager)

```bash
sudo nmcli dev wifi connect "SafeLink-Q" password "<AP_PASSWORD>" name safelink-q
sudo nmcli con mod safelink-q ipv4.method manual ipv4.addresses 192.168.4.2/24 ipv4.never-default yes
sudo nmcli con up safelink-q
```

Check with `ip addr` (shows `192.168.4.2`) and `ping 192.168.4.1`.

## What it does (PROTOCOL v1)

| Direction | Port | Payload |
|-----------|------|---------|
| Node → Terminal | UDP **5005** | QVGA (320×240) JPEG, one per datagram (`FF D8…FF D9`), ~5 fps |
| Node → Terminal | UDP **5005** | `{"type":"hb","node_id":"forklift-1","seq":N,"ts_ms":N}` every 300 ms |
| Terminal → Node | UDP **5006** | `WARN_CLEAR` \| `WARN_YELLOW` \| `WARN_ORANGE` \| `WARN_RED` → local LED + buzzer |

Wi‑Fi WARN is **not** an e-stop. The node only shows and beeps. The relay is wired on the UNO Q panel.

### Local alarm

| State | RGB LED | Buzzer |
|-------|---------|--------|
| Booting | white (checks all three legs) | — |
| LINK LOST (nobody joined the hotspot yet, or the UNO Q left) | blinking blue | double chirp every 2 s |
| `WARN_CLEAR` | green | silent |
| `WARN_YELLOW` | yellow | slow beep (1×/s) |
| `WARN_ORANGE` | orange | fast beep (~3×/s) |
| `WARN_RED` | red | continuous |

On-board red LED (GPIO 33): solid when a device has joined the hotspot, blinking while nobody has.

## Hardware

- **ESP32-CAM (AI Thinker) + RHYX M21-45 camera.** The RHYX M21-45 uses the **GC2145** sensor, which has **no hardware JPEG**. The firmware captures RGB565 and encodes the JPEG in software (`frame2jpg`), with quality auto-tuned to keep each frame ≲14 KB. If you swap in an OV2640/OV5640, the firmware detects it and switches to native JPEG by itself.
- 5 V **≥ 2 A** supply. Running the hotspot and the camera together draws current peaks, and a weak supply causes brownout resets.

### Wiring (SD card slot unused)

| Part | ESP32-CAM pin | Note |
|------|---------------|------|
| Buzzer (passive module) | **GPIO 13** | Module: S/I/O → GPIO 13, VCC → 3V3, GND → GND. A bare magnetic buzzer (no module) needs an NPN transistor (BC547/2N2222, 1 kΩ base). |
| RGB long leg (common anode, +) | **3V3** | Not 5V: with 5V a colour can't fully turn off. |
| RGB red | **GPIO 14** | Through 330 Ω. Lights when the pin is LOW. |
| RGB green | **GPIO 2** | Through 330 Ω. GPIO 2 must be LOW/floating while flashing: if upload fails with a boot-mode error, unplug this jumper while uploading. |
| RGB blue | **GPIO 15** | Through 330 Ω |
| GND | **GND next to 5V** | Shared ground (buzzer). On our board the pin marked GND under U0T is **not** ground: nothing returns through it. |

Common-cathode RGB instead (long leg → GND)? Set `RGB_COMMON_ANODE 0` in `config.h`.

Left free on purpose: GPIO 12 (boot strap: must be LOW at boot), GPIO 4 (bright flash LED), GPIO 16 (PSRAM).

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
2. Tools → Board → **AI Thinker ESP32-CAM** (PSRAM is enabled by this preset). Then set **Tools → Flash Mode → DIO** and **Tools → Flash Frequency → 40MHz**. With the default QIO/80MHz, our board crashes at boot (`Failed to set QIE bit` + `esp_flash_spi_init` assert).
3. Copy `wifi_secrets.h.example` → `wifi_secrets.h` and set `AP_SSID` and `AP_PASSWORD`. Leave `TERMINAL_IP` as `192.168.4.2`. This file is gitignored.
4. Open `esp-node.ino`, Upload, then Serial Monitor at **115200**.

Expected boot log:

```text
[SLQ] SafeLink Q ESP32-CAM node, PROTOCOL v1
[cam] sensor=GC2145 mode=RGB565 + software JPEG QVGA
[net] hotspot ssid=SafeLink-Q ip=192.168.4.1 ch=6 -> terminal 192.168.4.2:5005, listen :5006
[link] LINK LOST                      <- normal until the UNO Q joins
[net] device joined hotspot (clients=1, rssi=-48)
[link] LINK OK
[status] clients=1 rssi=-48 link=OK warn=CLEAR cam=GC2145 fps=<n> enc=<ms> wait=<ms> size=<bytes> q=<n> sent=<n> fail=<n> stale=<n> hb=<n>
```

## Tests

### 1. Bench (no UNO Q)

In Serial Monitor (115200, newline on), type:

- `BENCH` disables LINK LOST so you can test with nobody on the hotspot.
- `RED`, `ORANGE`, `YELLOW`, `CLEAR` (or the full `WARN_*`) check the LED colours and beep patterns.

### 2. Laptop dry-run (instead of the UNO Q)

1. Join the laptop to the `SafeLink-Q` hotspot.
2. Give the laptop the UNO Q's address. On macOS: System Settings → Wi‑Fi → Details → TCP/IP → Configure IPv4 **Manually**, IP `192.168.4.2`, mask `255.255.255.0`, no router.
3. In B's `linux/`, run:

```bash
BRIDGE_ENABLED=0 ESP_IP=192.168.4.1 python main.py      # receives 5005, web on :8080
python -m tools.send_fake_warn RED --ip 192.168.4.1      # node: red + continuous alarm
python -m tools.send_fake_warn CLEAR --ip 192.168.4.1    # node: back to green
```

Open `http://localhost:8080` to see the live frame. Switch the laptop back to DHCP afterwards.

**macOS:** recent macOS silently blocks Python from local-network traffic unless the app running it (Terminal, or the IDE/app terminal) has **System Settings → Privacy & Security → Local Network** permission. Symptom: `sudo tcpdump -i en0 -n udp port 5005` shows the ESP's packets arriving, but `main.py` stays `LINK_LOST`, and `send_fake_warn` fails with `No route to host`. If enabling it doesn't help, use a Windows/Linux laptop (below).

#### Windows laptop (PowerShell)

1. **While still on normal internet**, in B's `linux/` folder:
   ```powershell
   python -m venv .venv
   .\.venv\Scripts\Activate.ps1
   pip install -r requirements.txt
   ```
2. **Allow incoming UDP 5005** (PowerShell **as Administrator**, once):
   ```powershell
   New-NetFirewallRule -DisplayName "SafeLink-Q UDP 5005" -Direction Inbound -Protocol UDP -LocalPort 5005 -Action Allow -Profile Any
   ```
3. **Join `SafeLink-Q`** and set the static IP (PowerShell **as Administrator**; adapter is usually `Wi-Fi`, see `Get-NetAdapter`):
   ```powershell
   netsh interface ip set address name="Wi-Fi" static 192.168.4.2 255.255.255.0
   ipconfig        # Wi-Fi must show 192.168.4.2
   ping 192.168.4.1
   ```
4. **Run the terminal** (normal PowerShell, venv active, in `linux/`):
   ```powershell
   $env:ESP_IP="192.168.4.1"; $env:BRIDGE_ENABLED="0"; $env:DETECTOR="stub"; $env:WEB_HOST="127.0.0.1"
   python main.py
   ```
   If Windows asks to allow Python on networks, tick **Private and Public** → Allow.
5. Open `http://127.0.0.1:8080`. Expected: `link_lost=false frame=true`, the camera picture, `level=RED` (stub). In a second PowerShell (venv active): `python -m tools.send_fake_warn CLEAR --ip 192.168.4.1`. The ESP serial should show `[warn] ... (udp)`.
6. **Afterwards**, back to automatic IP (as Administrator):
   ```powershell
   netsh interface ip set address name="Wi-Fi" dhcp
   ```

With B's default `DETECTOR=stub`, **every** frame counts as a person in the RED band. So the node should go red on its own as soon as frames reach `main.py`, which is itself a good end-to-end check. For real detection, use `DETECTOR=mobilenet_ssd` after `python -m tools.download_models` (do it before joining the hotspot, since there's no internet on it).

### 3. Fake WARN day with B

Follow the agenda in [`docs/PROTOCOL-FREEZE.md`](../../docs/PROTOCOL-FREEZE.md) with `ESP_IP=192.168.4.1`.

## Tuning (`config.h`)

| Setting | Default | Why change |
|---------|---------|------------|
| `AP_CHANNEL` | 6 | Try 1 or 11 if the venue's 2.4 GHz band is crowded |
| `AP_MAX_CLIENTS` | 4 | UNO Q + viewers |
| `FRAME_INTERVAL_MS` | 0 | 0 = as fast as possible. Set e.g. 100 to cap at ~10 fps if the Wi‑Fi gets overloaded |
| `ENCODER_TASKS` | 2 | JPEG encoders running in parallel (one per CPU core). Software JPEG is the slowest step for the GC2145 |
| `JPEG_TARGET_BYTES` | 14000 | Lower if frames get lost |
| `CAM_VFLIP` / `CAM_HMIRROR` | 0 | Match the physical camera mounting |
| `TERMINAL_KEEPALIVE_EXPECTED` | **0** | Set to 1 once the terminal re-sends WARN_* periodically (see below) |
| `LINK_LOST_MS` | 1000 | Node-side silence threshold (only when keepalive is on) |

## Known limits / open items

- **LINK OK means "some device joined the hotspot"**, not specifically the UNO Q. If only a phone joins, the node shows LINK OK while frames go nowhere. The terminal keepalive below fixes this too.
- **Node-side "terminal silent" detection needs a keepalive.** The terminal currently sends `WARN_*` only when the level changes. Until B re-sends the current `WARN_*` every ~300 ms (no new strings or ports needed), LINK LOST on the node means "nobody on the hotspot". The keepalive also fixes a lost `WARN_CLEAR` leaving the alarm stuck on.
- GC2145 colours can look slightly off in software-JPEG mode. Person detection is not sensitive to this, but check one frame on the web UI.
- Compile-checked only (arduino-esp32 4.0.0). Not yet run on the real board.
