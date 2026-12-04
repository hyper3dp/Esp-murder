#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
void bleScannerBegin();
void startBleScan();
bool bleScanRunning();
JsonArray bleScanJson(JsonDocument &doc);
