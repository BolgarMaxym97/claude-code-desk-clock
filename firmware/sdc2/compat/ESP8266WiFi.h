// SDC2 build: the ESP32 core's WiFi under the ESP8266 header name, so upstream includes stay unchanged.
#pragma once
#include <WiFi.h>

#ifndef ENC_TYPE_NONE
#define ENC_TYPE_NONE WIFI_AUTH_OPEN
#endif
// The ESP32 core has no separate wrong-password status: a failed authentication ends in WL_CONNECT_FAILED.
#ifndef WL_WRONG_PASSWORD
#define WL_WRONG_PASSWORD WL_CONNECT_FAILED
#endif
