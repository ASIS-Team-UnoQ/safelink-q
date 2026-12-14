#include "bridge_rpc.h"

// Prefer Arduino_RouterBridge on UNO Q. If the library is absent in a desktop
// lint environment, compile a no-op stub so the rest of the sketch stays valid.
#if __has_include(<Arduino_RouterBridge.h>)
#include <Arduino_RouterBridge.h>
#define SAFELINK_HAS_BRIDGE 1
#else
#define SAFELINK_HAS_BRIDGE 0
#endif

#if SAFELINK_HAS_BRIDGE
static StateMachine* g_sm = nullptr;

static String rpc_set_warn_level(String level) {
  if (!g_sm) return String("err");
  level.toUpperCase();
  if (level == "CLEAR") {
    g_sm->setWarnLevel(WarnLevel::CLEAR);
  } else if (level == "YELLOW") {
    g_sm->setWarnLevel(WarnLevel::YELLOW);
  } else if (level == "ORANGE") {
    g_sm->setWarnLevel(WarnLevel::ORANGE);
  } else if (level == "RED") {
    g_sm->setWarnLevel(WarnLevel::RED);
  } else {
    return String("bad_level");
  }
  return String("ok");
}

static String rpc_set_link_lost(bool lost) {
  if (!g_sm) return String("err");
  g_sm->setLinkLost(lost);
  return String("ok");
}

static String rpc_get_state() {
  if (!g_sm) return String("?");
  return String(StateMachine::stateName(g_sm->state()));
}

// 0 = no STOP, 1 = Z1 e-stop. 2/3 are reserved (Z2/Z3 no longer latch STOP).
static int rpc_get_stop_zone() {
  if (!g_sm) return 0;
  return static_cast<int>(g_sm->stopZone());
}
#endif

void BridgeRpc::begin(StateMachine* sm) {
  sm_ = sm;
#if SAFELINK_HAS_BRIDGE
  g_sm = sm;
  Bridge.begin();
  Bridge.provide("set_warn_level", rpc_set_warn_level);
  Bridge.provide("set_link_lost", rpc_set_link_lost);
  Bridge.provide("get_state", rpc_get_state);
  Bridge.provide("get_stop_zone", rpc_get_stop_zone);
#else
  (void)sm_;
#endif
}

void BridgeRpc::poll() {
  // RouterBridge is event-driven; nothing required each loop on current API.
}
