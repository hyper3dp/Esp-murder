#include "wifi_scanner.h"
#include <WiFi.h>
#include "config.h"
struct WifiRecord { String ssid,bssid,security; int32_t rssi,channel; };
static WifiRecord records[40];
static size_t recordCount=0, historyCount=0, historyPos=0;
static bool running=false;
static uint32_t startedAt=0;
static String selectedBssid;
static int history[SIGNAL_HISTORY_MAX], strongest=-127, weakest=0;
static String authName(wifi_auth_mode_t a) {
  switch(a) {
    case WIFI_AUTH_OPEN:return "Open"; case WIFI_AUTH_WEP:return "WEP";
    case WIFI_AUTH_WPA_PSK:return "WPA"; case WIFI_AUTH_WPA2_PSK:return "WPA2";
    case WIFI_AUTH_WPA_WPA2_PSK:return "WPA/WPA2";
    case WIFI_AUTH_WPA2_ENTERPRISE:return "WPA2 Enterprise";
    case WIFI_AUTH_WPA3_PSK:return "WPA3";
    case WIFI_AUTH_WPA2_WPA3_PSK:return "WPA2/WPA3";
    default:return "Unknown";
  }
}
void wifiScannerBegin(){WiFi.scanDelete();}
bool wifiScanRunning(){return running;}
void startWifiScan(){
  if(running)return;
  int16_t r=WiFi.scanNetworks(true,true,false,300);
  if(r==WIFI_SCAN_RUNNING){running=true;startedAt=millis();}
}
void wifiScannerTick(){
  if(!running)return;
  int16_t n=WiFi.scanComplete();
  if(n==WIFI_SCAN_RUNNING && millis()-startedAt<WIFI_SCAN_TIMEOUT_MS)return;
  if(n>=0){
    recordCount=min((size_t)n,(size_t)40);
    for(size_t i=0;i<recordCount;i++) records[i]={WiFi.SSID(i),WiFi.BSSIDstr(i),authName(WiFi.encryptionType(i)),WiFi.RSSI(i),WiFi.channel(i)};
    for(size_t i=0;i<recordCount;i++)for(size_t j=i+1;j<recordCount;j++)if(records[j].rssi>records[i].rssi){WifiRecord t=records[i];records[i]=records[j];records[j]=t;}
    for(size_t i=0;i<recordCount;i++)if(selectedBssid.length()&&records[i].bssid.equalsIgnoreCase(selectedBssid)){
      int v=records[i].rssi;history[historyPos]=v;historyPos=(historyPos+1)%SIGNAL_HISTORY_MAX;
      if(historyCount<SIGNAL_HISTORY_MAX)historyCount++;
      strongest=max(strongest,v);weakest=historyCount==1?v:min(weakest,v);break;
    }
  } else if(n==WIFI_SCAN_FAILED || millis()-startedAt>=WIFI_SCAN_TIMEOUT_MS)recordCount=0;
  WiFi.scanDelete();running=false;
}
JsonArray wifiScanJson(JsonDocument &doc){
  JsonArray a=doc.to<JsonArray>();
  for(size_t i=0;i<recordCount;i++){JsonObject o=a.add<JsonObject>();o["ssid"]=records[i].ssid.length()?records[i].ssid:"<hidden>";o["bssid"]=records[i].bssid;o["rssi"]=records[i].rssi;o["channel"]=records[i].channel;o["security"]=records[i].security;}
  return a;
}
void setSignalTarget(const String &b){if(selectedBssid.equalsIgnoreCase(b))return;selectedBssid=b;historyCount=historyPos=0;strongest=-127;weakest=0;}
JsonObject signalJson(JsonDocument &doc){
  JsonObject o=doc.to<JsonObject>();o["target"]=selectedBssid;o["scanning"]=running;
  if(historyCount){o["strongest"]=strongest;o["weakest"]=weakest;}else{o["strongest"]=nullptr;o["weakest"]=nullptr;}
  JsonArray a=o["readings"].to<JsonArray>();size_t start=(historyPos+SIGNAL_HISTORY_MAX-historyCount)%SIGNAL_HISTORY_MAX;
  for(size_t i=0;i<historyCount;i++)a.add(history[(start+i)%SIGNAL_HISTORY_MAX]);return o;
}