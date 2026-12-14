#pragma once

// SafeLink Q — UNO Q MCU pin map (STM32 headers, 3.3V logic)
// See docs/wiring-panel.md

#define PIN_OLED_SDA 20
#define PIN_OLED_SCL 21

// Mushroom buttons (NO contact to GND, INPUT_PULLUP, LOW = pressed).
// Only Z1 latches STOP; Z2/Z3 are panel function buttons.
#define PIN_ESTOP_Z1 2
#define PIN_BTN_ACK 3   // Z2 — silence buzzer for the current UYARI level
#define PIN_BTN_MUTE 4  // Z3 — buzzer mute toggle (never silences STOP)

#define PIN_KEY_RESET 5
#define PIN_START 6

#define PIN_RELAY 7
// Active buzzer only (plain HIGH/LOW drive, no tone()).
#define PIN_BUZZER 8

#define PIN_RGB_R 9
#define PIN_RGB_G 10
#define PIN_RGB_B 11

// Typical 5V relay module: IN active HIGH. Set to 0 if your board is active-LOW.
#ifndef RELAY_ACTIVE_HIGH
#define RELAY_ACTIVE_HIGH 0
#endif

#define OLED_I2C_ADDR 0x3C
#define OLED_WIDTH 128
#define OLED_HEIGHT 64

// Stable-time debounce for active-low inputs (e-stop, START, KEY).
#ifndef INPUT_DEBOUNCE_MS
#define INPUT_DEBOUNCE_MS 30
#endif

// Set to 1 for Serial Monitor status lines (115200). Never use Serial1 (Router).
#ifndef SAFELINK_SERIAL_DEBUG
#define SAFELINK_SERIAL_DEBUG 1
#endif
