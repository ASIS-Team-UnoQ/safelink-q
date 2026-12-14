#pragma once

#define UDP_TX_PORT 5005
#define UDP_RX_PORT 5006

#define HEARTBEAT_INTERVAL_MS 300

#define AP_IP "192.168.4.1"
#define AP_SUBNET "255.255.255.0"
#define AP_DHCP_LEASE_START "192.168.4.10"
#define AP_CHANNEL 6
#define AP_MAX_CLIENTS 4

// 0 = as fast as possible; set e.g. 100 to cap at ~10 fps if Wi-Fi gets overloaded.
#define FRAME_INTERVAL_MS 0
#define ENCODER_TASKS 2
// YUV422 skips the RGB->YCbCr step in the JPEG encoder; falls back to RGB565 if the sensor refuses.
#define CAM_TRY_YUV422 0
#define JPEG_QUALITY_START 55
#define JPEG_QUALITY_MIN 25
#define JPEG_QUALITY_MAX 65
#define JPEG_TARGET_BYTES 14000
#define JPEG_MAX_BYTES 60000

// FRAMESIZE_QVGA = 320x240 (PROTOCOL v1). FRAMESIZE_HQVGA = 240x176: ~45% fewer pixels, faster encode.
#ifndef CAM_FRAME_SIZE
#define CAM_FRAME_SIZE FRAMESIZE_QVGA
#endif

#define CAM_VFLIP 0
#define CAM_HMIRROR 0

// Set to 1 once main.py re-sends WARN_* every ~300 ms.
#ifndef TERMINAL_KEEPALIVE_EXPECTED
#define TERMINAL_KEEPALIVE_EXPECTED 0
#endif
#define LINK_LOST_MS 1000

// GPIO 12 is a boot strap pin, keep it free.
#define PIN_BUZZER 13
// 4-leg RGB LED, one 330R per colour leg.
#define PIN_RGB_R 14
#define PIN_RGB_G 2
#define PIN_RGB_B 15
// 1 = common anode: long leg -> 3V3 (not 5V), a colour lights when its pin is LOW.
// 0 = common cathode: long leg -> GND, a colour lights when its pin is HIGH.
#define RGB_COMMON_ANODE 1
#define PIN_STATUS_LED 33

// LEDC channels 0/1 belong to the camera clock, don't use them.
#define LEDC_CH_BUZZER 4
#define LEDC_CH_R 2
#define LEDC_CH_G 3
#define LEDC_CH_B 6
#define LEDC_RGB_FREQ 5000
#define LEDC_RGB_BITS 8

#define BUZZER_FREQ_HZ 2700
#define BUZZER_LINK_FREQ_HZ 1800

#ifndef SAFELINK_SERIAL_DEBUG
#define SAFELINK_SERIAL_DEBUG 1
#endif
