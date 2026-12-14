# firmware/unoq-mcu — UNO Q MCU panel firmware

UNO Q **MCU** (STM32) panel firmware: OLED, Z1 e-stop → relay, Z2 ack / Z3 buzzer mute, state machine, Bridge RPC providers.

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
- Z1/Z2/Z3 / START / KEY use `INPUT_PULLUP` + **30 ms** debounce (`INPUT_DEBOUNCE_MS`).
- Relay pin follows state even if no module is attached.
- Bridge providers register when `Arduino_RouterBridge` is present.

### Desk flash acceptance (no panel parts)

Power UNO Q over USB. Set `#define SAFELINK_SERIAL_DEBUG 1` in `pins.h`, then Upload. Open **Serial Monitor @ 115200** on the USB debug COM — **never** `Serial1` (Router / Bridge).

| Check | Pass |
|-------|------|
| Upload sketch (board **Arduino UNO Q**, USB COM) | Upload succeeds |
| Serial debug enabled | `[SLQ] debug on` |
| No OLED wired | No hang; optional `[SLQ] OLED fail — continuing without display` once |
| Boot | `state=ARMED` … `relay=0 mute=0 ack=0` |
| Optional: **D6 → GND** (START) | `state=NORMAL` … `relay=1` |
| Optional: **D4 → GND** (Z3 MUTE) | `[mute] buzzer=0`, `mute=1`, relay unchanged; again → `[mute] buzzer=1` |
| Optional: **D3 → GND** (Z2 ACK) during UYARI | `[ack] warn=…`, `ack=1`, buzzer silent; NORMAL/ARMED → ignored |
| Optional: **D2 → GND** (Z1) | `state=STOP` … `zone=1` … `relay=0 mute=0` |
| Optional: D3 / D4 during STOP | Ignored — STOP buzzer stays on |

Hardware test results and the full bench checklist: [docs/tests.md](../../docs/tests.md).

## Serial debug

| Macro | Default | Effect |
|-------|---------|--------|
| `SAFELINK_SERIAL_DEBUG` | `1` | Change-only status lines; set `0` to silence |
| `INPUT_DEBOUNCE_MS` | `30` | Stable-time for Z1–Z3, START, KEY |

Example Monitor output:

```text
[SLQ] debug on
[SLQ] OLED fail — continuing without display
[SLQ] state=ARMED warn=CLEAR zone=0 link=0 relay=0 mute=0 ack=0
[SLQ] state=NORMAL warn=CLEAR zone=0 link=0 relay=1 mute=0 ack=0
[SLQ] state=UYARI warn=RED zone=0 link=0 relay=1 mute=0 ack=0
[ack] warn=RED
[SLQ] state=UYARI warn=RED zone=0 link=0 relay=1 mute=0 ack=1
[mute] buzzer=0
[SLQ] state=UYARI warn=RED zone=0 link=0 relay=1 mute=1 ack=1
[SLQ] state=STOP warn=RED zone=1 link=0 relay=0 mute=0 ack=0
```

## Smoke path (when parts arrive)

- Minimum wires: OLED I2C (D20/D21) + D2 (Z1) + D7 (relay IN1). Buzzer on D8 must be an **active** buzzer.
- START (D6) to leave `ARMED`; KEY (D5) to leave `STOP`.
- Full pin map: [docs/wiring-panel.md](../../docs/wiring-panel.md).

## State scenario checklist

| Step | Action | Expected |
|------|--------|----------|
| 1 | Power up | `ARMED`, relay OFF |
| 2 | START | `NORMAL`, relay ON |
| 3 | `set_warn_level(YELLOW\|ORANGE\|RED)` via Bridge | `UYARI` (relay still ON) |
| 4 | `set_warn_level(CLEAR)` | `NORMAL` |
| 5 | Z2 ACK during `UYARI` | OLED `WARN x ACK`, buzzer silent until level changes |
| 6 | Z3 MUTE | OLED `MUTE`, buzzer silent; relay unchanged |
| 7 | Z1 e-stop | `STOP · Zone 1`, relay OFF, mute cleared, buzzer on |
| 8 | KEY RESET | `ARMED`, relay OFF |
| 9 | START again | `NORMAL`, relay ON |
| 10 | `set_link_lost(true)` while not STOP | OLED/link overlay; **relay unchanged** |

Full diagram: [docs/state-machine.md](../../docs/state-machine.md).

## Relay polarity

```c
#define RELAY_ACTIVE_HIGH 0   // in pins.h — default active-LOW; set 1 for active-HIGH modules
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
