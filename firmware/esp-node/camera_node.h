#pragma once

#include <Arduino.h>
#include <esp_camera.h>

namespace CameraNode {

struct Frame {
  camera_fb_t* fb = nullptr;
  uint8_t* sw = nullptr;
  const uint8_t* data = nullptr;
  size_t len = 0;
  uint32_t seq = 0;
  uint32_t waitUs = 0;
  uint32_t encodeUs = 0;
};

bool begin();
const char* sensorName();
bool nativeJpeg();

bool grab(Frame& f);
void release(Frame& f);

void tuneQuality(size_t lastLen);
int quality();

}
