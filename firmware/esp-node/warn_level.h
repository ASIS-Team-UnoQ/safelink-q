#pragma once

#include <Arduino.h>

enum class WarnLevel : uint8_t { CLEAR = 0, YELLOW, ORANGE, RED };

inline const char* warnName(WarnLevel w) {
  switch (w) {
    case WarnLevel::YELLOW: return "YELLOW";
    case WarnLevel::ORANGE: return "ORANGE";
    case WarnLevel::RED:    return "RED";
    default:                return "CLEAR";
  }
}

// Parses PROTOCOL v1 commands: exactly WARN_CLEAR | WARN_YELLOW | WARN_ORANGE |
// WARN_RED (surrounding whitespace / CR / LF ignored). Case-sensitive on purpose:
// no aliases on the wire. allowShort=true additionally accepts CLEAR/RED/...
// (used only for Serial Monitor bench tests).
inline bool parseWarn(const char* buf, size_t len, WarnLevel& out, bool allowShort = false) {
  while (len > 0 && isspace((unsigned char)buf[0])) { buf++; len--; }
  while (len > 0 && isspace((unsigned char)buf[len - 1])) { len--; }

  struct Entry { const char* name; WarnLevel level; };
  static const Entry kTable[] = {
    {"WARN_CLEAR", WarnLevel::CLEAR},
    {"WARN_YELLOW", WarnLevel::YELLOW},
    {"WARN_ORANGE", WarnLevel::ORANGE},
    {"WARN_RED", WarnLevel::RED},
  };
  for (const Entry& e : kTable) {
    const char* name = e.name;
    size_t n = strlen(name);
    if (len == n && memcmp(buf, name, n) == 0) { out = e.level; return true; }
    if (allowShort && len == n - 5 && memcmp(buf, name + 5, n - 5) == 0) {
      out = e.level;
      return true;
    }
  }
  return false;
}
