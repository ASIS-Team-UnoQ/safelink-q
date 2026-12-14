#include "state_machine.h"

void StateMachine::begin() {
  status_.state = PanelState::ARMED;
  status_.warn = WarnLevel::CLEAR;
  status_.stop_zone = 0;
  status_.link_lost = false;
  status_.buzzer_muted = false;
  status_.warn_acked = false;
  start_was_pressed_ = false;
  key_was_active_ = false;
  ack_was_pressed_ = false;
  mute_was_pressed_ = false;
}

bool StateMachine::relayShouldBeOn() const {
  return status_.state == PanelState::NORMAL ||
         status_.state == PanelState::UYARI;
}

void StateMachine::setWarnLevel(WarnLevel level) {
  // Bridge resyncs the same level every second; only a real change re-arms ack.
  if (level != status_.warn || level == WarnLevel::CLEAR) {
    status_.warn_acked = false;
  }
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

void StateMachine::update(bool estop, bool ack_pressed, bool mute_pressed,
                          bool start_pressed, bool key_reset) {
  const bool ack_edge = ack_pressed && !ack_was_pressed_;
  const bool mute_edge = mute_pressed && !mute_was_pressed_;
  ack_was_pressed_ = ack_pressed;
  mute_was_pressed_ = mute_pressed;

  // Z1 e-stop always wins — latch STOP, cut relay path
  if (estop) {
    if (status_.state != PanelState::STOP) {
      status_.buzzer_muted = false;
      status_.warn_acked = false;
    }
    status_.state = PanelState::STOP;
    status_.stop_zone = 1;
    return;
  }

  // STOP must stay audible: ack/mute are ignored until KEY RESET.
  if (status_.state != PanelState::STOP) {
    if (mute_edge) {
      status_.buzzer_muted = !status_.buzzer_muted;
    }
    if (ack_edge && status_.state == PanelState::UYARI) {
      status_.warn_acked = true;
    }
  }

  if (status_.state == PanelState::STOP) {
    // KEY RESET edge: leave STOP → ARMED (relay stays off until START)
    if (key_reset && !key_was_active_) {
      status_.state = PanelState::ARMED;
      status_.stop_zone = 0;
      status_.warn = WarnLevel::CLEAR;
      status_.warn_acked = false;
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
