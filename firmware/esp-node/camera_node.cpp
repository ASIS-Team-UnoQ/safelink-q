#include "camera_node.h"

#include <esp_camera.h>
#include <esp_timer.h>
#include <img_converters.h>

#include <atomic>

#include "config.h"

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
static const char* s_mode = "RGB565 + software JPEG";
static std::atomic<int> s_quality{JPEG_QUALITY_START};
static SemaphoreHandle_t s_grabLock = nullptr;
static uint32_t s_seq = 0;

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
  c.frame_size = CAM_FRAME_SIZE;
  c.jpeg_quality = 12;
  c.fb_count = ENCODER_TASKS + 1;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  return c;
}

static void applyOrientation() {
  sensor_t* s = esp_camera_sensor_get();
  if (!s) return;
  if (s->set_vflip) s->set_vflip(s, CAM_VFLIP);
  if (s->set_hmirror) s->set_hmirror(s, CAM_HMIRROR);
}

// GC2145 has no hardware JPEG: start in RGB565, switch to JPEG only if the sensor supports it.
bool begin() {
  if (!psramFound()) {
    Serial.println("[cam] PSRAM not found — enable PSRAM in board settings "
                   "(AI Thinker ESP32-CAM preset does this)");
    return false;
  }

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

  if (jpegCapable) {
    esp_camera_deinit();
    cfg = makeConfig(PIXFORMAT_JPEG);
    err = esp_camera_init(&cfg);
    if (err != ESP_OK) {
      Serial.printf("[cam] JPEG re-init failed 0x%x\n", err);
      return false;
    }
    s_nativeJpeg = true;
    s_mode = "native JPEG";
  } else if (CAM_TRY_YUV422) {
    esp_camera_deinit();
    cfg = makeConfig(PIXFORMAT_YUV422);
    bool ok = esp_camera_init(&cfg) == ESP_OK;
    if (ok) {
      camera_fb_t* fb = esp_camera_fb_get();
      ok = fb && fb->format == PIXFORMAT_YUV422;
      if (fb) esp_camera_fb_return(fb);
    }
    if (ok) {
      s_mode = "YUV422 + software JPEG";
    } else {
      esp_camera_deinit();
      cfg = makeConfig(PIXFORMAT_RGB565);
      if (esp_camera_init(&cfg) != ESP_OK) {
        Serial.println("[cam] RGB565 re-init failed");
        return false;
      }
    }
  }

  s_grabLock = xSemaphoreCreateMutex();
  applyOrientation();
  sensor_t* sz = esp_camera_sensor_get();
  const int w = sz ? resolution[sz->status.framesize].width : 0;
  const int h = sz ? resolution[sz->status.framesize].height : 0;
  Serial.printf("[cam] sensor=%s mode=%s %dx%d\n", s_name, s_mode, w, h);

  for (int i = 0; i < 3; i++) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (fb) esp_camera_fb_return(fb);
  }
  return true;
}

const char* sensorName() { return s_name; }
bool nativeJpeg() { return s_nativeJpeg; }
int quality() { return s_quality.load(); }

bool grab(Frame& f) {
  f = Frame();
  const int64_t t0 = esp_timer_get_time();
  xSemaphoreTake(s_grabLock, portMAX_DELAY);
  camera_fb_t* fb = esp_camera_fb_get();
  if (fb) f.seq = ++s_seq;
  xSemaphoreGive(s_grabLock);
  if (!fb) return false;
  const int64_t t1 = esp_timer_get_time();
  f.waitUs = (uint32_t)(t1 - t0);

  if (s_nativeJpeg) {
    f.fb = fb;
    f.data = fb->buf;
    f.len = fb->len;
    return true;
  }

  uint8_t* jpg = nullptr;
  size_t n = 0;
  const bool ok = frame2jpg(fb, (uint8_t)s_quality.load(), &jpg, &n);
  esp_camera_fb_return(fb);
  f.encodeUs = (uint32_t)(esp_timer_get_time() - t1);
  if (!ok || !jpg) {
    free(jpg);
    return false;
  }
  f.sw = jpg;
  f.data = jpg;
  f.len = n;
  return true;
}

void release(Frame& f) {
  if (f.fb) esp_camera_fb_return(f.fb);
  free(f.sw);
  f = Frame();
}

void tuneQuality(size_t lastLen) {
  if (s_nativeJpeg) return;
  int q = s_quality.load();
  if (lastLen > JPEG_TARGET_BYTES) q -= 5;
  else if (lastLen < JPEG_TARGET_BYTES / 2) q += 5;
  s_quality.store(constrain(q, JPEG_QUALITY_MIN, JPEG_QUALITY_MAX));
}

}
