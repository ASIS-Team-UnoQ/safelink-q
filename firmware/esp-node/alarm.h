#pragma once

#include "warn_level.h"

//  CLEAR      green, silent
//  YELLOW     yellow, slow beep   (120 ms every 1000 ms)
//  ORANGE     orange, fast beep   (100 ms every 300 ms)
//  RED        red, continuous alarm
//  LINK LOST  blue blink + double chirp every 2 s (overrides WARN display)
//  BOOT       solid blue while Wi-Fi is connecting

class Alarm {
 public:
  void begin();
  void setLevel(WarnLevel level) { level_ = level; }
  void setLinkLost(bool lost) { linkLost_ = lost; }
  void setBooting(bool booting) { booting_ = booting; }
  void update();

 private:
  void rgb(uint8_t r, uint8_t g, uint8_t b);
  void tone(uint32_t freq);  // 0 = silent

  WarnLevel level_ = WarnLevel::CLEAR;
  bool linkLost_ = false;
  bool booting_ = true;
  uint32_t lastFreq_ = 0xFFFFFFFF;
};
