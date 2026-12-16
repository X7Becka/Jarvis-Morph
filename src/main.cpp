#include <Arduino.h>
#include <TFT_eSPI.h>
#include <driver/i2s.h>
#include <esp_ota_ops.h>
#include "grok_face.h"

// Nologo Xingzhi Cube 1.54 TFT WiFi, same pinout as 78/xiaozhi-esp32.
TFT_eSPI lcd;
constexpr int rate=16000, capacity=rate*15;

int16_t *pcm;
#include "network.h"
int volume=3;
bool cloudWasReady=false;
uint32_t bothHeld=0;
void play(int, Emotion, bool);

GrokFace screen(lcd);
uint32_t seen, infoUntil;
bool online, pressed, info;
char clockText[6]="--:--";
int cpu,ram;
SemaphoreHandle_t displayLock;
uint32_t frames=0, voiceFrames=0;
volatile int level=0;
uint16_t* snapshot;
Mode mode=Offline;


uint32_t previewUntil;
void face(Mode state,Emotion emotion=grokEyes::GROK_EXPRESSION_NEUTRAL){
  xSemaphoreTake(displayLock,portMAX_DELAY);
  mode=state;
  screen.enter(mode,emotion);
  xSemaphoreGive(displayLock);
}
void stats(){
  xSemaphoreTake(displayLock,portMAX_DELAY);
  screen.stats(info,clockText,cpu,ram,volume,online);
  xSemaphoreGive(displayLock);
}
void animationTask(void*){
  while(true){
    uint32_t start=millis();
    xSemaphoreTake(displayLock,portMAX_DELAY);
    screen.render(mode,level);
    frames++;
    if(mode==Speaking)voiceFrames++;
    xSemaphoreGive(displayLock);
    int wait=25-int(millis()-start);
    delay(max(1,wait));
  }
}
void diagnostics(){
  xSemaphoreTake(displayLock,portMAX_DELAY);
  Serial.printf("MOTION %u %u %u %d %s\n",millis(),frames,voiceFrames,int(mode),screen.expression());
  xSemaphoreGive(displayLock);
}
void audio(i2s_port_t port, bool input) {
  i2s_config_t cfg={};
  cfg.mode=(i2s_mode_t)(I2S_MODE_MASTER | (input?I2S_MODE_RX:I2S_MODE_TX));
  cfg.sample_rate=rate;
  cfg.bits_per_sample=input?I2S_BITS_PER_SAMPLE_32BIT:I2S_BITS_PER_SAMPLE_16BIT;
  cfg.channel_format=I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format=I2S_COMM_FORMAT_STAND_I2S;
  cfg.dma_buf_count=6;
  cfg.dma_buf_len=128;
  cfg.tx_desc_auto_clear=true;
  i2s_pin_config_t pins={};
  pins.mck_io_num=-1;
  pins.bck_io_num=input?5:15;
  pins.ws_io_num=input?4:16;
  pins.data_out_num=input?-1:7;
  pins.data_in_num=input?6:-1;
  ESP_ERROR_CHECK(i2s_driver_install(port,&cfg,0,nullptr));
  ESP_ERROR_CHECK(i2s_set_pin(port,&pins));
  if(input) i2s_stop(port);
}
void outputBlock(int i,int count){
    int16_t out[512];
    for(int j=0;j<count;j++) out[2*j]=out[2*j+1]=pcm[i++]*volume/12;
    size_t written;
    ESP_ERROR_CHECK(i2s_write(I2S_NUM_0,out,count*4,&written,portMAX_DELAY));
    int peak=0;
    for(int j=0;j<count;j++)peak=max(peak,abs(int(out[2*j])));
    level=peak<100?0:min(12,3+peak/380);
}
#include "body.h"
#include "stream.h"
void record(){
  face(Listening);
  if(!online)stream::start();
  i2s_start(I2S_NUM_1);
  int n=0;
  while(!digitalRead(0) && n+128<=rate*10){
    int32_t buf[256];
    size_t bytes=0;
    if(i2s_read(I2S_NUM_1,buf,sizeof(buf),&bytes,pdMS_TO_TICKS(100))!=ESP_OK || !bytes) break;
    for(int i=0;i<bytes/4;i+=2) pcm[n++]=constrain(buf[i]>>12,-32768,32767);
    if(!online)stream::captured=n;
  }
  i2s_stop(I2S_NUM_1);
  if(!online){stream::finish();return;}
  face(Thinking);
  Serial.printf("MIC %d\n",n*2);
  Serial.write((uint8_t*)pcm,n*2);
  seen=millis();
}
void play(int bytes, Emotion emotion,bool usb){
  if(bytes<2 || bytes%2 || bytes>capacity*2) return;
  
  if(usb)for(int off=0;off<bytes;off+=4096){
    int len=min(4096,bytes-off);
    Serial.print("READY\n");
    if(Serial.readBytes((char*)pcm+off,len)!=len){face(Error);return;}
  }
  face(Speaking,emotion);
  for(int i=0;i<bytes/2;){
    int count=min(256,bytes/2-i);
    outputBlock(i,count);
    i+=count;
  }
  level=0;
  delay(60);
  Serial.printf("DONE %d\n",bytes);
  face(Idle);
  seen=millis();
}
void setup(){
  pinMode(21,OUTPUT); digitalWrite(21,HIGH);
  for(int p : {0,39,40}) pinMode(p,INPUT_PULLUP);
  Serial.setRxBufferSize(8192);
  Serial.setTxBufferSize(8192);
  Serial.begin(115200);
  Serial.setTimeout(2500);
  // TFT_eSPI rotation 0 matches the former Adafruit rotation 2.
  lcd.init();
  lcd.setRotation(0);
  lcd.fillScreen(TFT_BLACK);
  body::begin();
  pcm=(int16_t*)ps_malloc(capacity*2);
  snapshot=(uint16_t*)ps_malloc(240*240*2);
  displayLock=xSemaphoreCreateMutex();
  if(!pcm || !snapshot || !displayLock || !screen.begin()){lcd.setTextSize(2);lcd.print("PSRAM ERROR");while(true){Serial.println("PSRAM ERROR");delay(1000);}}
  audio(I2S_NUM_0,false);
  audio(I2S_NUM_1,true);
  face(Offline);
  if(xTaskCreatePinnedToCore(animationTask,"eyes",24576,nullptr,1,nullptr,0)!=pdPASS)abort();
  if(!stream::begin()){Serial.println("OPUS INIT ERROR");abort();}
  networkInit();
  stream::restoreLook();
  esp_ota_mark_app_valid_cancel_rollback();
}
void loop(){
  if(Serial.available()){
    String line=Serial.readStringUntil('\n');
    if(line=="PING") Serial.printf("JARVIS 1 %u\n",ESP.getPsramSize());
    else if(line=="BODY")body::status();
    else if(line=="NET")Serial.printf("NET %d %d %d %d\n",linked(),deviceKey.length()==64,WiFi.status(),WiFi.RSSI());
    else if(line=="COLORS" && !portal){
      face(Preview);
      xSemaphoreTake(displayLock,portMAX_DELAY);
      screen.testColors();
      xSemaphoreGive(displayLock);
      previewUntil=millis()+10000;
      Serial.printf("COLORS %s R G B\n",TFT_MAD_COLOR_ORDER==TFT_MAD_BGR?"BGR":"RGB");
    }else if(line=="CHECK"){
      Serial.printf("CHECK %d\n",stream::check());
    }else if(line.startsWith("TEST ")){
      int n=line.substring(5).toInt();
      if(n>=8000 && n<=320000 && !(n%2)){
        Serial.println("READY");
        if(Serial.readBytes((uint8_t*)pcm,n)==n)stream::simulate(n);
      }
    }else if(line.startsWith("PAIR ") && line.length()==69){
      String val=line.substring(5);
      if(storage.putString("key",val)==64){deviceKey=val;Serial.println("PAIRED");}
    }else if(line.startsWith("WIFI ")){
      int split=line.indexOf('\t',5);
      if(split>=6 && saveNetwork(line.substring(5,split),line.substring(split+1))){
        startStation();Serial.println("SAVED");
      }else Serial.println("INVALID");
    }else if(line=="SETUP"){startPortal();Serial.println("PORTAL");}
    else if(line=="MOTION")diagnostics();
    else if(line=="SCREEN"){
      xSemaphoreTake(displayLock,portMAX_DELAY);
      screen.snapshot(snapshot);
      xSemaphoreGive(displayLock);
      Serial.print("GROK-EYES 240 240\n");
      Serial.write((uint8_t*)snapshot,240*240*2);
    }
    else if(line.startsWith("PLAY ")){
      char name[24]={};
      int bytes=0;
      Emotion e=grokEyes::GROK_EXPRESSION_NEUTRAL;
      if(sscanf(line.c_str(),"PLAY %d %23s",&bytes,name)==2)grokEyes::expressionFromName(name,e);
      play(bytes,e,true);
    }else if(line.startsWith("MORPH ")){
      int id=line.substring(6).toInt();
      if(id>=0 && id<=lastMorph){
        face(Preview);
        xSemaphoreTake(displayLock,portMAX_DELAY);
        screen.illustrate(id,1200);
        xSemaphoreGive(displayLock);
        previewUntil=millis()+6100;
        Serial.printf("PREVIEW %d\n",id);
      }
    }else if(line.startsWith("EMOTE ")){
      Emotion e;
      if(grokEyes::expressionFromName(line.c_str()+6,e)){
        face(Preview,e);
        previewUntil=millis()+3500;
      }
    }
    else if(sscanf(line.c_str(),"STAT %5[0-9:] %d %d",clockText,&cpu,&ram)==3){
      seen=millis();
      if(!online || mode==Error)face(Idle);
      else if(info)stats();
      online=true;
    }else if(line=="IDLE")face(Idle);
  }
  if(mode==Preview && int32_t(millis()-previewUntil)>=0)face(online||linked()?Idle:Offline);
  if(online && millis()-seen>15000){online=false;face(linked()?Idle:Offline);}
  tickNetwork();
  bool ready=linked();
  stream::enabled=ready && !online;
  if(ready!=cloudWasReady){
    cloudWasReady=ready;
    if(!online)face(ready?Idle:Offline);
  }
  if(!digitalRead(39)&&!digitalRead(40)){
    if(!bothHeld)bothHeld=millis();
    if(millis()-bothHeld>2200 && !portal)startPortal();
  }else bothHeld=0;
  if(portal!=screen.showPortal){
    xSemaphoreTake(displayLock,portMAX_DELAY);
    screen.setPortal(portal,setupPass.c_str());
    xSemaphoreGive(displayLock);
  }
  if(portal||bothHeld){delay(5);return;}
  // Warn once per episode after three consecutive poor readings.
  static uint32_t nextHealth=0;
  static int weak=0,low=0;
  if(ready && !online && mode==Idle && int32_t(millis()-nextHealth)>=0){
    nextHealth=millis()+5000;
    int raw=body::battery(),signal=WiFi.RSSI();
    if(signal>=-70)weak=0;
    else if(signal<=-75 && weak<3)weak++;
    else if(weak<3)weak=0;
    if(digitalRead(38) || raw>2085)low=0;
    else if(raw>=1700 && raw<=2062 && low<3)low++;
    else if(low<3)low=0;
    if(low==3 || weak==3){
      face(Preview,low==3?grokEyes::GROK_EXPRESSION_SAD:grokEyes::GROK_EXPRESSION_CONFUSED);
      previewUntil=millis()+3000;
      if(low==3)low=4;else weak=4;
    }
  }
  // Reserve the shared PCM buffer on the main task, just like a mic turn.
  if(ready && !online && digitalRead(0) && stream::pending.exchange(false)){
    stream::start(true);
    stream::finish(true);
    return;
  }
  if(digitalRead(0)) pressed=false;
  else if(!pressed && (online||ready)){pressed=true;record();}
  if(!digitalRead(39)||!digitalRead(40)){
    volume=constrain(volume+(digitalRead(39)?1:-1),0,9);
    info=true;infoUntil=millis()+4000;stats();delay(180);
  }
  if(info && int32_t(millis()-infoUntil)>=0){info=false;stats();}
  delay(5);
}
