#include "outputs.h"

#include "pins.h"

void Outputs::begin() {
  pinMode(PIN_RELAY, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_RGB_R, OUTPUT);
  pinMode(PIN_RGB_G, OUTPUT);
  pinMode(PIN_RGB_B, OUTPUT);
  setRelay(false);
  setRgb(0, 0, 0);
  digitalWrite(PIN_BUZZER, LOW);
}

void Outputs::setRelay(bool on) {
#if RELAY_ACTIVE_HIGH
  digitalWrite(PIN_RELAY, on ? HIGH : LOW);
#else
  digitalWrite(PIN_RELAY, on ? LOW : HIGH);
#endif
}

void Outputs::setRgb(uint8_t r, uint8_t g, uint8_t b) {
  // Common-cathode: HIGH = on (via 330R). Swap if common-anode.
  digitalWrite(PIN_RGB_R, r ? HIGH : LOW);
  digitalWrite(PIN_RGB_G, g ? HIGH : LOW);
  digitalWrite(PIN_RGB_B, b ? HIGH : LOW);
}

void Outputs::beepPattern(const PanelStatus& st) {
  const unsigned long now = millis();
  unsigned long period = 0;

  if (st.state == PanelState::STOP) {
    digitalWrite(PIN_BUZZER, HIGH);
    return;
  }
  if (st.buzzer_muted ||
      (st.warn_acked && st.state == PanelState::UYARI)) {
    digitalWrite(PIN_BUZZER, LOW);
    beep_phase_ = false;
    return;
  }
  if (st.link_lost) {
    period = 200;
  } else if (st.state == PanelState::UYARI) {
    if (st.warn == WarnLevel::RED) {
      digitalWrite(PIN_BUZZER, HIGH);
      return;
    }
    if (st.warn == WarnLevel::ORANGE) {
      period = 250;
    } else {
      period = 600;  // YELLOW
    }
  } else {
    digitalWrite(PIN_BUZZER, LOW);
    return;
  }

  if (now - last_beep_ms_ >= period) {
    last_beep_ms_ = now;
    beep_phase_ = !beep_phase_;
    digitalWrite(PIN_BUZZER, beep_phase_ ? HIGH : LOW);
  }
}

void Outputs::apply(const PanelStatus& st, bool relay_on) {
  setRelay(relay_on);

  switch (st.state) {
    case PanelState::ARMED:
      setRgb(0, 0, 1);  // blue
      break;
    case PanelState::NORMAL:
      setRgb(0, 1, 0);  // green
      break;
    case PanelState::UYARI:
      if (st.warn == WarnLevel::RED) {
        setRgb(1, 0, 0);
      } else if (st.warn == WarnLevel::ORANGE) {
        setRgb(1, 1, 0);
      } else {
        setRgb(1, 1, 0);  // yellow-ish
      }
      break;
    case PanelState::STOP:
      setRgb(1, 0, 0);
      break;
  }

  if (st.link_lost && st.state != PanelState::STOP) {
    // Flash blue on link lost
    if ((millis() / 200) % 2 == 0) {
      setRgb(0, 0, 1);
    }
  }

  beepPattern(st);
}
