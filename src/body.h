#pragma once
#include <driver/adc.h>
// Xingzhi Cube 1.54 TFT WiFi power_manager.h: ADC2_CH6 (GPIO17),
// 12-bit, max attenuation, 1970..2430; GPIO38 high indicates charging.
namespace body {
uint8_t light=100;
bool adcReady=false;
void brightness(uint8_t value){
  light=value;
  ledcWrite(0,(255*value+50)/100);
}
void begin(){
  pinMode(38,INPUT);
  adcReady=adc2_config_channel_atten(ADC2_CHANNEL_6,ADC_ATTEN_DB_11)==ESP_OK;
  ledcSetup(0,5000,8);
  ledcAttachPin(13,0);
  brightness(100);
}
int battery(){
  int sum=0;
  for(int i=0;i<3;i++){
    int raw=0;
    if(!adcReady || adc2_get_raw(ADC2_CHANNEL_6,ADC_WIDTH_BIT_12,&raw)!=ESP_OK ||
       raw<=0 || raw>=4095)return 0;
    sum+=raw;
  }
  return sum/3;
}
void sample(uint8_t* p){
  int raw=battery();
  p[0]=int8_t(WiFi.RSSI());p[1]=raw>>8;p[2]=raw;
  p[3]=digitalRead(38);p[4]=volume;p[5]=light;
}
void status(){
  Serial.printf("BODY adc=%d chargePin=%d rssi=%d volume=%d light=%d\n",
    battery(),digitalRead(38),WiFi.RSSI(),volume,light);
}
}
