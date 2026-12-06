#pragma once

#include <Arduino.h>

namespace CameraNode {
bool begin();
const char* sensorName();
bool nativeJpeg();

bool grabJpeg(uint8_t** out, size_t* len);
void release();

void tuneQuality(size_t lastLen);
int quality();

}
