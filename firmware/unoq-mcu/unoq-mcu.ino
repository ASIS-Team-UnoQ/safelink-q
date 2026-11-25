/*
 * SafeLink Q — UNO Q MCU panel firmware (Role B)
 *
 * Smoke: OLED hello + any e-stop → relay OFF + STOP · Zone X
 * Full:  ARMED → NORMAL → UYARI → STOP → KEY RESET → ARMED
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

DebouncedInput g_estop1;
DebouncedInput g_estop2;
DebouncedInput g_estop3;
DebouncedInput g_start;
DebouncedInput g_key;

void setup() {
  debugBegin();

  g_estop1.begin(PIN_ESTOP_Z1);
  g_estop2.begin(PIN_ESTOP_Z2);
  g_estop3.begin(PIN_ESTOP_Z3);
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
  g_estop1.update();
  g_estop2.update();
  g_estop3.update();
  g_start.update();
  g_key.update();

  g_sm.update(g_estop1.pressed(), g_estop2.pressed(), g_estop3.pressed(),
              g_start.pressed(), g_key.pressed());
  g_bridge.poll();

  const PanelStatus& st = g_sm.status();
  const bool relay_on = g_sm.relayShouldBeOn();
  g_out.apply(st, relay_on);
  g_oled.render(st);
  debugStatus(st, relay_on);

  delay(20);
}
