#pragma once
#include <Arduino.h>
static constexpr char FW_VERSION[] = "1.0.0";
static constexpr char DEFAULT_AP_SSID[] = "ESP-MURDER";
static constexpr char DEFAULT_AP_PASSWORD[] = "crowhunter";
static constexpr uint16_t WEB_PORT = 80;
static constexpr uint32_t WIFI_SCAN_TIMEOUT_MS = 15000;
static constexpr uint32_t BLE_SCAN_SECONDS = 4;
static constexpr size_t SIGNAL_HISTORY_MAX = 60;
struct AppSettings {
  String ssid = DEFAULT_AP_SSID;
  String password = DEFAULT_AP_PASSWORD;
  uint16_t refreshMs = 5000;
};
