#include "state_machine.h"

void StateMachine::begin() {
  status_.state = PanelState::ARMED;
  status_.warn = WarnLevel::CLEAR;
  status_.stop_zone = 0;
  status_.link_lost = false;
  start_was_pressed_ = false;
  key_was_active_ = false;
}

uint8_t StateMachine::firstPressedZone(bool z1, bool z2, bool z3) const {
  if (z1) return 1;
  if (z2) return 2;
  if (z3) return 3;
  return 0;
}

bool StateMachine::relayShouldBeOn() const {
  return status_.state == PanelState::NORMAL ||
         status_.state == PanelState::UYARI;
}

void StateMachine::setWarnLevel(WarnLevel level) {
  status_.warn = level;
  if (status_.state == PanelState::STOP || status_.state == PanelState::ARMED) {
    return;
  }
  if (level == WarnLevel::CLEAR) {
    status_.state = PanelState::NORMAL;
  } else {
    status_.state = PanelState::UYARI;
  }
}

void StateMachine::setLinkLost(bool lost) { status_.link_lost = lost; }

void StateMachine::update(bool estop1, bool estop2, bool estop3,
                          bool start_pressed, bool key_reset) {
  const uint8_t zone = firstPressedZone(estop1, estop2, estop3);

  // E-stop always wins — latch STOP, cut relay path
  if (zone != 0) {
    status_.state = PanelState::STOP;
    status_.stop_zone = zone;
    return;
  }

  if (status_.state == PanelState::STOP) {
    // KEY RESET edge: leave STOP → ARMED (relay stays off until START)
    if (key_reset && !key_was_active_) {
      status_.state = PanelState::ARMED;
      status_.stop_zone = 0;
      status_.warn = WarnLevel::CLEAR;
    }
    key_was_active_ = key_reset;
    start_was_pressed_ = start_pressed;
    return;
  }

  key_was_active_ = key_reset;

  if (status_.state == PanelState::ARMED) {
    if (start_pressed && !start_was_pressed_) {
      status_.state = PanelState::NORMAL;
      status_.warn = WarnLevel::CLEAR;
    }
    start_was_pressed_ = start_pressed;
    return;
  }

  // NORMAL or UYARI — warn level already applied via setWarnLevel
  if (status_.warn == WarnLevel::CLEAR) {
    status_.state = PanelState::NORMAL;
  } else {
    status_.state = PanelState::UYARI;
  }
  start_was_pressed_ = start_pressed;
}

const char* StateMachine::stateName(PanelState s) {
  switch (s) {
    case PanelState::ARMED:
      return "ARMED";
    case PanelState::NORMAL:
      return "NORMAL";
    case PanelState::UYARI:
      return "UYARI";
    case PanelState::STOP:
      return "STOP";
  }
  return "?";
}

const char* StateMachine::warnName(WarnLevel w) {
  switch (w) {
    case WarnLevel::CLEAR:
      return "CLEAR";
    case WarnLevel::YELLOW:
      return "YELLOW";
    case WarnLevel::ORANGE:
      return "ORANGE";
    case WarnLevel::RED:
      return "RED";
  }
  return "?";
}
