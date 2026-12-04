#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
void wifiScannerBegin();
void wifiScannerTick();
JsonArray wifiScanJson(JsonDocument &doc);
bool wifiScanRunning();
void startWifiScan();
void setSignalTarget(const String &bssid);
JsonObject signalJson(JsonDocument &doc);
