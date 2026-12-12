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
static std::atomic<uint32_t> g_framesStale{0};
static std::atomic<uint32_t> g_statFrames{0};
static std::atomic<uint32_t> g_statEncodeUs{0};
static std::atomic<uint32_t> g_statWaitUs{0};
static std::atomic<uint32_t> g_statBytes{0};

static SemaphoreHandle_t g_sendLock = nullptr;
static uint32_t g_lastSentSeq = 0;
static std::atomic<uint32_t> g_nextGrabMs{0};

static void waitForFrameSlot() {
  if (FRAME_INTERVAL_MS == 0) return;
  for (;;) {
    const uint32_t now = millis();
    uint32_t slot = g_nextGrabMs.load();
    if ((int32_t)(now - slot) < 0) {
      vTaskDelay(pdMS_TO_TICKS(slot - now));
      continue;
    }
    if (g_nextGrabMs.compare_exchange_weak(slot, now + FRAME_INTERVAL_MS)) return;
  }
}

static void encoderTask(void*) {
  for (;;) {
    if (!NetLink::clientConnected()) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    waitForFrameSlot();

    CameraNode::Frame f;
    if (!CameraNode::grab(f)) {
      g_framesFailed++;
      vTaskDelay(1);
      continue;
    }

    bool sent = false;
    bool stale = false;
    if (f.len <= JPEG_MAX_BYTES) {
      xSemaphoreTake(g_sendLock, portMAX_DELAY);
      if (f.seq > g_lastSentSeq) {
        sent = NetLink::sendFrame(f.data, f.len);
        if (sent) g_lastSentSeq = f.seq;
      } else {
        stale = true;
      }
      xSemaphoreGive(g_sendLock);
    }

    if (sent) {
      g_framesSent++;
      g_statFrames++;
      g_statEncodeUs += f.encodeUs;
      g_statWaitUs += f.waitUs;
      g_statBytes += f.len;
    } else if (stale) {
      g_framesStale++;
    } else {
      g_framesFailed++;
    }
    CameraNode::tuneQuality(f.len);
    CameraNode::release(f);
    vTaskDelay(1);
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
    g_sendLock = xSemaphoreCreateMutex();
    for (int i = 0; i < ENCODER_TASKS; i++) {
      char name[8];
      snprintf(name, sizeof(name), "enc%d", i);
      xTaskCreatePinnedToCore(encoderTask, name, 12288, nullptr, 1, nullptr, i % 2);
    }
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
    static uint32_t lastStatusMs = 0;
    const uint32_t frames = g_statFrames.exchange(0);
    const uint32_t encUs = g_statEncodeUs.exchange(0);
    const uint32_t waitUs = g_statWaitUs.exchange(0);
    const uint32_t bytes = g_statBytes.exchange(0);
    const uint32_t spanMs = lastStatusMs ? now - lastStatusMs : 5000;
    lastStatusMs = now;
    const float fps = spanMs ? frames * 1000.0f / spanMs : 0.0f;
    Serial.printf("[status] clients=%d rssi=%d link=%s warn=%s cam=%s fps=%.1f enc=%lums wait=%lums size=%luB q=%d sent=%lu fail=%lu stale=%lu hb=%lu\n",
                  NetLink::clientCount(), NetLink::clientRssi(), g_linkLost ? "LOST" : "OK",
                  warnName(g_level), g_cameraOk ? CameraNode::sensorName() : "FAILED", fps,
                  (unsigned long)(frames ? encUs / frames / 1000 : 0),
                  (unsigned long)(frames ? waitUs / frames / 1000 : 0),
                  (unsigned long)(frames ? bytes / frames : 0), CameraNode::quality(),
                  (unsigned long)g_framesSent.load(), (unsigned long)g_framesFailed.load(),
                  (unsigned long)g_framesStale.load(), (unsigned long)seq);
  }
#endif

  delay(5);
}
