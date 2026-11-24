#pragma once

#include "state_machine.h"

class DisplayOled {
 public:
  bool begin();
  void showHello();
  void render(const PanelStatus& st);

 private:
  bool ok_ = false;
};
