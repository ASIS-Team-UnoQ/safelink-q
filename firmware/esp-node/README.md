# firmware/esp-node — Owned by A

**Person A** owns all ESP32-CAM firmware in this directory.

- Person **B** must **not** commit sketches, libraries, or Wi‑Fi secrets here.
- Shared contract: [`docs/PROTOCOL.md`](../../docs/PROTOCOL.md) (UDP 5005/5006, `WARN_*`, heartbeat).
- Add `wifi_secrets.h.example` when A scaffolds the node; real `wifi_secrets.h` stays gitignored.

Placeholder only until A lands the JPEG UDP + WARN listener sketch.
