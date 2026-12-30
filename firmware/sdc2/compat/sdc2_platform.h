// SDC2 build: ESP32 equivalents of the ESP8266-only ESP.* calls used by the firmware.
#pragma once
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_mac.h>
#include <esp_random.h>
#include <esp_system.h>

namespace sdc2 {

inline uint32_t random32() { return esp_random(); }  // hardware RNG (true random while the radio is on)

// Like ESP.getChipId() on the ESP8266: the low 24 bits of the factory MAC.
inline uint32_t chipId() {
    uint8_t m[6] = {};
    esp_efuse_mac_get_default(m);
    return uint32_t(m[3]) << 16 | uint32_t(m[4]) << 8 | m[5];
}

inline uint32_t maxFreeBlock() { return heap_caps_get_largest_free_block(MALLOC_CAP_8BIT); }

// The last reset as the ESP8266 rst_reason code that the crash-loop guard (nextCrashCount) understands:
// 0 power-on, 1 hardware watchdog, 2 exception, 3 software watchdog, 4 software restart, 6 external reset.
inline int resetReasonEsp8266() {
    switch (esp_reset_reason()) {
        case ESP_RST_PANIC: return 2;
        case ESP_RST_INT_WDT:
        case ESP_RST_WDT: return 1;
        case ESP_RST_TASK_WDT: return 3;
        case ESP_RST_SW: return 4;
        case ESP_RST_DEEPSLEEP: return 5;
        case ESP_RST_EXT: return 6;
        default: return 0;  // power-on, brown-out, unknown
    }
}

inline const char *resetReasonText() {
    switch (esp_reset_reason()) {
        case ESP_RST_POWERON: return "Power On";
        case ESP_RST_EXT: return "External System";
        case ESP_RST_SW: return "Software/System restart";
        case ESP_RST_PANIC: return "Exception";
        case ESP_RST_INT_WDT: return "Interrupt Watchdog";
        case ESP_RST_TASK_WDT: return "Task Watchdog";
        case ESP_RST_WDT: return "Hardware Watchdog";
        case ESP_RST_DEEPSLEEP: return "Deep-Sleep Wake";
        case ESP_RST_BROWNOUT: return "Brownout";
        default: return "Unknown";
    }
}

}  // namespace sdc2
