#pragma once
#include <grokEyes.h>
#include "look.h"
#include "morph.h"
#include "atmosphere.h"

enum Mode { Idle, Offline, Listening, Thinking, Speaking, Error, Preview };
using Emotion = grokEyes::GrokExpression;

class GrokFace {
  grokEyes eyes;
  Atmosphere atmosphere;
  Emotion base=grokEyes::GROK_EXPRESSION_NEUTRAL;
  uint32_t reactedAt=0;
  bool reacting=false;
  void react(Emotion e,uint32_t now){
    if(look.speak!=25 || !look.motion)return;
    reactedAt=now;reacting=true;
    if(eyes.grokExpression()!=e)eyes.setExpression(e,310);
  }
  Look look;
  float jaw=0, smile=1;
  bool showInfo=false,colorBars=false;
  char clock[6]="--:--", meters[48]={};
  void caption(const char* text,int y,uint16_t color,int scale){
    auto &s=eyes.sprite();
    s.setTextColor(color);
    s.setTextSize(scale);
    s.setCursor((240-6*scale*strlen(text))/2,y);
    s.print(text);
  }
  void mouth(int level){
    auto &s=eyes.sprite();
    auto e=eyes.grokExpression();
    float curve=1;
    switch(e){
      case grokEyes::GROK_EXPRESSION_SAD:
      case grokEyes::GROK_EXPRESSION_ANGRY:
      case grokEyes::GROK_EXPRESSION_CRYING: curve=-.65f;break;
      case grokEyes::GROK_EXPRESSION_CONFUSED:
      case grokEyes::GROK_EXPRESSION_THINKING:
      case grokEyes::GROK_EXPRESSION_SLEEPY: curve=0;break;
      default:break;
    }
    jaw+=(level-jaw)*(level>jaw?.64f:.32f);
    smile+=(curve-smile)*.24f;
    int w=look.width,h=look.thick,base=look.baseline;
    if(look.mouth==4){
      for(int x=-w;x<=w;x+=5){
        int n=h+int(jaw*(.55f+.4f*cosf(.5f*x+millis()*.016f)));
        s.drawFastVLine(120+x,base-n,2*n+1,look.lip);
        s.drawFastVLine(121+x,base-n,2*n+1,look.lip);
      }
      return;
    }
    for(int x=-w;x<=w;x++){
      float k=1-float(x*x)/(w*w);
      float bend=look.mouth==2?0:look.mouth==3?1:smile;
      int y=base+lroundf(bend*k*8-jaw*.4f*k);
      int bottom=y+lroundf(jaw*k);
      s.drawFastVLine(120+x,y-h,2*h+1,look.lip);
      s.drawFastVLine(120+x,bottom-h,2*h+1,look.lip);
    }
    s.fillCircle(120-w,base,h,look.lip);
    s.fillCircle(120+w,base,h,look.lip);
  }
public:
  Morph morph;
  void cancelIllustration(){morph.stop();atmosphere.reset();reacting=false;}
  void illustrate(int id,int ms){
    if(id)atmosphere.erase();
    morph.cue(id,ms);
  }
  void direct(int emotion,int effect){
    uint32_t now=millis();
    if(emotion>=0 && emotion<int(grokEyes::GROK_EXPRESSION_COUNT))react(Emotion(emotion),now);
    if(effect>0 && effect<=int(Atmosphere::Glow))atmosphere.set(Atmosphere::Kind(effect),now);
    Serial.printf("DIRECT mood=%d fx=%d ms=%u\n",emotion,effect,now);
  }
  GrokFace(TFT_eSPI &lcd):eyes(lcd){}
  bool begin(){
    if(!eyes.begin(40) || !morph.begin(eyes.sprite()))return false;
    apply(Look(),Offline);
    return true;
  }
  void apply(const Look &style, Mode state){
    look=style;
    morph.background(look.bg);
    eyes.setColors(look.bg,look.eye);
    eyes.setPosition(120,look.y,0);
    eyes.setEyeSpacing(look.gap,0);
    eyes.setEyeScale(look.scale);
    eyes.setFlipX(look.mirror);
    eyes.setMotionEnabled(look.motion);
    eyes.setAutoBlink(look.blink!=0,look.blink*100,look.blink*32);
    if(!look.drift)eyes.centerGaze(0);
    enter(state,eyes.grokExpression());
  }
  void testColors(){cancelIllustration();colorBars=true;}
  void enter(Mode state, Emotion expression){
    colorBars=false;
    reacting=false;
    if(state!=Idle && state!=Speaking && state!=Preview){morph.stop();atmosphere.reset();}
    if(state==Speaking)base=expression;
    eyes.setIdle(state==Idle && look.drift,look.drift*50);
    eyes.setLively(look.drift==33 && (state==Idle || state==Speaking));
    switch(state){
      case Idle:
        if(look.idle==25)eyes.setState(grokEyes::STATE_IDLE);
        else eyes.setExpression(Emotion(look.idle));
        break;
      case Offline: eyes.setExpression("sleepy");break;
      case Listening: eyes.setExpression(Emotion(look.listen));break;
      case Thinking: eyes.setExpression(Emotion(look.think));break;
      case Speaking: eyes.setExpression(look.speak==25?expression:Emotion(look.speak));break;
      case Preview: eyes.setExpression(expression);break;
      case Error: eyes.setExpression("confused");break;
    }
  }
  const char *expression(){return grokEyes::expressionName(eyes.grokExpression());}
  bool showPortal=false;
  char pin[13]={};
  void setPortal(bool show,const char* code){snprintf(pin,sizeof(pin),"%s",code);showPortal=show;}
  void stats(bool visible,const char *time,int cpu,int ram,int volume,bool usb){
    showInfo=visible;
    snprintf(clock,sizeof(clock),"%s",time);
    if(!usb){clock[0]=0;snprintf(meters,sizeof(meters),"WI-FI    VOL %d",volume);return;}
    snprintf(meters,sizeof(meters),"CPU %d%%   RAM %d%%   VOL %d",cpu,ram,volume);
  }
  void render(Mode mode,int level){
    uint32_t now=millis();
    if(reacting && now-reactedAt>=2800){
      reacting=false;
      if(mode==Speaking && look.speak==25)eyes.setExpression(base,430);
    }
    if(!morph.busy() && atmosphere.blink(now) && look.blink && look.motion){
      eyes.blink(205);
      Serial.println("TRAIL_BLINK");
    }
    if(morph.hiddenEyes())eyes.stepHidden();
    else eyes.drawToSprite();
    auto &s=eyes.sprite();
    if(showPortal){
      s.fillSprite(TFT_BLACK);
      caption("Jarvis-Cube",30,0x07ff,2);
      caption("Wi-Fi password",80,TFT_WHITE,1);
      caption(pin,100,TFT_WHITE,2);
      caption("http://192.168.4.1",166,0x07ff,2);
      s.pushSprite(0,0);return;
    }
    if(colorBars && mode==Preview){
      const uint16_t colors[]={TFT_RED,TFT_GREEN,TFT_BLUE};
      for(int i=0;i<3;i++)s.fillRect(i*80,0,80,240,colors[i]);
      s.pushSprite(0,0);return;
    }
    if(look.mouth && !morph.hiddenEyes())mouth(mode==Speaking?level:0);
    if(morph.busy()){
      if(morph.render(eyes,look,level)){s.pushSprite(0,0);return;}
      int scene=morph.returnedScene();
      if(scene && look.motion){
        atmosphere.returned(scene,now);
        if(mode==Speaking && !reacting){
          switch(Atmosphere::trace(scene)){
            case Atmosphere::Embers:react(grokEyes::GROK_EXPRESSION_SURPRISED,now);break;
            case Atmosphere::Hearts:react(grokEyes::GROK_EXPRESSION_LOVING,now);break;
            case Atmosphere::Stars:react(grokEyes::GROK_EXPRESSION_CURIOUS,now);break;
            case Atmosphere::Sea:react(grokEyes::GROK_EXPRESSION_RELAXED,now);break;
            default:break;
          }
        }
      }
      Serial.printf("NARRATOR speaking=%d mouth=%d level=%d ms=%u\n",
                    mode==Speaking,look.mouth,level,millis());
    }
    atmosphere.draw(s,look,now);
    if(look.frame==1)s.drawRoundRect(4,4,232,232,18,look.accent);
    if(look.frame==2)for(int x:{9,230})for(int y:{9,230}){
      s.drawFastHLine(x==9?x:x-20,y,21,look.accent);
      s.drawFastVLine(x,y==9?y:y-20,21,look.accent);
    }
    for(int x:{54,186}){
      if(look.cheeks==1)s.fillEllipse(x,158,11,4,look.accent);
      if(look.cheeks==2)for(int k=-1;k<=1;k++)s.drawLine(x+k*6-2,162,x+k*6+2,154,look.accent);
    }

    if(showInfo && mode==Idle){
      caption(clock,8,TFT_WHITE,2);
      caption(meters,222,0x07ff,1);
    }else if(mode!=Idle && mode!=Preview && (look.labels||mode==Error||mode==Offline)){
      const char* labels[]={"","OFFLINE","LISTENING","THINKING","SPEAKING","LINK ERROR"};
      caption(labels[mode],220,mode==Offline||mode==Error?0xfd46:look.accent,2);
    }
    if(mode==Listening)s.fillCircle(120,18,6,0xfd46);
    s.pushSprite(0,0);
  }
  void snapshot(uint16_t *dst){
    // TFT_eSprite stores display-endian RGB565; SCREEN uses little endian.
    auto src=static_cast<uint16_t*>(eyes.sprite().getPointer());
    for(int i=0;i<240*240;i++)dst[i]=__builtin_bswap16(src[i]);
  }
};
