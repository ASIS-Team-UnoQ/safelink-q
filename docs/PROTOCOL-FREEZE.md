# PROTOCOL v1 freeze — SafeLink Q

**Full contract:** [PROTOCOL.md](PROTOCOL.md)  
**Network:** [network-plan.md](network-plan.md)  
**Integration:** [integration-checklist.md](integration-checklist.md)

## Status

| Field | Value |
|-------|--------|
| Protocol version | **v1** |
| Freeze status | `PENDING_A_ACK` |
| Frozen date | _(set when A acknowledges, e.g. 2026-11-XX)_ |
| Owners | A (ESP node) · B (UNO Q panel) |

Change ports or `WARN_*` strings only with **both** A and B approval + version bump.

## Summary (do not invent aliases)

| Direction | Transport | Payload |
|-----------|-----------|---------|
| Node → Terminal | UDP **5005** | JPEG QVGA (`FF D8…`) **or** JSON `{"type":"hb",...}` ~300 ms |
| Terminal → Node | UDP **5006** | `WARN_CLEAR` \| `WARN_YELLOW` \| `WARN_ORANGE` \| `WARN_RED` |
| LINK LOST | — | ≥500 ms silence → show/beep; **relay unchanged** |
| Wi‑Fi stop? | **No** | Even `WARN_RED` is warning only |

## Freeze checklist

- [ ] A and B read [PROTOCOL.md](PROTOCOL.md) v1
- [ ] Ports 5005 / 5006 agreed
- [ ] Exact `WARN_*` strings agreed (no synonyms)
- [ ] Heartbeat ~300 ms; LINK LOST ≥500 ms (no relay cut)
- [ ] [network-plan.md](network-plan.md) IPs / STA plan agreed (secrets offline)
- [ ] A ack received → set status `FROZEN` + date above

## How to send

1. Copy the **Message to A** block below (single source — do not rewrite ports or `WARN_*`).
2. Paste into chat with A.
3. Wait for reply: `ACK v1` + A’s planned ESP IP.

## Message to A (paste into chat)

```text
SafeLink Q — PROTOCOL v1 freeze request (from B)

Please read and ack:
- docs/PROTOCOL.md
- docs/PROTOCOL-FREEZE.md
- docs/network-plan.md

Locked for v1:
- You → me: UDP 5005 = JPEG (QVGA) and/or JSON hb {"type":"hb",...} ~every 300 ms
- Me → you: UDP 5006 = plain WARN_CLEAR | WARN_YELLOW | WARN_ORANGE | WARN_RED
- LINK LOST ≥500 ms = UI only; Wi-Fi never cuts the relay (e-stop is wired)

Network (placeholders): same lab Wi-Fi as STA.
- Terminal (UNO Q) example 192.168.1.50
- ESP example 192.168.1.60 → I put that in linux/.env as ESP_IP
Copy firmware/esp-node/wifi_secrets.h.example → wifi_secrets.h (do not commit secrets).

Reply “ACK v1” + your planned ESP IP when ready.
Then we book ~15 min fake WARN_RED test (send_fake_warn).

TR kısa: Protokol v1’i donduruyoruz; port/string değişmez. Aynı Wi-Fi, sen 5005 gönder / 5006 dinle. Röle Wi-Fi ile kesilmez.
```

## After A replies `ACK v1`

1. Status table above: set **Freeze status** → `FROZEN`; fill **Frozen date** (today).
2. Tick every item in **Freeze checklist** above.
3. Tick [TODO-B.md](TODO-B.md) §2.3: freeze mesajı gönderildi + A acknowledged (`PROTOCOL-FREEZE` → `FROZEN`).
4. Mirror [integration-checklist.md](integration-checklist.md) §1 (status `FROZEN` + ports/`WARN_*`/hb boxes).
5. Note A’s ESP IP offline (e.g. `linux/.env` when on the real network — do not commit secrets).
6. Book fake WARN day using the agenda below — do **not** invent new WARN strings or ports.

After freeze: change ports or `WARN_*` only with **both** A and B approval + version bump.

## Fake WARN day agenda (~15 min)

| Min | Who | Action | Pass |
|-----|-----|--------|------|
| 0–3 | Both | Same Wi‑Fi; B `.env` has real `ESP_IP` | ESP reachable |
| 3–8 | A | Node up; UDP **5006** listener; LED/buzzer ready | Ready |
| 8–12 | B | `cd linux && python -m tools.send_fake_warn RED --ip <ESP_IP>` | A alarm on |
| 12–15 | B | `python -m tools.send_fake_warn CLEAR --ip <ESP_IP>` | Alarm off |

**Fail:** different command strings or no listen on 5006 → re-read PROTOCOL; do not invent aliases.  
OLED/Bridge UYARI can wait until panel Bridge path is live; this session proves **UDP WARN → node alarm**.
