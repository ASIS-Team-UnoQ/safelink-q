# Durum makinesi — UNO Q MCU

Identifier’lar: `ARMED`, `NORMAL`, `UYARI`, `STOP`.

## Diyagram

```mermaid
stateDiagram-v2
  [*] --> ARMED
  ARMED --> NORMAL: START
  NORMAL --> UYARI: warn_level_nonzero
  UYARI --> NORMAL: WARN_CLEAR
  NORMAL --> STOP: any_estop
  UYARI --> STOP: any_estop
  ARMED --> STOP: any_estop
  STOP --> ARMED: KEY_RESET
```

## Kurallar

| Olay | Etki |
|------|------|
| Herhangi e-stop | Anında röle **OFF**, latch `STOP`, OLED `STOP · Zone X` |
| `set_warn_level` YELLOW/ORANGE/RED | `NORMAL`↔`UYARI` görsel/buzzer; **röle yok** |
| `WARN_CLEAR` / CLEAR | `UYARI` → `NORMAL` (STOP değilse) |
| START (yalnızca `ARMED`) | → `NORMAL`, röle ON |
| KEY RESET (yalnızca `STOP`) | → `ARMED`, röle OFF kalır ta ki START |
| LINK LOST | Overlay / bip; **röle değişmez** |

## OLED satırları (örnek)

- `ARMED` — “ARMED / START”
- `NORMAL` — “NORMAL” (+ link ok)
- `UYARI` — “UYARI YELLOW|ORANGE|RED”
- `STOP` — “STOP · Zone 1”
- Link kaybı — alt satır `LINK LOST`

## RGB (kabaca)

| Durum | Renk |
|-------|------|
| ARMED | Mavi yavaş |
| NORMAL | Yeşil |
| UYARI | Sarı/turuncu/kırmızı seviye |
| STOP | Kırmızı sabit |
| LINK LOST | Mavi flash (STOP değilken) |
