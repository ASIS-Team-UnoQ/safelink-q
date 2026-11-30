/*
 * SafeLink Q — ESP32-CAM forklift node firmware (Role A)
 *
 * Board:   AI Thinker ESP32-CAM (PSRAM on), camera RHYX M21-45 (GC2145)
 * Core:    arduino-esp32 (Boards Manager "esp32" by Espressif)
 * Libs:    none beyond the core (esp32-camera ships with it)
 *
 * PROTOCOL v1 (docs/PROTOCOL.md):
 *   node -> terminal  UDP 5005  QVGA JPEG (one per datagram) + JSON hb ~300 ms
 *   terminal -> node  UDP 5006  WARN_CLEAR | WARN_YELLOW | WARN_ORANGE | WARN_RED
 *
 * Safety: WARN_* only drives local LED/buzzer. Wi-Fi is NOT a stop path;
 * the e-stop is wired on the UNO Q panel.
 *
 * Setup: copy wifi_secrets.h.example -> wifi_secrets.h (gitignored).
 * Bench test: Serial Monitor 115200, type RED / ORANGE / YELLOW / CLEAR,
 *             BENCH toggles "ignore link lost" for testing without Wi-Fi.
 */

#include "alarm.h"
#include "camera_node.h"
#include "config.h"
#include "net_link.h"
#include "secrets.h"
#include "warn_level.h"

#include <atomic>

static Alarm g_alarm;

static WarnLevel g_level = WarnLevel::CLEAR;
static bool g_linkLost = false;
static bool g_benchMode = false;  // Serial "BENCH": ignore link lost
static uint32_t g_lastWarnRxMs = 0;
static uint32_t g_wifiUpSinceMs = 0;

static bool g_cameraOk = false;
// Written by the camera task, read by loop() for the status line.
static std::atomic<uint32_t> g_framesSent{0};
static std::atomic<uint32_t> g_framesFailed{0};
static std::atomic<uint32_t> g_lastFrameBytes{0};

// ---------------------------------------------------------------------------
// Camera task: capture -> (software) JPEG -> UDP 5005.
// Runs separately so JPEG encoding never stalls the buzzer/heartbeat timing.
// ---------------------------------------------------------------------------
static void cameraTask(void*) {
  TickType_t lastWake = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(FRAME_INTERVAL_MS));
    if (!NetLink::wifiUp()) continue;

    uint8_t* jpg = nullptr;
    size_t len = 0;
    if (!CameraNode::grabJpeg(&jpg, &len)) {
      g_framesFailed++;
      continue;
    }
    if (len <= JPEG_MAX_BYTES && NetLink::sendFrame(jpg, len)) {
      g_framesSent++;
    } else {
      g_framesFailed++;
    }
    g_lastFrameBytes = len;
    CameraNode::release();
    CameraNode::tuneQuality(len);
  }
}

// ---------------------------------------------------------------------------
// Serial bench commands
// ---------------------------------------------------------------------------
static void applyLevel(WarnLevel level, const char* source) {
  if (level != g_level) {
    Serial.printf("[warn] %s -> %s (%s)\n", warnName(g_level), warnName(level), source);
  }
  g_level = level;
  g_alarm.setLevel(level);
}

static void pollSerial() {
  static char line[32];
  static size_t n = 0;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c != '\n' && c != '\r') {
      if (n < sizeof(line) - 1) line[n++] = (char)toupper((unsigned char)c);
      continue;
    }
    if (n == 0) continue;
    line[n] = '\0';
    WarnLevel lvl;
    if (parseWarn(line, n, lvl, /*allowShort=*/true)) {
      applyLevel(lvl, "serial");
    } else if (strcmp(line, "BENCH") == 0) {
      g_benchMode = !g_benchMode;
      Serial.printf("[bench] ignore link lost = %d\n", g_benchMode);
    } else {
      Serial.printf("[serial] unknown '%s' (try RED, ORANGE, YELLOW, CLEAR, BENCH)\n", line);
    }
    n = 0;
  }
}

