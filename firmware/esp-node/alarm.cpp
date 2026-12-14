#include "alarm.h"
#include "config.h"

#if ESP_ARDUINO_VERSION_MAJOR >= 3
static void pwmAttach(uint8_t pin, uint32_t freq, uint8_t bits, uint8_t ch) {
  ledcAttachChannel(pin, freq, bits, ch);
}
static void pwmWrite(uint8_t pin, uint8_t, uint32_t duty) { ledcWrite(pin, duty); }
static void pwmTone(uint8_t pin, uint8_t, uint32_t freq) { ledcWriteTone(pin, freq); }
#else
static void pwmAttach(uint8_t pin, uint32_t freq, uint8_t bits, uint8_t ch) {
  ledcSetup(ch, freq, bits);
  ledcAttachPin(pin, ch);
}
static void pwmWrite(uint8_t, uint8_t ch, uint32_t duty) { ledcWrite(ch, duty); }
static void pwmTone(uint8_t, uint8_t ch, uint32_t freq) { ledcWriteTone(ch, freq); }
#endif

void Alarm::begin() {
  pwmAttach(PIN_RGB_R, LEDC_RGB_FREQ, LEDC_RGB_BITS, LEDC_CH_R);
  pwmAttach(PIN_RGB_G, LEDC_RGB_FREQ, LEDC_RGB_BITS, LEDC_CH_G);
  pwmAttach(PIN_RGB_B, LEDC_RGB_FREQ, LEDC_RGB_BITS, LEDC_CH_B);
  pwmAttach(PIN_BUZZER, BUZZER_FREQ_HZ, 8, LEDC_CH_BUZZER);
  tone(0);
  rgb(0, 0, 0);
}

// 0 = off, 255 = full brightness, for either LED type.
void Alarm::rgb(uint8_t r, uint8_t g, uint8_t b) {
#if RGB_COMMON_ANODE
  r = 255 - r;
  g = 255 - g;
  b = 255 - b;
#endif
  pwmWrite(PIN_RGB_R, LEDC_CH_R, r);
  pwmWrite(PIN_RGB_G, LEDC_CH_G, g);
  pwmWrite(PIN_RGB_B, LEDC_CH_B, b);
}

void Alarm::tone(uint32_t freq) {
  if (freq == lastFreq_) return;
  lastFreq_ = freq;
  pwmTone(PIN_BUZZER, LEDC_CH_BUZZER, freq);
}

static bool pulse(uint32_t now, uint32_t periodMs, uint32_t onMs) {
  return (now % periodMs) < onMs;
}

void Alarm::update() {
  const uint32_t now = millis();

  if (booting_) {
    rgb(255, 255, 255);  // white: all three legs work
    tone(0);
    return;
  }

  if (linkLost_) {
    rgb(0, 0, pulse(now, 500, 250) ? 255 : 0);  // blinking blue
    const uint32_t t = now % 2000;
    const bool chirp = (t < 80) || (t >= 160 && t < 240);
    tone(chirp ? BUZZER_LINK_FREQ_HZ : 0);
    return;
  }

  switch (level_) {
    case WarnLevel::CLEAR:
      rgb(0, 255, 0);
      tone(0);
      break;
    case WarnLevel::YELLOW:
      rgb(255, 160, 0);
      tone(pulse(now, 1000, 120) ? BUZZER_FREQ_HZ : 0);
      break;
    case WarnLevel::ORANGE:
      rgb(255, 50, 0);
      tone(pulse(now, 300, 100) ? BUZZER_FREQ_HZ : 0);
      break;
    case WarnLevel::RED:
      rgb(255, 0, 0);
      tone(BUZZER_FREQ_HZ);
      break;
  }
}
