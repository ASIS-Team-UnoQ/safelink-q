#include "net_link.h"

#include <WiFi.h>
#include <esp_wifi.h>
#include <lwip/sockets.h>

#include "config.h"
#include "secrets.h"

namespace NetLink {

static int s_frameSock = -1;
static int s_hbSock = -1;
static int s_rxSock = -1;
static sockaddr_in s_terminal = {};

static int makeTxSocket() {
  int fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (fd < 0) Serial.printf("[net] socket() failed errno=%d\n", errno);
  return fd;
}

void begin() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // WIFI_PS_NONE: modem sleep adds 100+ ms latency
  WiFi.setAutoReconnect(true);

#if USE_STATIC_IP
  IPAddress ip, gw, mask;
  ip.fromString(NODE_IP);
  gw.fromString(NODE_GATEWAY);
  mask.fromString(NODE_SUBNET);
  if (!WiFi.config(ip, gw, mask)) Serial.println("[net] static IP config failed");
#endif

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  esp_wifi_set_ps(WIFI_PS_NONE);

  s_terminal.sin_family = AF_INET;
  s_terminal.sin_port = htons(UDP_TX_PORT);
  inet_aton(TERMINAL_IP, &s_terminal.sin_addr);

  s_frameSock = makeTxSocket();
  s_hbSock = makeTxSocket();

  s_rxSock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (s_rxSock >= 0) {
    sockaddr_in local = {};
    local.sin_family = AF_INET;
    local.sin_port = htons(UDP_RX_PORT);
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(s_rxSock, (sockaddr*)&local, sizeof(local)) != 0) {
      Serial.printf("[net] bind UDP %d failed errno=%d\n", UDP_RX_PORT, errno);
    }
  }

  Serial.printf("[net] STA ssid=%s -> terminal %s:%d, listen :%d\n", WIFI_SSID,
                TERMINAL_IP, UDP_TX_PORT, UDP_RX_PORT);
}

bool wifiUp() { return WiFi.status() == WL_CONNECTED; }
String localIp() { return WiFi.localIP().toString(); }
int rssi() { return WiFi.RSSI(); }

static bool sendTo(int fd, const void* data, size_t len) {
  if (fd < 0 || !wifiUp()) return false;
  int n = sendto(fd, data, len, 0, (sockaddr*)&s_terminal, sizeof(s_terminal));
  return n == (int)len;
}

bool sendFrame(const uint8_t* data, size_t len) {
  if (len < 2 || data[0] != 0xFF || data[1] != 0xD8) return false;  // PROTOCOL: JPEG only
  return sendTo(s_frameSock, data, len);
}

bool sendHeartbeat(uint32_t seq) {
  // Exactly the PROTOCOL v1 example fields.
  char buf[128];
  int n = snprintf(buf, sizeof(buf),
                   "{\"type\":\"hb\",\"node_id\":\"%s\",\"seq\":%lu,\"ts_ms\":%lu}",
                   NODE_ID, (unsigned long)seq, (unsigned long)millis());
  if (n <= 0 || n >= (int)sizeof(buf)) return false;
  return sendTo(s_hbSock, buf, (size_t)n);
}

bool pollWarn(WarnLevel& level) {
  if (s_rxSock < 0) return false;
  bool got = false;
  char buf[64];
  for (;;) {
    sockaddr_in from = {};
    socklen_t fromLen = sizeof(from);
    int n = recvfrom(s_rxSock, buf, sizeof(buf), MSG_DONTWAIT, (sockaddr*)&from, &fromLen);
    if (n <= 0) break;  // EWOULDBLOCK: nothing more queued
    WarnLevel parsed;
    if (parseWarn(buf, (size_t)n, parsed)) {
      level = parsed;
      got = true;
    } else {
#if SAFELINK_SERIAL_DEBUG
      Serial.printf("[net] ignored %d-byte datagram on :%d (not a WARN_* command)\n", n,
                    UDP_RX_PORT);
#endif
    }
  }
  return got;
}

}  // namespace NetLink
