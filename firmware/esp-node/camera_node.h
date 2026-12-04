#pragma once

#include <Arduino.h>

// Camera on the AI-Thinker ESP32-CAM.
//
// RHYX M21-45 = GC2145 sensor, which has NO hardware JPEG encoder. We capture
// QVGA RGB565 and JPEG-encode in software (frame2jpg). If a JPEG-capable sensor
// (OV2640 / OV3660 / OV5640) is detected instead, the driver is re-initialised
// in native JPEG mode automatically.
namespace CameraNode {

bool begin();
const char* sensorName();
bool nativeJpeg();

// Captures the newest frame and returns a JPEG in *out / *len.
// Call release() after sending. Returns false on capture/encode failure.
bool grabJpeg(uint8_t** out, size_t* len);
void release();

// Adaptive quality (software encoder only) — feed back the last size.
void tuneQuality(size_t lastLen);
int quality();

}  // namespace CameraNode
