# firmware/unoq-mcu — Owned by B

UNO Q **MCU** (STM32) panel firmware: OLED, e-stop → relay, state machine, Bridge RPC providers.

## Build / flash

1. Open this folder in Arduino IDE / App Lab (UNO Q board selected).
2. Install libraries: **Adafruit SSD1306**, **Adafruit GFX**.
3. On-device: **Arduino_RouterBridge** is present for Linux RPC (`set_warn_level`, `set_link_lost`, `get_state`, `get_stop_zone`).
4. Wire per [docs/wiring-panel.md](../../docs/wiring-panel.md).
5. Flash and run smoke: OLED hello → Zone1 press → relay OFF + `STOP · Zone 1`.

## No peripherals yet

You can still **compile and flash** with nothing wired:

- OLED `begin()` failure is non-fatal (sketch keeps looping).
- Floating e-stop pins use `INPUT_PULLUP` (read as not pressed).
- Relay pin toggles logically with state even if no module is attached.
- Bridge providers register when `Arduino_RouterBridge` is present.

## Smoke path (when parts arrive)

- Minimum wires: OLED I2C + D2 (Zone1) + D7 (relay IN1).
- START (D6) to leave `ARMED`; KEY (D5) to leave `STOP`.

## State scenario checklist

| Step | Action | Expected |
|------|--------|----------|
| 1 | Power up | `ARMED`, relay OFF |
| 2 | START | `NORMAL`, relay ON |
| 3 | `set_warn_level(YELLOW\|ORANGE\|RED)` via Bridge | `UYARI` (relay still ON) |
| 4 | `set_warn_level(CLEAR)` | `NORMAL` |
| 5 | Any e-stop | `STOP · Zone X`, relay OFF |
| 6 | KEY RESET | `ARMED`, relay OFF |
| 7 | START again | `NORMAL`, relay ON |
| 8 | `set_link_lost(true)` while not STOP | OLED/link overlay; **relay unchanged** |

Full diagram: [docs/state-machine.md](../../docs/state-machine.md).

## Relay polarity

```c
#define RELAY_ACTIVE_HIGH 1   // in pins.h — set 0 for active-LOW modules
```

## Files

| File | Role |
|------|------|
| `pins.h` | Pin map |
| `state_machine.*` | ARMED…STOP |
| `display_oled.*` | SSD1306 |
| `outputs.*` | Relay, RGB, buzzer |
| `bridge_rpc.*` | Linux RPC |
| `unoq-mcu.ino` | setup/loop |
