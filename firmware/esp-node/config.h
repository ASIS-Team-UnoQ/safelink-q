#pragma once

// SafeLink Q — ESP32-CAM node (Role A) configuration.
// Board: AI-Thinker ESP32-CAM + RHYX M21-45 (GC2145 sensor).
// Contract: docs/PROTOCOL.md v1. Do not change ports / WARN_* strings here
// without A+B approval and a protocol version bump.

// ---------------------------------------------------------------------------
// PROTOCOL v1 (frozen)
// ---------------------------------------------------------------------------
#define UDP_TX_PORT 5005  // node -> terminal: JPEG + JSON heartbeat
#define UDP_RX_PORT 5006  // terminal -> node: WARN_CLEAR|YELLOW|ORANGE|RED

#define HEARTBEAT_INTERVAL_MS 300

// ---------------------------------------------------------------------------
// Camera / frames
// ---------------------------------------------------------------------------
// One JPEG per UDP datagram (terminal keeps only the latest frame).
#define FRAME_INTERVAL_MS 200     // max ~5 fps; terminal only needs the latest
#define JPEG_QUALITY_START 60     // 0..100 (software encoder for GC2145)
#define JPEG_QUALITY_MIN 25
#define JPEG_QUALITY_MAX 80
#define JPEG_TARGET_BYTES 14000   // adaptive quality aims below this
#define JPEG_MAX_BYTES 60000      // never send a datagram bigger than this

// Mounting orientation (rear-facing camera). Flip if the image is upside down.
#define CAM_VFLIP 0
#define CAM_HMIRROR 0

// ---------------------------------------------------------------------------
// Link watchdog (node side)
// ---------------------------------------------------------------------------
// Wi-Fi disconnect always counts as LINK LOST.
// "Terminal silent" detection needs the terminal to re-send its current
// WARN_* periodically (keepalive, e.g. every 300 ms). Until B's main.py does
// that, keep this at 0 — otherwise the node would beep LINK LOST constantly,
// because WARN_* is currently only sent when the level changes.
#ifndef TERMINAL_KEEPALIVE_EXPECTED
#define TERMINAL_KEEPALIVE_EXPECTED 0
#endif
#define LINK_LOST_MS 1000  // >= 3 missed keepalives at 300 ms

// ---------------------------------------------------------------------------
// Local alarm pins (AI-Thinker ESP32-CAM; SD card slot NOT used)
// ---------------------------------------------------------------------------
// GPIO 13: safe general pin. GPIO 14/15/2 are SD pins, free when no SD card.
// GPIO 12 is a boot strap pin (must be LOW at boot) — left free on purpose.
// GPIO 4 is the bright on-board flash LED — not used.
#define PIN_BUZZER 13   // passive buzzer (via transistor, see README)
#define PIN_RGB_R 14    // common-cathode RGB + 330R per leg
#define PIN_RGB_G 15
#define PIN_RGB_B 2
#define PIN_STATUS_LED 33  // on-board red LED, active LOW

#define RGB_COMMON_ANODE 0  // set 1 for a common-anode RGB LED

// LEDC channels. The camera uses LEDC timer 0 / channel 0 for XCLK,
// so stay away from channels 0 and 1 (they share timer 0).
#define LEDC_CH_BUZZER 4  // timer 2 (alone: tone changes its frequency)
#define LEDC_CH_R 2       // timer 1
#define LEDC_CH_G 3       // timer 1
#define LEDC_CH_B 6       // timer 3
#define LEDC_RGB_FREQ 5000
#define LEDC_RGB_BITS 8

#define BUZZER_FREQ_HZ 2700
#define BUZZER_LINK_FREQ_HZ 1800

// ---------------------------------------------------------------------------
// Debug
// ---------------------------------------------------------------------------
// Serial Monitor @ 115200. Typing WARN_RED (or RED, CLEAR, ...) + Enter
// triggers the local alarm without any network — handy for bench tests.
#ifndef SAFELINK_SERIAL_DEBUG
#define SAFELINK_SERIAL_DEBUG 1
#endif
