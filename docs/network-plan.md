# Network plan — SafeLink Q (A + B)

**Secrets (SSID/password) never go in git.** Share them privately.  
Contract: [PROTOCOL.md](PROTOCOL.md) · Freeze: [PROTOCOL-FREEZE.md](PROTOCOL-FREEZE.md)

## Primary setup (recommended)

Both devices join the **same lab/home Wi‑Fi as STA** (client).

```text
ESP32-CAM (A)  --STA-->  Lab/Home AP  <--STA--  UNO Q Linux (B)
ESP  --UDP 5005 JPEG+hb-->  Terminal
Terminal  --UDP 5006 WARN_*-->  ESP
```

| Role | Example IP (placeholder) | Notes |
|------|--------------------------|--------|
| Lab AP / DHCP | — | Shared SSID kept offline |
| UNO Q Linux (terminal) | `192.168.1.50` | B; bind/listen **UDP 5005** |
| ESP32-CAM (node) | `192.168.1.60` | A; B sets `ESP_IP` to this |

Prefer static DHCP reservations or static IPs so `ESP_IP` does not drift.

### Timing (PROTOCOL v1)

| Item | Value |
|------|--------|
| Heartbeat | ~every **300 ms** (node → terminal) |
| LINK LOST | ≥ **500 ms** silence → flag only; **relay not cut** |
| Node → Terminal | UDP **5005** |
| Terminal → Node | UDP **5006** |

Allow UDP **5005/5006** on the LAN (OS firewall / AP client isolation off if needed).

## What each person configures

### B — UNO Q Linux

1. Copy `linux/.env.example` → `linux/.env` (gitignored).
2. Set `ESP_IP=<ESP address>` (placeholder example: `192.168.1.60`).
3. Keep `UDP_RX_PORT=5005`, `UDP_TX_PORT=5006`.
4. Join the same Wi‑Fi as A (UNO Q Debian network settings).

### A — ESP32-CAM

1. Copy [`firmware/esp-node/wifi_secrets.h.example`](../firmware/esp-node/wifi_secrets.h.example) → `wifi_secrets.h` (gitignored).
2. Fill real `WIFI_SSID` / `WIFI_PASSWORD` locally — **do not commit**.
3. STA join same SSID; use static IP `192.168.1.60` (or tell B the DHCP address).
4. Implement PROTOCOL: send JPEG+hb to terminal IP:**5005**; listen **5006** for `WARN_*`.

## Alternate: UNO Q as AP

Only if lab Wi‑Fi is unavailable.

| Role | Example |
|------|---------|
| UNO Q AP | e.g. `192.168.4.1` |
| ESP STA | e.g. `192.168.4.2` |

Then B `.env` uses `ESP_IP=192.168.4.2` (see commented alternate in `linux/.env.example`). Prefer the **STA/lab** path above for two-person bring-up.

## Quick verify

1. Both on same SSID; B can reach ESP IP (ping if ICMP allowed).
2. Fake WARN day: [PROTOCOL-FREEZE.md](PROTOCOL-FREEZE.md) agenda / [integration-checklist.md](integration-checklist.md) §2.
