// SDC2 build: the ESP32 core's HTTPUpdateServer (same setup(server, path, user, pass) API). It writes the image to
// the other OTA slot, so a failed or interrupted upload leaves the running firmware alone.
#pragma once
#include <HTTPUpdateServer.h>

using ESP8266HTTPUpdateServer = HTTPUpdateServer;
