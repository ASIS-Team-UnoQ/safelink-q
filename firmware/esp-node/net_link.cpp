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

// Raw sockets: WiFiUDP splits packets at 1460 bytes, but each JPEG must be one datagram.
static int makeTxSocket() {
  int fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (fd < 0) Serial.printf("[net] socket() failed errno=%d\n", errno);
  return fd;
}

bool begin() {
  WiFi.mode(WIFI_AP);

  IPAddress apIp, mask, leaseStart;
  apIp.fromString(AP_IP);
  mask.fromString(AP_SUBNET);
  leaseStart.fromString(AP_DHCP_LEASE_START);

  if (!WiFi.softAPConfig(apIp, apIp, mask, leaseStart)) {
    Serial.println("[net] softAPConfig failed");
  }
  if (!WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, 0, AP_MAX_CLIENTS)) {
    Serial.println("[net] softAP start FAILED");
    return false;
  }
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

  Serial.printf("[net] hotspot ssid=%s ip=%s ch=%d -> terminal %s:%d, listen :%d\n", AP_SSID,
                WiFi.softAPIP().toString().c_str(), AP_CHANNEL, TERMINAL_IP, UDP_TX_PORT,
                UDP_RX_PORT);
  return true;
}

bool clientConnected() { return WiFi.softAPgetStationNum() > 0; }
int clientCount() { return WiFi.softAPgetStationNum(); }
String localIp() { return WiFi.softAPIP().toString(); }

int clientRssi() {
  wifi_sta_list_t list = {};
  if (esp_wifi_ap_get_sta_list(&list) != ESP_OK || list.num == 0) return 0;
  return list.sta[0].rssi;
}

static bool sendTo(int fd, const void* data, size_t len) {
  if (fd < 0 || !clientConnected()) return false;
  int n = sendto(fd, data, len, 0, (sockaddr*)&s_terminal, sizeof(s_terminal));
  return n == (int)len;
}

bool sendFrame(const uint8_t* data, size_t len) {
  if (len < 2 || data[0] != 0xFF || data[1] != 0xD8) return false;
  return sendTo(s_frameSock, data, len);
}

bool sendHeartbeat(uint32_t seq) {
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
    if (n <= 0) break;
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

}
