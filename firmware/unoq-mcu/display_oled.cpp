#include "display_oled.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>

#include "pins.h"

static Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

bool DisplayOled::begin() {
  Wire.begin();
  ok_ = display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR);
  if (!ok_) {
    return false;
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.display();
  return true;
}

void DisplayOled::showHello() {
  if (!ok_) return;
  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextSize(1);
  display.println(F("SafeLink Q"));
  display.println(F("UNO Q Panel"));
  display.println(F("hello"));
  display.display();
}

void DisplayOled::render(const PanelStatus& st) {
  if (!ok_) return;
  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextSize(1);
  display.println(F("SafeLink Q"));

  display.setTextSize(2);
  display.println(StateMachine::stateName(st.state));

  display.setTextSize(1);
  if (st.state == PanelState::STOP) {
    display.print(F("STOP · Zone "));
    display.println(st.stop_zone);
  } else if (st.state == PanelState::UYARI) {
    display.print(F("WARN "));
    display.print(StateMachine::warnName(st.warn));
    if (st.warn_acked) {
      display.print(F(" ACK"));
    }
    display.println();
  } else if (st.state == PanelState::ARMED) {
    display.println(F("Press START"));
  } else {
    display.println(F("OK"));
  }

  if (st.link_lost && st.state != PanelState::STOP) {
    display.println(F("LINK LOST"));
  }

  if (st.buzzer_muted && st.state != PanelState::STOP) {
    display.println(F("MUTE"));
  }

  display.display();
}
