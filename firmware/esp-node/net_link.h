#pragma once

#include <Arduino.h>

#include "warn_level.h"

// Wi-Fi STA + raw lwIP UDP sockets.
//
// Raw sockets instead of WiFiUDP on purpose: WiFiUDP flushes its TX buffer
// every 1460 bytes, which would split one JPEG into several datagrams. The
// terminal expects exactly one JPEG per datagram (starts FF D8), so we use
// sendto() and let IP fragmentation carry the ~10-15 KB frame.
namespace NetLink {

void begin();
bool wifiUp();
String localIp();
int rssi();

// Node -> terminal, UDP 5005. Safe to call from different tasks (one socket each).
bool sendFrame(const uint8_t* data, size_t len);  // camera task
bool sendHeartbeat(uint32_t seq);                 // main loop

// Terminal -> node, UDP 5006. Drains all pending datagrams; returns true if at
// least one valid WARN_* arrived (newest one in `level`).
bool pollWarn(WarnLevel& level);

}  // namespace NetLink
