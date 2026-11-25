#include "inputs.h"

#include "pins.h"

void DebouncedInput::begin(uint8_t pin) {
  pin_ = pin;
  pinMode(pin_, INPUT_PULLUP);
  const bool raw = digitalRead(pin_) == LOW;
  candidate_ = raw;
  published_ = raw;
  stable_since_ms_ = millis();
}

void DebouncedInput::update() {
  const bool raw = digitalRead(pin_) == LOW;
  const unsigned long now = millis();

  if (raw != candidate_) {
    candidate_ = raw;
    stable_since_ms_ = now;
    return;
  }

  if (candidate_ != published_ &&
      (now - stable_since_ms_) >= static_cast<unsigned long>(INPUT_DEBOUNCE_MS)) {
    published_ = candidate_;
  }
}
