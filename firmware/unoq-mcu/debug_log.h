#pragma once

#include "pins.h"
#include "state_machine.h"

// Opt-in Serial debug on USB `Serial` @ 115200. Do NOT use Serial1 (Arduino Router).

#if SAFELINK_SERIAL_DEBUG

inline void debugBegin() {
  Serial.begin(115200);
  delay(50);
  Serial.println(F("[SLQ] debug on"));
}

inline void debugPrintln(const __FlashStringHelper* msg) {
  Serial.println(msg);
}

inline void debugStatus(const PanelStatus& st, bool relay_on) {
  static bool have_last = false;
  static PanelState last_state = PanelState::ARMED;
  static WarnLevel last_warn = WarnLevel::CLEAR;
  static uint8_t last_zone = 0;
  static bool last_link = false;
  static bool last_relay = false;
  static bool last_mute = false;
  static bool last_ack = false;

  if (have_last && st.state == last_state && st.warn == last_warn &&
      st.stop_zone == last_zone && st.link_lost == last_link &&
      relay_on == last_relay && st.buzzer_muted == last_mute &&
      st.warn_acked == last_ack) {
    return;
  }

  if (have_last && st.warn_acked && !last_ack) {
    Serial.print(F("[ack] warn="));
    Serial.println(StateMachine::warnName(st.warn));
  }
  if (have_last && st.buzzer_muted != last_mute) {
    Serial.print(F("[mute] buzzer="));
    Serial.println(st.buzzer_muted ? 0 : 1);
  }

  have_last = true;
  last_mute = st.buzzer_muted;
  last_ack = st.warn_acked;
  last_state = st.state;
  last_warn = st.warn;
  last_zone = st.stop_zone;
  last_link = st.link_lost;
  last_relay = relay_on;

  Serial.print(F("[SLQ] state="));
  Serial.print(StateMachine::stateName(st.state));
  Serial.print(F(" warn="));
  Serial.print(StateMachine::warnName(st.warn));
  Serial.print(F(" zone="));
  Serial.print(st.stop_zone);
  Serial.print(F(" link="));
  Serial.print(st.link_lost ? 1 : 0);
  Serial.print(F(" relay="));
  Serial.print(relay_on ? 1 : 0);
  Serial.print(F(" mute="));
  Serial.print(st.buzzer_muted ? 1 : 0);
  Serial.print(F(" ack="));
  Serial.println(st.warn_acked ? 1 : 0);
}

#else

inline void debugBegin() {}
inline void debugPrintln(const __FlashStringHelper*) {}
inline void debugStatus(const PanelStatus&, bool) {}

#endif
