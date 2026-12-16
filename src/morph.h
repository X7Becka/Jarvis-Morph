#pragma once
#include "morph_paths.h"

#include "transport.h"
// A new cue always starts with the geometry of the last displayed frame.
class Morph {
  static constexpr int N=grok_eyes::kContourPoints;
  static_assert(N==48,"re-export the paths if the eye mesh changes");
  struct Pose{float weight[6];uint16_t color;};
  Pose live={};
  InkTransport transport;
  AtlasMotion art;
  // Bounds include flag, spray, wing tips and pulse rings over a full cycle.
  static void enlarge(TFT_eSprite &s,int id){
    static constexpr int boxes[][4]={{0,0,0,0},{17,33,207,171},{29,49,186,156},
                                     {17,46,209,158},{16,36,197,150},{21,32,198,176}};
    auto box=boxes[id];
    auto pixels=(uint16_t*)s.getPointer();
    int xmap[240],ymap[240];
    for(int i=0;i<240;i++){
      xmap[i]=box[0]+box[2]/2+(i-120)*box[2]/224;
      ymap[i]=box[1]+box[3]/2+(i-120)*box[2]/224;
    }
    // Read each source scanline before writing over it, outward edges first.
    uint16_t line[240];
    auto copy=[&](int y){
      auto src=pixels+240*ymap[y];
      for(int x=0;x<240;x++)line[x]=src[xmap[x]];
      memcpy(pixels+240*y,line,sizeof line);
    };
    int y=0;
    while(y<240 && ymap[y]>=y){copy(y);y++;}
    for(int i=239;i>=y;i--)copy(i);
  }
  bool active=false;
  int target=0,previous=0;
  static constexpr uint32_t holdMs=3000;
  static constexpr int returnBaseMs=850;
  static uint16_t color(int id,const Look &l){
    if(!id)return l.eye;
    uint16_t c=sceneColors[id];
    int dr=int(c>>11)-int(l.bg>>11),dg=int((c>>5)&63)-int((l.bg>>5)&63),db=int(c&31)-int(l.bg&31);
    // Keep the hue, changing lightness only on a matching background.
    if(4*dr*dr+dg*dg+4*db*db<420)
      return blend(c,((l.bg>>5)&63)>31?0:0xffff,.65f);
    return c;
  }
  uint32_t began=0,duration=1;
  static float ease(float p){
    p=constrain(p,0.f,1.f);
    return p*p*p*(10.f+p*(-15.f+p*6.f));
  }
  static uint16_t blend(uint16_t a,uint16_t b,float p){
    int w=constrain(int(p*256),0,256);
    int r=((a>>11)*(256-w)+(b>>11)*w)>>8;
    int g=(((a>>5)&63)*(256-w)+((b>>5)&63)*w)>>8;
    int z=((a&31)*(256-w)+(b&31)*w)>>8;
    return (r<<11)|(g<<5)|z;
  }
  static void movePoint(float &x,float &y,int id,int j,float t,float sn,float cs){
    if(id==1){
      float a=x-120,b=y-159;
      x=120+a*cs-b*sn+5*sinf(t*1.35f);y=159+a*sn+b*cs+3*cosf(t*2.2f);
    }else if(id==2){
      x+=7*sinf(t*1.33f);y+=3*sinf(t*2.1f)+1.8f*sinf(.052f*x+3*t);
    }else if(id==3){
      x+=5*sinf(t*1.9f);y+=4*sinf(t*2.8f+x*.014f);
      if(j==1)y+=cosf(3*t)*max(0.f,(117-y)*.19f);
    }else if(id==4){
      if(j<2)y+=fabsf(x-120)*(.35f-.37f*cosf(4.4f*t));
      y+=6*sinf(4.4f*t);x+=6*sinf(1.4f*t);
    }else if(id==5){
      float f=max(0.f,sinf(t*6)),pulse=.052f*f*f*f*f;
      x+=(x-120)*pulse;y+=(y-117)*pulse+2*sinf(t*2);
    }
  }
  void detail(TFT_eSprite &s,float t,const Look &l,float sn,float cs){
    float *w=live.weight;
    uint16_t ink=live.color;
    if(w[1]>.58f){
      float k=ease((w[1]-.58f)/.42f);
      auto x=[&](int a,int b){return int(120+a*cs-b*sn+5*sinf(t*1.35f));};
      auto y=[&](int a,int b){return int(159+a*sn+b*cs+3*cosf(t*2.2f));};
      int h=-9-int(112*k);
      for(int a=0;a<2;a++)s.drawLine(x(a,h),y(a,h),x(a,-8),y(a,-8),ink);
      if(k>.1f)s.fillTriangle(x(1,h),y(1,h),x(1+26*k,h+4),y(1+26*k,h+4)+2*sinf(6*t),x(1,h+10*k),y(1,h+10*k),0xfd03);
      for(int a=-17;a<=17;a+=17)s.fillCircle(x(a,6),y(a,6),int(3*k),blend(ink,l.bg,k));
    }
    float waves=w[1]+w[3];
    if(waves>.03f)for(int j=0;j<2;j++){
      int span=(101-j*29)*waves;
      for(int i=-span;i<=span;i++)
        s.drawFastVLine(120+i,187+j*11+2.3f*sinf(3*t+j+.13f*i),3-j,ink);
    }
    float rain=w[2]+w[3];
    if(rain>.02f)for(int j=0;j<7;j++){
      float z=1.24f*t+j*.412f;z-=floorf(z);
      float a=w[3]/rain,f=rain*sinf(z*PI);
      int x=(1-a)*(54+j*22+7*sinf(t*1.33f))+a*(87+(j-3)*z*10);
      int y=(1-a)*(154+49*z)+a*(82-37*sinf(z*PI)+z*7);
      for(int k=0;k<3;k++)s.drawLine(x+k,y,x+k-2*f,y+7*f,ink);
    }
    if(w[3]>.5f){
      uint16_t dark=blend(ink,l.bg,ease(2*w[3]-1));
      int u=5*sinf(1.9f*t),v=4*sinf(t*2.8f+1);
      s.fillCircle(69+u,127+v,5,dark);s.fillCircle(70+u,126+v,1,ink);
      for(int i=-10;i<10;i++)s.drawFastVLine(61+u+i,149+v-i*i/16,2,dark);
      for(int i=-16;i<=16;i++)s.drawFastVLine(112+u+i,152+v+.44f*i-i*i/38,2,dark);
    }
    if(w[4]>.5f)s.fillCircle(164+6*sinf(1.4f*t),124+6*sinf(4.4f*t),3,blend(ink,l.bg,2*w[4]-1));
    if(w[5]>.4f){
      float p=t*.7f-floorf(t*.7f);
      auto edge=[&](int j,int i){int z=morphPaths[5][j][i][0];return int(120+(z-120)*(1.04f+.23f*p));};
      auto height=[&](int j,int i){int z=morphPaths[5][j][i][1];return int(120+(z-120)*(1.04f+.23f*p));};
      for(int j=0;j<2;j++)for(int i=0;i<N;i++){
        int n=(i+1)%N;
        if((edge(j,i)-120)*(2*j-1)>0)s.drawLine(edge(j,i),height(j,i),edge(j,n),height(j,n),ink);
      }
    }
  }
public:
  bool begin(TFT_eSprite &s){return transport.begin(s) && art.begin();}
  void background(uint16_t bg){transport.setBackground(bg);}
  bool hiddenEyes()const{return active && target!=0;}
  void stop(){active=false;target=0;}
  bool busy()const{return active;}
  int returnedScene()const{return previous;}
  static int travelMs(int ms){return (constrain(ms,180,5000)*50+19)/39;}
  void cue(int id,int ms){
    if(id<0||id>lastMorph||id==target)return;
    previous=target;
    duration=travelMs(ms);
    transport.capture(id,duration,!active);
    target=id;
    began=millis();active=true;
  }
  bool render(grokEyes &eyes,const Look &l,int level){
    if(!active)return false;
    uint32_t now=millis();
    // A picture has a finite life even inside an uninterrupted sentence.
    // Carry on rendering the current expression and jaw during the return.
    if(target && now-began>=duration+holdMs){
      cue(0,returnBaseMs);return true;
    }
    uint32_t elapsed=now-began,age=elapsed>duration?elapsed-duration:0;
    float t=((began+duration+age)%600000)*.001f,p=float(elapsed)/duration;
    uint16_t src=color(previous,l),dst=color(target,l);
    if(p<1 && !transport.needPose()){
      transport.render(eyes.sprite(),l.bg,src,dst,p);return true;
    }
    if(!target && p>=1){active=false;return false;}
    auto &s=eyes.sprite();
    if(target)s.fillSprite(l.bg);
    if(target>=6){
      if(!art.draw(s,target,age,age,dst)){
        Serial.println("ATLAS DECODE ERROR");
        active=false;target=0;return false;
      }
    }else if(target){
      live.color=dst;
      for(int k=0;k<6;k++)live.weight[k]=k==target;
      float a=.064f*sinf(t*2.55f),sn=sinf(a),cs=cosf(a);
      for(int j=2;j>=0;j--){
        float x[N],y[N];
        for(int k=0;k<N;k++){
          x[k]=morphPaths[target][j][k][0];y[k]=morphPaths[target][j][k][1];
          movePoint(x[k],y[k],target,j,t,sn,cs);
        }
        eyes.paintContour(x,y,live.color);
      }
      detail(s,t,l,sn,cs);
      enlarge(s,target);
    }
    transport.render(s,l.bg,src,dst,p);
    return true;
  }
};
