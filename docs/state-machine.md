# Durum makinesi — UNO Q MCU

Identifier’lar: `ARMED`, `NORMAL`, `UYARI`, `STOP`.

## Diyagram

```mermaid
stateDiagram-v2
  [*] --> ARMED
  ARMED --> NORMAL: START
  NORMAL --> UYARI: warn_level_nonzero
  UYARI --> NORMAL: WARN_CLEAR
  NORMAL --> STOP: Z1_estop
  UYARI --> STOP: Z1_estop
  ARMED --> STOP: Z1_estop
  STOP --> ARMED: KEY_RESET
```

STOP’a **yalnızca Z1** (D2) götürür. Z2/Z3 durum değiştirmez; sadece buzzer’ı etkiler.

## Kurallar

| Olay | Etki |
|------|------|
| Z1 e-stop | Anında röle **OFF**, latch `STOP`, OLED `STOP · Zone 1`, mute/ack temizlenir |
| `set_warn_level` YELLOW/ORANGE/RED | `NORMAL`↔`UYARI` görsel/buzzer; **röle yok** |
| `WARN_CLEAR` / CLEAR | `UYARI` → `NORMAL` (STOP değilse) |
| START (yalnızca `ARMED`) | → `NORMAL`, röle ON |
| KEY RESET (yalnızca `STOP`) | → `ARMED`, röle OFF kalır ta ki START |
| LINK LOST | Overlay / bip; **röle değişmez** |

## Z2 ACK / Z3 MUTE

| Buton | Ne zaman | Etki | Ne zaman temizlenir |
|-------|----------|------|---------------------|
| Z2 ACK (D3) | Yalnızca `UYARI` (basma kenarı) | `warn_acked=1` → buzzer sessiz, OLED `WARN RED ACK` | Uyarı seviyesi değişince, CLEAR’da, STOP’ta. Bridge’in her 1 s aynı seviyeyi tekrar yollaması ack’i bozmaz |
| Z3 MUTE (D4) | `STOP` dışında her durum (basma kenarı) | `buzzer_muted` aç/kapa, OLED `MUTE` | Tekrar Z3 veya STOP’a giriş |

- **STOP buzzer’ı asla susmaz**: STOP’ta Z2/Z3 yok sayılır.
- Hiçbiri röleyi kesmez; röleyi kesen tek şey Z1.
- Serial: `[ack] warn=RED`, `[mute] buzzer=0|1`, durum satırında `mute=` / `ack=`.

## OLED satırları (örnek)

- `ARMED` — “ARMED / Press START”
- `NORMAL` — “NORMAL / OK”
- `UYARI` — “UYARI / WARN YELLOW|ORANGE|RED” (+ ` ACK`)
- `STOP` — “STOP · Zone 1”
- Link kaybı — alt satır `LINK LOST`
- Sessiz — alt satır `MUTE`

## RGB (kabaca)

| Durum | Renk |
|-------|------|
| ARMED | Mavi |
| NORMAL | Yeşil |
| UYARI | Sarı/turuncu/kırmızı seviye |
| STOP | Kırmızı sabit |
| LINK LOST | Mavi flash (STOP değilken) |
