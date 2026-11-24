#pragma once

#include "state_machine.h"

// Arduino UNO Q: Linux ↔ MCU via Arduino Router / Bridge RPC.
// Do not open Serial1 /ttyHS1 for app traffic.

class BridgeRpc {
 public:
  // Registers providers; safe to call even if Bridge lib missing at edit time.
  void begin(StateMachine* sm);
  void poll();  // optional pump if required by platform

 private:
  StateMachine* sm_ = nullptr;
};
