#pragma once

#if __has_include("wifi_secrets.h")
#include "wifi_secrets.h"
#else
#error "Missing wifi_secrets.h: copy wifi_secrets.h.example to wifi_secrets.h and fill it in (never commit it)."
#endif

#if !defined(AP_SSID) || !defined(AP_PASSWORD) || !defined(TERMINAL_IP)
#error "wifi_secrets.h is from an older template: it needs AP_SSID, AP_PASSWORD and TERMINAL_IP (see wifi_secrets.h.example)."
#endif

static_assert(sizeof(AP_PASSWORD) - 1 >= 8 && sizeof(AP_PASSWORD) - 1 <= 63,
              "AP_PASSWORD must be 8..63 characters, or the hotspot will not start");

#ifndef NODE_ID
#define NODE_ID "forklift-1"
#endif
