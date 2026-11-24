# firmware/unoq-mcu — Owned by B

UNO Q **MCU** (STM32) panel firmware: OLED, e-stop → relay, state machine, Bridge RPC providers.

## Build / flash

1. Open this folder in Arduino IDE / App Lab (UNO Q board selected).
2. Install libraries: **Adafruit SSD1306**, **Adafruit GFX**.
3. On-device: **Arduino_RouterBridge** is present for Linux RPC (`set_warn_level`, `set_link_lost`, `get_state`, `get_stop_zone`).
4. Wire per [docs/wiring-panel.md](../../docs/wiring-panel.md).
5. Flash and run smoke: OLED hello → Zone1 press → relay OFF + `STOP · Zone 1`.

## Smoke path

- Minimum wires: OLED I2C + D2 (Zone1) + D7 (relay IN1).
- START (D6) to leave `ARMED`; KEY (D5) to leave `STOP`.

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
