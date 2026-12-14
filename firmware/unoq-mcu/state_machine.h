#pragma once

#include <Arduino.h>

enum class PanelState : uint8_t {
  ARMED = 0,
  NORMAL,
  UYARI,
  STOP
};

enum class WarnLevel : uint8_t {
  CLEAR = 0,
  YELLOW,
  ORANGE,
  RED
};

struct PanelStatus {
  PanelState state;
  WarnLevel warn;
  uint8_t stop_zone;  // 0 = none, 1 = Z1 e-stop
  bool link_lost;
  bool buzzer_muted;  // Z3 toggle; cleared on entering STOP
  bool warn_acked;    // Z2 ack for the current warn level
};

class StateMachine {
 public:
  void begin();
  void update(bool estop, bool ack_pressed, bool mute_pressed,
              bool start_pressed, bool key_reset);

  void setWarnLevel(WarnLevel level);
  void setLinkLost(bool lost);

  PanelState state() const { return status_.state; }
  WarnLevel warn() const { return status_.warn; }
  uint8_t stopZone() const { return status_.stop_zone; }
  bool linkLost() const { return status_.link_lost; }
  const PanelStatus& status() const { return status_; }

  // Relay should be ON only in NORMAL or UYARI
  bool relayShouldBeOn() const;

  static const char* stateName(PanelState s);
  static const char* warnName(WarnLevel w);

 private:
  PanelStatus status_{};
  bool start_was_pressed_ = false;
  bool key_was_active_ = false;
  bool ack_was_pressed_ = false;
  bool mute_was_pressed_ = false;
};
