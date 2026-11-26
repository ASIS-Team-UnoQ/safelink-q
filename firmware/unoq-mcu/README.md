# firmware/unoq-mcu — Owned by B

UNO Q **MCU** (STM32) panel firmware: OLED, e-stop → relay, state machine, Bridge RPC providers.

## Build / Flash (App Lab or IDE — Windows)

1. Install **Arduino IDE** or **Arduino App Lab** with **Arduino UNO Q** board support.
2. Library Manager: install **Adafruit SSD1306** and **Adafruit GFX** (`Wire` is built-in).
3. Open the folder `firmware/unoq-mcu` (sketch `unoq-mcu.ino` + sibling `.h`/`.cpp` tabs).
4. Select board **Arduino UNO Q** and the board’s COM port (USB debug — not Linux-side Router serial).
5. Click **Upload**.
6. Optional Serial debug: in `pins.h` set `#define SAFELINK_SERIAL_DEBUG 1`, re-flash, open **Serial Monitor @ 115200**.

**Do not** open or print on `Serial1` — reserved for Arduino Router / Bridge.

On-device Bridge: **Arduino_RouterBridge** is present for Linux RPC (`set_warn_level`, `set_link_lost`, `get_state`, `get_stop_zone`). Off-device builds stub Bridge via `__has_include`.

## No peripherals yet

You can **compile and flash** with nothing wired:

- OLED `begin()` failure is non-fatal (sketch keeps looping; with debug on: `[SLQ] OLED fail — continuing without display`).
- E-stop / START / KEY use `INPUT_PULLUP` + **30 ms** debounce (`INPUT_DEBOUNCE_MS`).
- Relay pin follows state even if no module is attached.
- Bridge providers register when `Arduino_RouterBridge` is present.

### Desk flash acceptance (no panel parts)

Power UNO Q over USB. Set `#define SAFELINK_SERIAL_DEBUG 1` in `pins.h`, then Upload. Open **Serial Monitor @ 115200** on the USB debug COM — **never** `Serial1` (Router / Bridge).

| Check | Pass |
|-------|------|
| Upload sketch (board **Arduino UNO Q**, USB COM) | Upload succeeds |
| Serial debug enabled | `[SLQ] debug on` |
| No OLED wired | No hang; optional `[SLQ] OLED fail — continuing without display` once |
| Boot | `state=ARMED` … `relay=0` |
| Optional: **D6 → GND** (START) | `state=NORMAL` … `relay=1` |
| Optional: **D2 → GND** (Zone1) | `state=STOP` … `zone=1` … `relay=0` |

When Pass: tick [docs/TODO-B.md](../../docs/TODO-B.md) §2.2 desk flash item. Real mushrooms / OLED / relay → TODO-B **§3**.

## Serial debug

| Macro | Default | Effect |
|-------|---------|--------|
| `SAFELINK_SERIAL_DEBUG` | `0` | Set `1` in `pins.h` for change-only status lines |
| `INPUT_DEBOUNCE_MS` | `30` | Stable-time for Zone1–3, START, KEY |

Example Monitor output:

```text
[SLQ] debug on
[SLQ] OLED fail — continuing without display
[SLQ] state=ARMED warn=CLEAR zone=0 link=0 relay=0
[SLQ] state=NORMAL warn=CLEAR zone=0 link=0 relay=1
[SLQ] state=STOP warn=CLEAR zone=1 link=0 relay=0
```

## Smoke path (when parts arrive)

- Minimum wires: OLED I2C (D20/D21) + D2 (Zone1) + D7 (relay IN1).
- START (D6) to leave `ARMED`; KEY (D5) to leave `STOP`.
- Full pin map: [docs/wiring-panel.md](../../docs/wiring-panel.md).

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
| `pins.h` | Pin map, debounce/debug macros |
| `inputs.*` | 30 ms debounced active-low inputs |
| `debug_log.h` | Opt-in Serial status |
| `state_machine.*` | ARMED…STOP |
| `display_oled.*` | SSD1306 |
| `outputs.*` | Relay, RGB, buzzer |
| `bridge_rpc.*` | Linux RPC |
| `unoq-mcu.ino` | setup/loop |
