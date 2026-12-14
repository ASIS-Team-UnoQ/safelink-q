/*
 * SafeLink Q — UNO Q MCU panel firmware (Role B)
 *
 * Smoke: OLED hello + Z1 e-stop → relay OFF + STOP · Zone 1
 * Full:  ARMED → NORMAL → UYARI → STOP → KEY RESET → ARMED
 * Z2 = ack (silence current UYARI level), Z3 = buzzer mute toggle.
 * Neither Z2 nor Z3 cuts the relay or silences STOP.
 *
 * Libraries: Adafruit SSD1306, Adafruit GFX, Wire
 * Optional: Arduino_RouterBridge (UNO Q Linux RPC)
 *
 * Debug: set SAFELINK_SERIAL_DEBUG 1 in pins.h → Serial Monitor 115200
 *        Never use Serial1 (reserved for Arduino Router).
 */

#include "pins.h"
#include "state_machine.h"
#include "display_oled.h"
#include "outputs.h"
#include "bridge_rpc.h"
#include "inputs.h"
#include "debug_log.h"

StateMachine g_sm;
DisplayOled g_oled;
Outputs g_out;
BridgeRpc g_bridge;

DebouncedInput g_estop;
DebouncedInput g_ack;
DebouncedInput g_mute;
DebouncedInput g_start;
DebouncedInput g_key;

void setup() {
  debugBegin();

  g_estop.begin(PIN_ESTOP_Z1);
  g_ack.begin(PIN_BTN_ACK);
  g_mute.begin(PIN_BTN_MUTE);
  g_start.begin(PIN_START);
  g_key.begin(PIN_KEY_RESET);

  g_out.begin();
  g_sm.begin();

  if (g_oled.begin()) {
    g_oled.showHello();
    delay(800);
  } else {
    debugPrintln(F("[SLQ] OLED fail — continuing without display"));
  }

  g_bridge.begin(&g_sm);
  debugStatus(g_sm.status(), g_sm.relayShouldBeOn());
}

void loop() {
  g_estop.update();
  g_ack.update();
  g_mute.update();
  g_start.update();
  g_key.update();

  g_sm.update(g_estop.pressed(), g_ack.pressed(), g_mute.pressed(),
              g_start.pressed(), g_key.pressed());
  g_bridge.poll();

  const PanelStatus& st = g_sm.status();
  const bool relay_on = g_sm.relayShouldBeOn();
  g_out.apply(st, relay_on);
  g_oled.render(st);
  debugStatus(st, relay_on);

  delay(20);
}
