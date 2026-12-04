#include "device_info.h"
#include <WiFi.h>
#include "config.h"
#include <esp_timer.h>
void deviceInfoJson(JsonDocument &doc){
  JsonObject o=doc.to<JsonObject>();
  o["chip_model"]=ESP.getChipModel();o["cpu_mhz"]=ESP.getCpuFreqMHz();
  o["heap_free"]=ESP.getFreeHeap();o["heap_total"]=ESP.getHeapSize();
  o["flash_size"]=ESP.getFlashChipSize();o["firmware"]=FW_VERSION;
  o["wifi_mac"]=WiFi.macAddress();o["ble"]=true;
  o["uptime_ms"]=(uint64_t)(esp_timer_get_time()/1000ULL);
}