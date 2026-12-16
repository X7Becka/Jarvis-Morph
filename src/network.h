#include <atomic>
#pragma once
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <Preferences.h>
#include <WebServer.h>
#include <esp_wifi.h>

Preferences storage;
String deviceKey,ssid,password,setupPass;
WebServer web(80);
bool portal=false, webReady=false;
uint32_t portalUntil, retryTime;
bool linked(){return !portal && deviceKey.length()==64 && WiFi.status()==WL_CONNECTED;}
void startStation(){
  if(portal)web.stop();
  portal=false;
  WiFi.softAPdisconnect(true);
  if(!ssid.length())return;
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  esp_wifi_set_bandwidth(WIFI_IF_STA,WIFI_BW_HT20);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid.c_str(),password.c_str());
  retryTime=millis()+20000;
}
bool saveNetwork(String name,String secret){
  if(name.length()<1 || name.length()>32 || secret.length()>63 || (secret.length() && secret.length()<8))return false;
  if(storage.putString("ssid",name)!=name.length() || storage.putString("pass",secret)!=secret.length())return false;
  ssid=name; password=secret; return true;
}
void startPortal(){
  char code[13];
  snprintf(code,sizeof(code),"%06u%06u",esp_random()%1000000,esp_random()%1000000);
  setupPass=code;
  WiFi.mode(WIFI_AP);
  if(!WiFi.softAP("Jarvis-Cube",code))return;
  portal=true;
  portalUntil=millis()+180000;
  if(!webReady){
    web.on("/",HTTP_GET,[]{
      web.send(200,"text/html; charset=utf-8",R"HTML(<!doctype html><meta name="viewport" content="width=device-width, initial-scale=1"><style>body{font:18px system-ui;background:#081929;color:white;padding:6%}input,button{display:block;font:inherit;margin:12px 0;padding:10px;width:100%;box-sizing:border-box}button{background:#75edf1}</style><h1>Jarvis</h1><form action="/join" method="post">Сеть Wi-Fi 2,4 ГГц<input name="ssid" required maxlength="32">Пароль<input name="pass" type="password" maxlength="63"><button>Подключиться</button></form>)HTML");
    });
    web.on("/join",HTTP_POST,[]{
      if(!saveNetwork(web.arg("ssid"),web.arg("pass"))){web.send(400,"text/plain","Invalid Wi-Fi settings");return;}
      web.send(200,"text/plain; charset=utf-8","Подключаюсь. Верните телефон в обычную сеть.");
      portalUntil=millis()+900;
    });
    webReady=true;
  }
  web.begin();
}
void networkInit(){
  WiFi.onEvent([](WiFiEvent_t,WiFiEventInfo_t e){Serial.printf("DISCONNECT %d\n",e.wifi_sta_disconnected.reason);},ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.persistent(false);
  storage.begin("jrvnet",false);
  ssid=storage.getString("ssid","");
  password=storage.getString("pass","");
  deviceKey=storage.getString("key","");
  if(ssid.length())startStation();
}
void tickNetwork(){
  if(portal){
    web.handleClient();
    if(int32_t(millis()-portalUntil)>0)startStation();
  }else if(ssid.length() && !linked() && int32_t(millis()-retryTime)>0){
    WiFi.reconnect();retryTime=millis()+20000;
  }
}
bool readAll(WiFiClientSecure& c,uint8_t* dst,size_t count,uint32_t deadline,const std::atomic<bool>& cancel){
  while(count){
    if(cancel || int32_t(millis()-deadline)>0)return false;
    int avail=c.available();
    if(avail<1){if(!c.connected())return false;delay(4);continue;}
    int n=c.read(dst,min(count,size_t(avail)));
    if(n<=0)return false;
    dst+=n;count-=n;
  }
  return true;
}
