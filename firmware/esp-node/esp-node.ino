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
static bool g_benchMode = false;
static uint32_t g_lastWarnRxMs = 0;
static uint32_t g_clientSinceMs = 0;

static bool g_cameraOk = false;

static std::atomic<uint32_t> g_framesSent{0};
static std::atomic<uint32_t> g_framesFailed{0};
static std::atomic<uint32_t> g_lastFrameBytes{0};

static void cameraTask(void*) {
  TickType_t lastWake = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(FRAME_INTERVAL_MS));
    if (!NetLink::clientConnected()) continue;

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
    if (parseWarn(line, n, lvl, true)) {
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

static void updateLink(uint32_t now) {
  const bool joined = NetLink::clientConnected();
  if (joined && g_clientSinceMs == 0) {
    g_clientSinceMs = now;
    Serial.printf("[net] device joined hotspot (clients=%d, rssi=%d)\n", NetLink::clientCount(),
                  NetLink::clientRssi());
  } else if (!joined && g_clientSinceMs != 0) {
    g_clientSinceMs = 0;
    Serial.println("[net] no device on hotspot");
  }

  bool lost = !joined;
#if TERMINAL_KEEPALIVE_EXPECTED
  if (joined) {
    const uint32_t ref = g_lastWarnRxMs > g_clientSinceMs ? g_lastWarnRxMs : g_clientSinceMs;
    lost = (now - ref) > LINK_LOST_MS;
  }
#endif
  if (g_benchMode) lost = false;

  if (lost != g_linkLost) {
    g_linkLost = lost;
    Serial.printf("[link] %s\n", lost ? "LINK LOST" : "LINK OK");

    if (lost) applyLevel(WarnLevel::CLEAR, "link lost");
  }
  g_alarm.setLinkLost(lost);
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n[SLQ] SafeLink Q ESP32-CAM node, PROTOCOL v1");

  pinMode(PIN_STATUS_LED, OUTPUT);
  digitalWrite(PIN_STATUS_LED, HIGH);

  g_cameraOk = CameraNode::begin();
  g_alarm.begin();
  g_alarm.setBooting(true);
  g_alarm.update();

  if (!NetLink::begin()) {
    Serial.println("[SLQ] hotspot FAILED — check AP_PASSWORD; alarm + serial bench still work");
  }

  g_alarm.setBooting(false);

  if (g_cameraOk) {
    xTaskCreatePinnedToCore(cameraTask, "cam", 8192, nullptr, 1, nullptr, 0);
  } else {
    Serial.println("[SLQ] camera FAILED — heartbeat + alarm still running");
  }
}

void loop() {
  const uint32_t now = millis();

  WarnLevel lvl;
  const bool gotWarn = NetLink::pollWarn(lvl);
  if (gotWarn) g_lastWarnRxMs = now;
  updateLink(now);
  if (gotWarn && !g_linkLost) applyLevel(lvl, "udp");
  pollSerial();

  static uint32_t nextHb = 0;
  static uint32_t seq = 0;
  if ((int32_t)(now - nextHb) >= 0) {
    nextHb = now + HEARTBEAT_INTERVAL_MS;
    NetLink::sendHeartbeat(++seq);
  }

  g_alarm.update();

  digitalWrite(PIN_STATUS_LED, NetLink::clientConnected() ? LOW : ((now / 250) % 2));

#if SAFELINK_SERIAL_DEBUG
  static uint32_t nextStatus = 0;
  if ((int32_t)(now - nextStatus) >= 0) {
    nextStatus = now + 5000;
    Serial.printf("[status] clients=%d rssi=%d link=%s warn=%s cam=%s frames ok=%lu fail=%lu last=%luB q=%d hb=%lu\n",
                  NetLink::clientCount(), NetLink::clientRssi(), g_linkLost ? "LOST" : "OK", warnName(g_level),
                  g_cameraOk ? CameraNode::sensorName() : "FAILED",
                  (unsigned long)g_framesSent.load(), (unsigned long)g_framesFailed.load(),
                  (unsigned long)g_lastFrameBytes.load(), CameraNode::quality(), (unsigned long)seq);
  }
#endif

  delay(5);
}
