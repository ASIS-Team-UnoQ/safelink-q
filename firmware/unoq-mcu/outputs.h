#pragma once

#include "state_machine.h"

class Outputs {
 public:
  void begin();
  void apply(const PanelStatus& st, bool relay_on);

 private:
  void setRelay(bool on);
  void setRgb(uint8_t r, uint8_t g, uint8_t b);
  void beepPattern(const PanelStatus& st);

  unsigned long last_beep_ms_ = 0;
  bool beep_phase_ = false;
};
