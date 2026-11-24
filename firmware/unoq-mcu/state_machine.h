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
  uint8_t stop_zone;  // 0 = none, 1..3
  bool link_lost;
};

class StateMachine {
 public:
  void begin();
  void update(bool estop1, bool estop2, bool estop3, bool start_pressed,
              bool key_reset);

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

  uint8_t firstPressedZone(bool z1, bool z2, bool z3) const;
};
