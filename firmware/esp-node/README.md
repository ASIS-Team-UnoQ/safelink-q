# firmware/esp-node — Owned by A

**Person A** owns all ESP32-CAM firmware in this directory.

- Person **B** must **not** commit sketches, libraries, or Wi‑Fi secrets here.
- Shared contract: [`docs/PROTOCOL.md`](../../docs/PROTOCOL.md) (UDP **5005** / **5006**, `WARN_*`, heartbeat).
- Team freeze pack: [`docs/PROTOCOL-FREEZE.md`](../../docs/PROTOCOL-FREEZE.md) · [`docs/network-plan.md`](../../docs/network-plan.md).

## Secrets

1. Copy `wifi_secrets.h.example` → `wifi_secrets.h`.
2. Fill `WIFI_SSID` / `WIFI_PASSWORD` locally.
3. Real `wifi_secrets.h` is **gitignored** — never commit it.

## PROTOCOL duties (when you implement the sketch)

| Direction | Port | Duty |
|-----------|------|------|
| Node → Terminal | UDP **5005** | QVGA JPEG (`FF D8…`) + JSON hb `{"type":"hb",...}` ~every 300 ms |
| Terminal → Node | UDP **5006** | Listen for `WARN_CLEAR` \| `WARN_YELLOW` \| `WARN_ORANGE` \| `WARN_RED` → local LED/buzzer |

Wi‑Fi WARN is **not** e-stop. LINK LOST on either side must not imply relay cut.

Placeholder only until A lands the JPEG UDP + WARN listener sketch.
