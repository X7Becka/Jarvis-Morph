#pragma once
#include <atomic>
#include <opus.h>

// One owner for the TLS socket and codec states. The loop task handles I2S.
// The shared PSRAM buffer changes direction only after the upload is complete.
namespace stream {
constexpr int frame=320, packet=60, lookahead=40, prebuffer=12*frame-lookahead;
enum Request:uint32_t { Capture=1, Ping=2, Drop=3, Typed=4 };
TaskHandle_t networkTask;
std::atomic<int> captured{0}, decoded{0}, result{0};
std::atomic<bool> released{false}, enabled{false};
std::atomic<bool> pending{false}, played{false};
std::atomic<int> consumed{0};
std::atomic<bool> cancel{false},ended{false};
int total;
struct Cue{int at,id,ms;};
QueueHandle_t cues;
void animateAt(int pos){
  Cue cue;
  while(xQueuePeek(cues,&cue,0)==pdTRUE && cue.at<=pos){
    xQueueReceive(cues,&cue,0);
    xSemaphoreTake(displayLock,portMAX_DELAY);
    if(cue.id<0){
      screen.direct(-1-cue.id,cue.ms);
      xSemaphoreGive(displayLock);
      continue;
    }
    // Never cut straight from a picture to another if cues arrive late.
    if(screen.morph.busy()){
      xSemaphoreGive(displayLock);
      Serial.printf("MORPH_SKIP %d AT %d\n",cue.id,pos);
      continue;
    }
    screen.illustrate(cue.id,cue.ms);
    uint32_t rendered=frames;
    xSemaphoreGive(displayLock);
    Serial.printf("MORPH %d AT %d TARGET %d MS %d FRAMES %u\n",cue.id,pos,cue.at,Morph::travelMs(cue.ms),rendered);
  }
}
Emotion expression;
uint8_t extra[2], infoBytes[6];
uint32_t sessions=0,turns=0,finishedAt=0,firstSent=0,turnStart=0;
WiFiClientSecure sock;
OpusEncoder *encoder;
OpusDecoder *decoder;

bool sendBytes(const void *src,size_t bytes){
  const uint8_t* p=(const uint8_t*)src;
  while(bytes){
    size_t n=sock.write(p,bytes);
    if(!n || n>bytes)return false;
    bytes-=n;p+=n;
  }
  return true;
}
bool receive(void *dst,size_t bytes,uint32_t timeout){
  return readAll(sock,(uint8_t*)dst,bytes,millis()+timeout,cancel);
}
bool connect(){
  if(!enabled || WiFi.status()!=WL_CONNECTED)return false;
  if(sock.connected())return true;
  sock.stop();
  sock.setHandshakeTimeout(5);
  sock.setPreSharedKey("cube",deviceKey.c_str());
  if(!sock.connect("jarvis.example.org",18444,4500))return false;
  ++sessions;
  return true;
}
Look current;
void restoreLook(){
  Look saved;
  if(storage.getBytesLength("face1")==sizeof(saved) &&
     storage.getBytes("face1",&saved,sizeof(saved))==sizeof(saved) && saved.valid()){
    xSemaphoreTake(displayLock,portMAX_DELAY);
    screen.apply(saved,mode);
    current=saved;
    xSemaphoreGive(displayLock);
  }
}
bool applyLook(const Look& desired){
  if(memcmp(&desired,&current,sizeof(current))){
    if(storage.putBytes("face1",&desired,sizeof(desired))!=sizeof(desired))return false;
    xSemaphoreTake(displayLock,portMAX_DELAY);
    screen.apply(desired,mode);
    current=desired;
    // Render under the same lock as the animation task before acknowledging.
    screen.render(mode,level);
    xSemaphoreGive(displayLock);
  }
  return true;
}
bool ping(){
  Look desired;
  if(!connect() || !sendBytes("JVT1",4) || !receive(&desired,sizeof(desired),3500) || !desired.valid())return false;
  if(!applyLook(desired))return false;
  uint8_t flag;
  if(!sendBytes("OKV1",4) || !receive(&flag,1,3500))return false;
  pending.store(flag==1);
  return true;
}
int upload(){
  if(!connect() || !sendBytes("JOP3",4) || !sendBytes(infoBytes,6))return -2;
  if(opus_encoder_ctl(encoder,OPUS_RESET_STATE)!=OPUS_OK)return -3;
  uint8_t block[1+4*packet];
  int offset=0;
  while(true){
    bool done=released.load();
    int available=captured.load();
    if(done && available<4000){
      uint8_t cancel=255;
      char skip[4];
      return sendBytes(&cancel,1) && receive(skip,4,3000) && !memcmp(skip,"SKIP",4)?1:-4;
    }
    int count=done?(available+lookahead-offset+frame-1)/frame:(available-offset)/frame;
    if(done && count<=0)break;
    if(!done && count<4){delay(2);continue;}
    count=min(4,count);
    block[0]=count;
    for(int k=0;k<count;k++){
      if(offset+frame>available)memset(pcm+available,0,(offset+frame-available)*2);
      int n=opus_encode(encoder,pcm+offset,frame,block+1+k*packet,packet);
      if(n!=packet)return -5;
      offset+=frame;
    }
    if(!sendBytes(block,1+count*packet))return -6;
    if(!firstSent)firstSent=millis();
    delay(1);
  }
  return 0;
}
int exchange(bool typed){
  if(typed){
    uint8_t ready;
    if(!connect() || !sendBytes("JTX2",4) || !sendBytes(infoBytes,6) || !receive(&ready,1,5000))return -15;
    if(!ready)return 2;
    firstSent=millis();
  }else{
    int rc=upload();
    // Only retry before committing a turn. A lost reply must not repeat a command.
    if(rc==-2 || rc==-6){sock.stop();rc=upload();}
    if(rc)return rc;
    uint8_t end=0;
    if(!sendBytes(&end,1))return -7;
  }
  ++turns;
  uint32_t length;
  char mood[17]={};
  Look desired;
  uint8_t cmd[4];
  if(!receive(&desired,sizeof(desired),82000) || !desired.valid() || !receive(cmd,4,6000))return -13;
  int offset=0;
  while(!cancel){
    if(!receive(&length,4,92000))return -8;
    int size=ntohl(length);
    if(!size)return offset?1:-9;
    if(size<1 || size>capacity || !receive(mood,16,6000))return -9;
    // Extended mood header: base expression and up to three timed
    // reactions. The last four bytes retain the existing morph format.
    const auto *fields=reinterpret_cast<const uint8_t*>(mood);
    bool directed=fields[0]==0xd5;
    Cue entries[4];
    int count=0;
    if(directed){
      if(fields[1]>=25 || fields[2]>3)return -18;
      for(int j=0;j<fields[2];j++){
        auto r=fields+3+j*3;
        entries[count++]={offset+min(size-1,int(r[0])*1600),-1-int(r[1]),int(r[2])};
      }
    }
    if(fields[12]=='M' && fields[13]<=lastMorph)
      entries[count++]={offset+min(size-1,int(fields[14])*320),fields[13],int(fields[15])*20};
    for(int j=1;j<count;j++){
      int k=j;
      while(k && entries[k].at<entries[k-1].at){
        Cue tmp=entries[k];entries[k]=entries[k-1];entries[k-1]=tmp;--k;
      }
    }
    for(int j=0;j<count;j++)if(xQueueSend(cues,&entries[j],0)!=pdTRUE)return -18;
    if(!offset){
      total=size;
      if(!applyLook(desired))return -14;
      if(cmd[0]<=9)volume=cmd[0];
      if(cmd[1]>=5 && cmd[1]<=100)body::brightness(cmd[1]);
      memcpy(extra,cmd+2,2);
      expression=grokEyes::GROK_EXPRESSION_NEUTRAL;
      if(directed)expression=Emotion(fields[1]);
      else grokEyes::expressionFromName(mood,expression);
    }
    if(opus_decoder_ctl(decoder,OPUS_RESET_STATE)!=OPUS_OK)return -10;
    int written=0;
    while(written<size){
      uint8_t data[packet];
      int16_t samples[frame];
      if(!receive(data,packet,7000))return -11;
      if(opus_decode(decoder,data,packet,samples,frame,0)!=frame)return -12;
      int skip=written?0:lookahead;
      int n=min(frame-skip,size-written);
      while(offset+written+n-consumed.load()>capacity && !cancel)delay(2);
      if(cancel)return -16;
      int idx=(offset+written)%capacity,head=min(n,capacity-idx);
      memcpy(pcm+idx,samples+skip,head*2);
      if(head<n)memcpy(pcm,samples+skip+head,(n-head)*2);
      written+=n;
      decoded.store(offset+written);
      if(written%3200==3160)delay(1);
    }
    // Keep at most one full segment ahead of the loudspeaker.
    while(consumed.load()<offset && !cancel)delay(3);
    if(cancel || !sendBytes("NEXT",4))return -16;
    offset+=size;
  }
  return -16;
}
void worker(void*){
  uint32_t next=0;
  while(true){
    uint32_t req=0;
    xTaskNotifyWait(0,UINT32_MAX,&req,pdMS_TO_TICKS(100));
    if(req==Capture || req==Ping || req==Typed){
      int rc=req==Ping?(ping()?1:-1):exchange(req==Typed);
      if(req!=Ping && rc==1 && released && decoded>0){
        ended=true;
        uint32_t deadline=millis()+20000;
        while(!played && !cancel && int32_t(millis()-deadline)<0)delay(3);
        if(!cancel && (!played || !sendBytes("DONE",4)))rc=-17;
      }
      if(cancel){
        if(sock.connected())sendBytes("STOP",4);
        sock.stop();
        cancel=false;rc=3;
      }else if(rc<0)sock.stop();
      next=millis()+(rc<0?3000:1500);
      result.store(rc);
    }else if(!enabled || req==Drop){
      if(sock.connected())sock.stop();
      next=0;
    }else if(!next || int32_t(millis()-next)>=0){
      bool ok=ping();
      if(!ok)sock.stop();
      next=millis()+(ok?1500:3000);
    }
  }
}
bool begin(){
  cues=xQueueCreate(24,sizeof(Cue));
  if(!cues)return false;
  // Encode and decode are half-duplex. Keep state off the internal DMA heap.
  encoder=(OpusEncoder*)ps_malloc(opus_encoder_get_size(1));
  decoder=(OpusDecoder*)ps_malloc(opus_decoder_get_size(1));
  if(!encoder||!decoder)return false;
  if(opus_encoder_init(encoder,16000,1,OPUS_APPLICATION_RESTRICTED_LOWDELAY)!=OPUS_OK ||
     opus_decoder_init(decoder,16000,1)!=OPUS_OK ||
     opus_encoder_ctl(encoder,OPUS_SET_BITRATE(24000))!=OPUS_OK ||
     opus_encoder_ctl(encoder,OPUS_SET_VBR(0))!=OPUS_OK ||
     opus_encoder_ctl(encoder,OPUS_SET_COMPLEXITY(0))!=OPUS_OK)return false;
  return xTaskCreatePinnedToCore(worker,"voice-net",49152,nullptr,1,&networkTask,1)==pdPASS;
}
void start(bool typed=false){
  xQueueReset(cues);
  body::sample(infoBytes);
  consumed=0;ended=false;played=false;cancel=false;
  captured=0;decoded=0;released=false;result=0;
  firstSent=0;turnStart=millis();enabled=linked();
  xTaskNotify(networkTask,typed?Typed:Capture,eSetValueWithOverwrite);
}
int check(){
  enabled=linked();result=0;
  xTaskNotify(networkTask,Ping,eSetValueWithOverwrite);
  while(!result)delay(2);
  return result==1?0:result.load();
}
void finish(bool typed=false){
  finishedAt=millis();
  released=true;
  face(Thinking);
  int pos=0,stalls=0,parts=1,part=0;
  bool waiting=false,armed=false,stopped=false;
  uint32_t down=0,up=0;
  while(!result){
    // A held recording button must be released before it can cancel.
    if(digitalRead(0)){
      down=0;
      if(!up)up=millis();
      if(millis()-up>=35)armed=true;
    }else if(armed){
      if(!down)down=millis();
      if(millis()-down>=35){stopped=true;pressed=true;}
    }else up=0;
    if(Serial.available() && Serial.peek()=='!'){Serial.read();stopped=true;}
    if(stopped){cancel=true;break;}
    int available=decoded.load()-pos;
    if(ended && !available && pos){
      level=0;delay(60);played=true;break;
    }
    if(available<1 || (!pos && available<prebuffer && !ended)){
      if(pos && !waiting)stalls++;
      waiting=true;delay(2);continue;
    }
    if(!pos){
      face(Speaking,expression);
      while(parts<3 && extra[parts-1]<25)parts++;
      Serial.printf("BODY_APPLIED eye=%04x parts=%d vol=%d brightness=%d\n",current.eye,parts,volume,body::light);
      Serial.printf("FIRST %u BUFFER %d TOTAL %d TXSTART %u INPUT %u SESSION %u TURN %u\n",
                  millis()-finishedAt,decoded.load(),total,firstSent-turnStart,finishedAt-turnStart,sessions,turns);
    }
    waiting=false;
    if(part+1<parts && pos*parts>=total*(part+1)){
      face(Speaking,Emotion(extra[part++]));
      Serial.printf("BODY_FACE %s\n",grokEyes::expressionName(Emotion(extra[part-1])));
    }
    animateAt(pos);
    int count=min(min(256,available),capacity-pos%capacity);
    outputBlock(pos%capacity,count);
    pos+=count;consumed=pos;
  }
  level=0;
  while(!result)delay(2);
  if(stopped){
    xSemaphoreTake(displayLock,portMAX_DELAY);
    screen.cancelIllustration();
    xSemaphoreGive(displayLock);
    Serial.printf("STOPPED %d\n",pos);
  }
  Serial.printf("STREAM %d stack=%u heap=%u stalls=%d\n",result.load(),uxTaskGetStackHighWaterMark(networkTask),ESP.getFreeHeap(),stalls);
  if(result<0){face(Error);delay(1700);}
  else if(pos && !stopped)Serial.printf("DONE %d\n",pos*2);
  face(linked()?Idle:Offline);
}
void simulate(int bytes){
  // Replay the captured test fixture on the same timeline as an I2S source.
  start();
  for(int n=frame;n<bytes/2;n+=frame){
    while(millis()-turnStart<uint32_t(n/16))delay(1);
    captured=n;
  }
  while(millis()-turnStart<uint32_t(bytes/32))delay(1);
  captured=bytes/2;
  finish();
}
}
