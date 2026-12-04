#include "ble_scanner.h"
#include <NimBLEDevice.h>
#include "config.h"
struct BleRecord { String name, address, adv; int rssi; };
static BleRecord records[32];
static size_t count = 0;
static volatile bool running = false;
static NimBLEScan *scanner = nullptr;
class ScanCallbacks : public NimBLEScanCallbacks {
  void onResult(const NimBLEAdvertisedDevice *d) override {
    String addr = d->getAddress().toString().c_str();
    String name = d->haveName() ? String(d->getName().c_str()) : String("");
    int slot = -1;
    for (size_t i = 0; i < count; ++i) if (records[i].address == addr) { slot = (int)i; break; }
    if (slot < 0 && count < 32) slot = (int)count++;
    if (slot >= 0) {
      records[slot].address = addr; records[slot].name = name; records[slot].rssi = d->getRSSI();
      records[slot].adv = String("payload ") + String(d->getPayloadLength()) + " bytes";
    }
  }
  void onScanEnd(const NimBLEScanResults &, int) override { running = false; }
};
static ScanCallbacks callbacks;
void bleScannerBegin() {
  NimBLEDevice::init(""); scanner = NimBLEDevice::getScan();
  scanner->setScanCallbacks(&callbacks, false); scanner->setActiveScan(false);
  scanner->setInterval(100); scanner->setWindow(80);
}
bool bleScanRunning() { return running; }
void startBleScan() {
  if (!scanner || running) return;
  count = 0; running = true;
  if (!scanner->start(BLE_SCAN_SECONDS * 1000, false, true)) running = false;
}
JsonArray bleScanJson(JsonDocument &doc) {
  JsonArray a = doc.to<JsonArray>();
  for (size_t i = 0; i < count; ++i) {
    JsonObject o = a.add<JsonObject>(); o["name"] = records[i].name.length() ? records[i].name : "Unavailable";
    o["address"] = records[i].address; o["rssi"] = records[i].rssi; o["advertisement"] = records[i].adv;
  }
  return a;
}
