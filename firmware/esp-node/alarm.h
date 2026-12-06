#pragma once

#include "warn_level.h"

class Alarm {
 public:
  void begin();
  void setLevel(WarnLevel level) { level_ = level; }
  void setLinkLost(bool lost) { linkLost_ = lost; }
  void setBooting(bool booting) { booting_ = booting; }
  void update();

 private:
  void rgb(uint8_t r, uint8_t g, uint8_t b);
  void tone(uint32_t freq);

  WarnLevel level_ = WarnLevel::CLEAR;
  bool linkLost_ = false;
  bool booting_ = true;
  uint32_t lastFreq_ = 0xFFFFFFFF;
};
