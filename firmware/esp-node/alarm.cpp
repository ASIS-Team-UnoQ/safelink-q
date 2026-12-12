#include "alarm.h"
#include "config.h"

#if ESP_ARDUINO_VERSION_MAJOR >= 3
static void buzzerAttach() { ledcAttachChannel(PIN_BUZZER, BUZZER_FREQ_HZ, 8, LEDC_CH_BUZZER); }
static void buzzerTone(uint32_t freq) { ledcWriteTone(PIN_BUZZER, freq); }
#else
static void buzzerAttach() {
  ledcSetup(LEDC_CH_BUZZER, BUZZER_FREQ_HZ, 8);
  ledcAttachPin(PIN_BUZZER, LEDC_CH_BUZZER);
}
static void buzzerTone(uint32_t freq) { ledcWriteTone(LEDC_CH_BUZZER, freq); }
#endif

void Alarm::begin() {
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_YELLOW, OUTPUT);
  pinMode(PIN_LED_GREEN, OUTPUT);
  buzzerAttach();
  tone(0);
  leds(false, false, false);
}

void Alarm::leds(bool red, bool yellow, bool green) {
  digitalWrite(PIN_LED_RED, red ? HIGH : LOW);
  digitalWrite(PIN_LED_YELLOW, yellow ? HIGH : LOW);
  digitalWrite(PIN_LED_GREEN, green ? HIGH : LOW);
}

void Alarm::tone(uint32_t freq) {
  if (freq == lastFreq_) return;
  lastFreq_ = freq;
  buzzerTone(freq);
}

static bool pulse(uint32_t now, uint32_t periodMs, uint32_t onMs) {
  return (now % periodMs) < onMs;
}

void Alarm::update() {
  const uint32_t now = millis();

  if (booting_) {
    leds(true, true, true);
    tone(0);
    return;
  }

  if (linkLost_) {
    leds(false, pulse(now, 500, 250), false);
    const uint32_t t = now % 2000;
    const bool chirp = (t < 80) || (t >= 160 && t < 240);
    tone(chirp ? BUZZER_LINK_FREQ_HZ : 0);
    return;
  }

  switch (level_) {
    case WarnLevel::CLEAR:
      leds(false, false, true);
      tone(0);
      break;
    case WarnLevel::YELLOW:
      leds(false, true, false);
      tone(pulse(now, 1000, 120) ? BUZZER_FREQ_HZ : 0);
      break;
    case WarnLevel::ORANGE:
      leds(true, true, false);
      tone(pulse(now, 300, 100) ? BUZZER_FREQ_HZ : 0);
      break;
    case WarnLevel::RED:
      leds(true, false, false);
      tone(BUZZER_FREQ_HZ);
      break;
  }
}
