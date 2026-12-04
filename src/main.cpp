#include <Arduino.h>
#include <WiFi.h>
#include <LittleFS.h>
#include <Preferences.h>
#include "config.h"
#include "wifi_scanner.h"
#include "ble_scanner.h"
#include "web_server.h"
AppSettings settings;
static bool startAccessPoint() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(false);
  bool ok = WiFi.softAP(settings.ssid.c_str(), settings.password.c_str(), 1, false, 4);
  if (ok) Serial.printf("AP ready: %s at %s\n", settings.ssid.c_str(), WiFi.softAPIP().toString().c_str());
  return ok;
}
void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\nESP MURDER booting");
  loadSettings(settings);
  if (!LittleFS.begin(true)) Serial.println("LittleFS mount failed");
  wifiScannerBegin();
  bleScannerBegin();
  if (!startAccessPoint()) Serial.println("AP start failed; reboot required");
  webServerBegin(&settings);
  startWifiScan();
}
void loop() {
  wifiScannerTick();
  webServerLoop();
  delay(5);
}
