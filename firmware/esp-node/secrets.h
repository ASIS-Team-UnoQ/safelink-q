#pragma once

// Pulls in the local, gitignored wifi_secrets.h with a clear error if missing.
#if __has_include("wifi_secrets.h")
#include "wifi_secrets.h"
#else
#error "Missing wifi_secrets.h: copy wifi_secrets.h.example to wifi_secrets.h and fill it in (never commit it)."
#endif

#ifndef TERMINAL_IP
#error "wifi_secrets.h is from an older template: add TERMINAL_IP (see wifi_secrets.h.example)."
#endif
#ifndef USE_STATIC_IP
#define USE_STATIC_IP 0
#endif
#ifndef NODE_ID
#define NODE_ID "forklift-1"
#endif
