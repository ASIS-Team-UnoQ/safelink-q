#pragma once

#include <Arduino.h>

// Active-low input with stable-time debounce (INPUT_DEBOUNCE_MS).
class DebouncedInput {
 public:
  void begin(uint8_t pin);
  void update();
  bool pressed() const { return published_; }

 private:
  uint8_t pin_ = 0;
  bool candidate_ = false;
  bool published_ = false;
  unsigned long stable_since_ms_ = 0;
};
