#include "web_server.h"
#include <WiFi.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <ESPAsyncWebServer.h>
#include <AsyncJson.h>
#include <ArduinoJson.h>
#include <esp_timer.h>
#include "wifi_scanner.h"
#include "ble_scanner.h"
#include "device_info.h"
#include "config.h"
static AsyncWebServer server(WEB_PORT);
static AppSettings *cfg=nullptr;
static uint32_t lastAutoScan=0;
static Preferences prefs;
void loadSettings(AppSettings &s){
  prefs.begin("espmurder",true);s.ssid=prefs.getString("ssid",DEFAULT_AP_SSID);s.password=prefs.getString("pass",DEFAULT_AP_PASSWORD);s.refreshMs=prefs.getUShort("refresh",5000);prefs.end();
  if(s.ssid.length()<1||s.ssid.length()>32)s.ssid=DEFAULT_AP_SSID;
  if(s.password.length()<8||s.password.length()>63)s.password=DEFAULT_AP_PASSWORD;
  if(s.refreshMs<2000||s.refreshMs>60000)s.refreshMs=5000;
}
void saveSettings(){
  if(!cfg)return;prefs.begin("espmurder",false);prefs.putString("ssid",cfg->ssid);prefs.putString("pass",cfg->password);prefs.putUShort("refresh",cfg->refreshMs);prefs.end();
}
static void sendJson(AsyncWebServerRequest *r,JsonDocument &d,int code=200){String s;serializeJson(d,s);r->send(code,"application/json",s);}
static bool validSsid(const String &s){return s.length()>=1&&s.length()<=32&&s.indexOf('\n')<0&&s.indexOf('\r')<0;}
static bool validPass(const String &s){return s.length()>=8&&s.length()<=63;}
void webServerBegin(AppSettings *settings){
  cfg=settings;
  server.on("/",HTTP_GET,[](AsyncWebServerRequest *r){if(LittleFS.exists("/index.html"))r->send(LittleFS,"/index.html","text/html; charset=utf-8");else r->send(503,"text/plain","Dashboard filesystem missing; upload LittleFS image.");});
  server.on("/api/status",HTTP_GET,[](AsyncWebServerRequest *r){JsonDocument d;d["ok"]=true;d["uptime_ms"]=(uint64_t)(esp_timer_get_time()/1000ULL);d["ap_ssid"]=cfg->ssid;d["refresh_ms"]=cfg->refreshMs;d["ap_ip"]=WiFi.softAPIP().toString();d["wifi_connected_clients"]=WiFi.softAPgetStationNum();d["wifi_scan_running"]=wifiScanRunning();d["ble_scan_running"]=bleScanRunning();d["firmware"]=FW_VERSION;sendJson(r,d);});
  server.on("/api/wifi",HTTP_GET,[](AsyncWebServerRequest *r){if(r->hasParam("scan")&&r->getParam("scan")->value()=="1")startWifiScan();JsonDocument d,t;d["ok"]=true;d["scanning"]=wifiScanRunning();wifiScanJson(t);JsonArray a=d["networks"].to<JsonArray>();for(JsonVariantConst v:t.as<JsonArrayConst>())a.add(v);sendJson(r,d);});
  server.on("/api/ble",HTTP_GET,[](AsyncWebServerRequest *r){if(r->hasParam("scan")&&r->getParam("scan")->value()=="1")startBleScan();JsonDocument d,t;d["ok"]=true;d["scanning"]=bleScanRunning();bleScanJson(t);JsonArray a=d["devices"].to<JsonArray>();for(JsonVariantConst v:t.as<JsonArrayConst>())a.add(v);sendJson(r,d);});
  server.on("/api/device",HTTP_GET,[](AsyncWebServerRequest *r){JsonDocument d;deviceInfoJson(d);sendJson(r,d);});
  server.on("/api/signal",HTTP_GET,[](AsyncWebServerRequest *r){if(r->hasParam("bssid"))setSignalTarget(r->getParam("bssid")->value());JsonDocument d;signalJson(d);sendJson(r,d);});
  auto *h=new AsyncCallbackJsonWebHandler("/api/settings",[](AsyncWebServerRequest *r,JsonVariant &j){
    if(!j.is<JsonObject>()){r->send(400,"application/json","{\"ok\":false,\"error\":\"Expected JSON object\"}");return;}
    JsonObjectConst o=j.as<JsonObjectConst>();
    if((o.containsKey("ssid")&&!o["ssid"].is<const char*>())||(o.containsKey("password")&&!o["password"].is<const char*>())){r->send(400,"application/json","{\"ok\":false,\"error\":\"SSID and password must be strings\"}");return;}
    String ss=o["ssid"].is<const char*>()?String(o["ssid"].as<const char*>()):cfg->ssid;
    String pw=o["password"].is<const char*>()?String(o["password"].as<const char*>()):cfg->password;if(!pw.length())pw=cfg->password;
    uint32_t rf=cfg->refreshMs;if(o.containsKey("refresh_ms")){if(!o["refresh_ms"].is<uint32_t>()){r->send(400,"application/json","{\"ok\":false,\"error\":\"refresh_ms must be integer\"}");return;}rf=o["refresh_ms"].as<uint32_t>();}
    if(!validSsid(ss)||!validPass(pw)||rf<2000||rf>60000){r->send(400,"application/json","{\"ok\":false,\"error\":\"Invalid SSID, password, or refresh interval\"}");return;}
    bool changed=ss!=cfg->ssid||pw!=cfg->password;cfg->ssid=ss;cfg->password=pw;cfg->refreshMs=(uint16_t)rf;saveSettings();
    if(changed){WiFi.softAPdisconnect(true);WiFi.softAP(cfg->ssid.c_str(),cfg->password.c_str(),1,false,4);}
    r->send(200,"application/json","{\"ok\":true,\"reconnect_required\":true}");
  });server.addHandler(h);
  server.on("/api/restart",HTTP_POST,[](AsyncWebServerRequest *r){r->send(200,"application/json","{\"ok\":true}");delay(150);ESP.restart();});
  server.on("/api/reset",HTTP_POST,[](AsyncWebServerRequest *r){cfg->ssid=DEFAULT_AP_SSID;cfg->password=DEFAULT_AP_PASSWORD;cfg->refreshMs=5000;saveSettings();r->send(200,"application/json","{\"ok\":true}");delay(250);ESP.restart();});
  server.onNotFound([](AsyncWebServerRequest *r){r->send(404,"application/json","{\"ok\":false,\"error\":\"Not found\"}");});server.begin();
}
void webServerLoop(){if(cfg&&!wifiScanRunning()&&millis()-lastAutoScan>=cfg->refreshMs){lastAutoScan=millis();startWifiScan();}}
