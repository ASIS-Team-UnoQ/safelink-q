#include "camera_node.h"

#include <esp_camera.h>
#include <img_converters.h>

#include "config.h"

// AI-Thinker ESP32-CAM pin map
#define CAM_PIN_PWDN 32
#define CAM_PIN_RESET -1
#define CAM_PIN_XCLK 0
#define CAM_PIN_SIOD 26
#define CAM_PIN_SIOC 27
#define CAM_PIN_D7 35
#define CAM_PIN_D6 34
#define CAM_PIN_D5 39
#define CAM_PIN_D4 36
#define CAM_PIN_D3 21
#define CAM_PIN_D2 19
#define CAM_PIN_D1 18
#define CAM_PIN_D0 5
#define CAM_PIN_VSYNC 25
#define CAM_PIN_HREF 23
#define CAM_PIN_PCLK 22

namespace CameraNode {

static bool s_nativeJpeg = false;
static const char* s_name = "unknown";
static int s_quality = JPEG_QUALITY_START;

static camera_fb_t* s_fb = nullptr;   // held while a native JPEG is being sent
static uint8_t* s_swJpeg = nullptr;   // heap buffer from frame2jpg()

static camera_config_t makeConfig(pixformat_t fmt) {
  camera_config_t c = {};
  c.pin_pwdn = CAM_PIN_PWDN;
  c.pin_reset = CAM_PIN_RESET;
  c.pin_xclk = CAM_PIN_XCLK;
  c.pin_sccb_sda = CAM_PIN_SIOD;
  c.pin_sccb_scl = CAM_PIN_SIOC;
  c.pin_d7 = CAM_PIN_D7;
  c.pin_d6 = CAM_PIN_D6;
  c.pin_d5 = CAM_PIN_D5;
  c.pin_d4 = CAM_PIN_D4;
  c.pin_d3 = CAM_PIN_D3;
  c.pin_d2 = CAM_PIN_D2;
  c.pin_d1 = CAM_PIN_D1;
  c.pin_d0 = CAM_PIN_D0;
  c.pin_vsync = CAM_PIN_VSYNC;
  c.pin_href = CAM_PIN_HREF;
  c.pin_pclk = CAM_PIN_PCLK;
  c.xclk_freq_hz = 20000000;
  c.ledc_timer = LEDC_TIMER_0;
  c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = fmt;
  c.frame_size = FRAMESIZE_QVGA;  // 320x240 — PROTOCOL v1 / docs/lanes.md
  c.jpeg_quality = 12;            // native JPEG only (lower = better, 0..63)
  c.fb_count = 2;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;  // always the newest frame, no queue
  return c;
}

static void applyOrientation() {
  sensor_t* s = esp_camera_sensor_get();
  if (!s) return;
  if (s->set_vflip) s->set_vflip(s, CAM_VFLIP);
  if (s->set_hmirror) s->set_hmirror(s, CAM_HMIRROR);
}

bool begin() {
  if (!psramFound()) {
    Serial.println("[cam] PSRAM not found — enable PSRAM in board settings "
                   "(AI Thinker ESP32-CAM preset does this)");
    return false;
  }

  // Pass 1: RGB565 works on every supported sensor. Use it to identify the sensor.
  camera_config_t cfg = makeConfig(PIXFORMAT_RGB565);
  esp_err_t err = esp_camera_init(&cfg);
  if (err != ESP_OK) {
    Serial.printf("[cam] init failed 0x%x (check ribbon cable / power)\n", err);
    return false;
  }

  sensor_t* s = esp_camera_sensor_get();
  camera_sensor_info_t* info = s ? esp_camera_sensor_get_info(&s->id) : nullptr;
  if (info) s_name = info->name;
  const bool jpegCapable = info && info->support_jpeg;

  // Pass 2: sensors with a hardware JPEG encoder get re-initialised in JPEG mode.
  if (jpegCapable) {
    esp_camera_deinit();
    cfg = makeConfig(PIXFORMAT_JPEG);
    err = esp_camera_init(&cfg);
    if (err != ESP_OK) {
      Serial.printf("[cam] JPEG re-init failed 0x%x\n", err);
      return false;
    }
    s_nativeJpeg = true;
  }

  applyOrientation();
  Serial.printf("[cam] sensor=%s mode=%s QVGA\n", s_name,
                s_nativeJpeg ? "native JPEG" : "RGB565 + software JPEG");

  // Some sensors (GC2145 included) return dark/garbage first frames.
  for (int i = 0; i < 3; i++) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (fb) esp_camera_fb_return(fb);
  }
  return true;
}

const char* sensorName() { return s_name; }
bool nativeJpeg() { return s_nativeJpeg; }
int quality() { return s_quality; }

bool grabJpeg(uint8_t** out, size_t* len) {
  release();  // defensive: never leak a previous frame

  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) return false;

  if (s_nativeJpeg) {
    s_fb = fb;
    *out = fb->buf;
    *len = fb->len;
    return true;
  }

  uint8_t* jpg = nullptr;
  size_t jpgLen = 0;
  const bool ok = frame2jpg(fb, (uint8_t)s_quality, &jpg, &jpgLen);
  esp_camera_fb_return(fb);  // raw frame no longer needed
  if (!ok || !jpg) {
    if (jpg) free(jpg);
    return false;
  }
  s_swJpeg = jpg;
  *out = jpg;
  *len = jpgLen;
  return true;
}

void release() {
  if (s_fb) {
    esp_camera_fb_return(s_fb);
    s_fb = nullptr;
  }
  if (s_swJpeg) {
    free(s_swJpeg);
    s_swJpeg = nullptr;
  }
}

void tuneQuality(size_t lastLen) {
  if (s_nativeJpeg) return;
  if (lastLen > JPEG_TARGET_BYTES && s_quality > JPEG_QUALITY_MIN) {
    s_quality -= 5;
  } else if (lastLen < JPEG_TARGET_BYTES / 2 && s_quality < JPEG_QUALITY_MAX) {
    s_quality += 5;
  }
  if (s_quality < JPEG_QUALITY_MIN) s_quality = JPEG_QUALITY_MIN;
  if (s_quality > JPEG_QUALITY_MAX) s_quality = JPEG_QUALITY_MAX;
}

}
