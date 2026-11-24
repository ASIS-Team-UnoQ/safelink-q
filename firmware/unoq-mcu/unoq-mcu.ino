/*
 * SafeLink Q — UNO Q MCU panel firmware (Role B)
 *
 * Smoke: OLED hello + any e-stop → relay OFF + STOP · Zone X
 * Full:  ARMED → NORMAL → UYARI → STOP → KEY RESET → ARMED
 *
 * Libraries: Adafruit SSD1306, Adafruit GFX, Wire
 * Optional: Arduino_RouterBridge (UNO Q Linux RPC)
 */

#include "pins.h"
#include "state_machine.h"
#include "display_oled.h"
#include "outputs.h"
#include "bridge_rpc.h"

StateMachine g_sm;
DisplayOled g_oled;
Outputs g_out;
BridgeRpc g_bridge;

static bool readActiveLow(uint8_t pin) { return digitalRead(pin) == LOW; }

void setup() {
  pinMode(PIN_ESTOP_Z1, INPUT_PULLUP);
  pinMode(PIN_ESTOP_Z2, INPUT_PULLUP);
  pinMode(PIN_ESTOP_Z3, INPUT_PULLUP);
  pinMode(PIN_KEY_RESET, INPUT_PULLUP);
  pinMode(PIN_START, INPUT_PULLUP);

  g_out.begin();
  g_sm.begin();

  if (g_oled.begin()) {
    g_oled.showHello();
    delay(800);
  }

  g_bridge.begin(&g_sm);
}

void loop() {
  const bool z1 = readActiveLow(PIN_ESTOP_Z1);
  const bool z2 = readActiveLow(PIN_ESTOP_Z2);
  const bool z3 = readActiveLow(PIN_ESTOP_Z3);
  const bool start = readActiveLow(PIN_START);
  const bool key = readActiveLow(PIN_KEY_RESET);

  g_sm.update(z1, z2, z3, start, key);
  g_bridge.poll();

  const PanelStatus& st = g_sm.status();
  g_out.apply(st, g_sm.relayShouldBeOn());
  g_oled.render(st);

  delay(20);
}