// ---------------------------------------------------------------------------
// Link watchdog
// ---------------------------------------------------------------------------
static void updateLink(uint32_t now) {
  const bool wifi = NetLink::wifiUp();
  if (wifi && g_wifiUpSinceMs == 0) {
    g_wifiUpSinceMs = now;
    Serial.printf("[net] Wi-Fi up, ip=%s rssi=%d\n", NetLink::localIp().c_str(), NetLink::rssi());
  } else if (!wifi && g_wifiUpSinceMs != 0) {
    g_wifiUpSinceMs = 0;
    Serial.println("[net] Wi-Fi down");
  }

  bool lost = !wifi;
#if TERMINAL_KEEPALIVE_EXPECTED
  if (wifi) {
    const uint32_t ref = g_lastWarnRxMs > g_wifiUpSinceMs ? g_lastWarnRxMs : g_wifiUpSinceMs;
    lost = (now - ref) > LINK_LOST_MS;
  }
#endif
  if (g_benchMode) lost = false;

  if (lost != g_linkLost) {
    g_linkLost = lost;
    Serial.printf("[link] %s\n", lost ? "LINK LOST" : "LINK OK");
    // Last WARN is stale once the link is gone; the terminal re-sends on return.
    if (lost) applyLevel(WarnLevel::CLEAR, "link lost");
  }
  g_alarm.setLinkLost(lost);
}

// ---------------------------------------------------------------------------

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n[SLQ] SafeLink Q ESP32-CAM node, PROTOCOL v1");

  pinMode(PIN_STATUS_LED, OUTPUT);
  digitalWrite(PIN_STATUS_LED, HIGH);  // active LOW: off

  g_cameraOk = CameraNode::begin();  // before LEDC users: camera owns timer 0
  g_alarm.begin();
  g_alarm.setBooting(true);
  g_alarm.update();

  NetLink::begin();

  // Wait up to 15 s for Wi-Fi so the first frames are not dropped, but keep
  // going without it — the alarm and serial bench commands still work.
  const uint32_t t0 = millis();
  while (!NetLink::wifiUp() && millis() - t0 < 15000) {
    digitalWrite(PIN_STATUS_LED, (millis() / 250) % 2);
    delay(50);
  }
  g_alarm.setBooting(false);

  if (g_cameraOk) {
    // Core 0 next to Wi-Fi (higher priority) so loop() on core 1 stays smooth.
    xTaskCreatePinnedToCore(cameraTask, "cam", 8192, nullptr, 1, nullptr, 0);
  } else {
    Serial.println("[SLQ] camera FAILED — heartbeat + alarm still running");
  }
}

void loop() {
  const uint32_t now = millis();

  // Terminal -> node WARN_*
  WarnLevel lvl;
  const bool gotWarn = NetLink::pollWarn(lvl);
  if (gotWarn) g_lastWarnRxMs = now;
  updateLink(now);  // a fresh WARN can end LINK LOST before we apply it
  if (gotWarn && !g_linkLost) applyLevel(lvl, "udp");
  pollSerial();

  // Node -> terminal heartbeat
  static uint32_t nextHb = 0;
  static uint32_t seq = 0;
  if ((int32_t)(now - nextHb) >= 0) {
    nextHb = now + HEARTBEAT_INTERVAL_MS;
    NetLink::sendHeartbeat(++seq);
  }

  g_alarm.update();

  // On-board red LED: solid = Wi-Fi up, blinking = not connected
  digitalWrite(PIN_STATUS_LED, NetLink::wifiUp() ? LOW : ((now / 250) % 2));

#if SAFELINK_SERIAL_DEBUG
  static uint32_t nextStatus = 0;
  if ((int32_t)(now - nextStatus) >= 0) {
    nextStatus = now + 5000;
    Serial.printf("[status] wifi=%d link=%s warn=%s cam=%s frames ok=%lu fail=%lu last=%luB q=%d hb=%lu\n",
                  NetLink::wifiUp(), g_linkLost ? "LOST" : "OK", warnName(g_level),
                  g_cameraOk ? CameraNode::sensorName() : "FAILED",
                  (unsigned long)g_framesSent.load(), (unsigned long)g_framesFailed.load(),
                  (unsigned long)g_lastFrameBytes.load(), CameraNode::quality(), (unsigned long)seq);
  }
#endif

  delay(5);
}
