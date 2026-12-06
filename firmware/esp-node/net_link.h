#pragma once

#include <Arduino.h>

#include "warn_level.h"

namespace NetLink {
bool begin();
bool clientConnected();
int clientCount();
String localIp();
int clientRssi();

bool sendFrame(const uint8_t* data, size_t len);
bool sendHeartbeat(uint32_t seq);

bool pollWarn(WarnLevel& level);

}
