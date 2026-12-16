#pragma once
#include <Adafruit_ST7789.h>

enum Mode { Idle, Offline, Listening, Thinking, Speaking, Error };

class LivingEyes : public GFXcanvas16 {
  static constexpr int W=96,H=140;
  uint16_t *glass=nullptr, *iris=nullptr, *smiles=nullptr;
  Adafruit_ST7789 &display;
  float lookX=0,lookY=0,targetX=0,targetY=0,vx=0,vy=0;
  float jaw=0, openness=1, phase=0;
  uint32_t previous=0,nextLook=0,blinkAt=1800;
  Mode last=Offline;
  static float clamp01(float x){return fminf(1,fmaxf(0,x));}
  static float smooth(float x){x=clamp01(x);return x*x*(3-2*x);}
  static uint16_t rgb(float r,float g,float b){
    return (uint16_t(clamp01(r)*31+.5f)<<11) |
           (uint16_t(clamp01(g)*63+.5f)<<5) | uint16_t(clamp01(b)*31+.5f);
  }
  // Lit glass shell and the deeper iris are separate optical layers.
  static uint16_t shell(float x,float y){
    float d=hypotf(x,fmaxf(0,fabsf(y)-21))-32;
    float rim=clamp01(3.4f-fabsf(d));
    float glow=expf(-fabsf(d)*.18f);
    float inner=clamp01(-d/9);
    float blue=inner*(.08f+.7f*smooth((y-1)/52));
    float sky=inner*expf(-sq((y+38)/13))*.35f;
    return rgb(.24f*rim+.25f*sky, rim+.54f*glow+blue+.7f*sky,
               rim+.65f*glow+blue*1.22f+sky+.09f*inner);
  }
  static uint16_t lens(float x,float y){
    float r=hypotf(x,y);
    float a=atan2f(y,x);
    float fiber=.85f+.1f*sinf(37*a+cosf(r))+.05f*sinf(73*a);
    float ring=smooth((r-12)/5)*smooth((23-r)/4)*fiber;
    float light=ring*(.55f+.4f*y/22)+.1f*expf(-sq((r-21)/2));
    return rgb(.06f*light,.035f+light,.1f+light*1.3f);
  }
  static uint16_t smile(float x,float y,float opening){
    float edge=fminf(19,fabsf(x));
    float top=3-edge*edge*.029f;
    float bottom=top+opening*(1-sq(edge/19));
    float d=hypotf(fabsf(x)-edge,fminf(fabsf(y-top),fabsf(y-bottom)));
    float white=clamp01(2.9f-d);
    float glow=.46f*expf(-.42f*d);
    return rgb(white,white+glow,white+glow);
  }
  // A damped spring lets fixation settle without constant-speed sliding.
  static void follow(float &x,float &v,float target,float dt){
    float delta=x-target;
    float b=v+22*delta;
    float decay=expf(-22*dt);
    x=target+(delta+b*dt)*decay;
    v=(v-22*b*dt)*decay;
  }
  void eye(int cx,int cy,float open,int side){
    int dx=lroundf(lookX*9)-side, dy=lroundf(lookY*13);
    int sx=lroundf(lookX*3+2*sinf(phase*.82f))-8;
    int sy=lroundf(lookY*4+1.6f*cosf(phase))-13;
    // Evaluate each lid curve once per column, then clip the optical
    // layers against the moving aperture using only integer comparisons.
    int top[W],bottom[W],edge[W];
    bool blinking=open<.999f;
    if(blinking){
      for(int x=-48;x<48;x++){
        float arc=6-.009f*x*x;
        float half=21+sqrtf(fmaxf(0,32*32-x*x));
        top[x+48]=lroundf(arc-(arc+70)*open);
        bottom[x+48]=lroundf(arc+(70-arc)*open);
        edge[x+48]=abs(x)<=32 ? max(top[x+48],-int(half)) : -100;
      }
    }
    for(int y=-70;y<70;y++){
      auto dest=buffer+(cy+y)*240+cx;
      auto src=glass+(y+70)*W+48;
      memcpy(dest-48,src-48,W*2);
      if(!blinking && abs(y)>38)continue;
      for(int x=-48;x<48;x++){
        if(blinking){
          int col=x+48;
          int line=abs(y-edge[col]);
          if(line<=2){dest[x]=0x07ff;continue;}
          if(y<top[col] || y>bottom[col] || (open<.06f && abs(x)>32)){
            dest[x]=0;
            continue;
          }
        }
        if(abs(y)>38 || abs(x)>33)continue;
        int ix=x-dx,iy=y-dy;
        int radius=ix*ix+iy*iy;
        uint16_t color=src[x];
        if(radius<529) color=iris[(iy+23)*47+ix+23];
        int hx=x-sx,hy=y-sy;
        int shine=hx*hx+hy*hy;
        if(shine<=64)color=shine<50?0xffff:0xbfff;
        else if(sq(hx-14)+sq(hy-8)<10)color=0xefff;
        else if(sq(ix-9)+sq(iy-12)<5)color=0x57ff;
        dest[x]=color;
      }
    }
  }
public:
  uint32_t blinks=0,looks=0;
  LivingEyes(Adafruit_ST7789 &lcd):GFXcanvas16(240,240,false),display(lcd){}
  bool begin(){
    buffer=(uint16_t*)ps_calloc(240*240,2);
    glass=(uint16_t*)ps_malloc(W*H*2);
    iris=(uint16_t*)ps_malloc(47*47*2);
    smiles=(uint16_t*)ps_malloc(13*70*36*2);
    if(!buffer||!glass||!iris||!smiles)return false;
    for(int y=0;y<H;y++)for(int x=0;x<W;x++)glass[y*W+x]=shell(x-48,y-70);
    for(int y=0;y<47;y++)for(int x=0;x<47;x++)iris[y*47+x]=lens(x-23,y-23);
    for(int j=0;j<=12;j++)for(int y=0;y<36;y++)for(int x=0;x<70;x++)
      smiles[(j*36+y)*70+x]=smile(x-34.5f,y-15,1.0f*j);
    return true;
  }
  void show(int y,int h){display.drawRGBBitmap(0,y,buffer+y*240,240,h);}
  void render(uint32_t now,Mode state,int level){
    float dt=fminf(.06f,(now-previous)*.001f);
    previous=now;
    phase+=dt*1.85f;
    if(phase>628.3185f)phase-=628.3185f;
    if(last!=state || int32_t(now-nextLook)>=0){
      last=state;
      if(state==Thinking){targetX=targetX>0?-.75f:.75f;targetY=-.9f;}
      else if(state==Listening||state==Speaking||state==Offline){targetX=targetY=0;}
      else if(fabsf(targetX)>.3f){targetX=0;targetY=0;}
      else {targetX=(random(2)?1:-1)*random(55,101)*.01f;targetY=random(-65,55)*.01f;}
      nextLook=now+(state==Thinking?850:random(950,2300));
      looks++;
    }
    follow(lookX,vx,targetX,dt);follow(lookY,vy,targetY,dt);
    float rest=state==Offline?.16f:state==Thinking?.83f:1;
    openness+=(rest-openness)*(1-expf(-dt*12));
    int32_t t=now-blinkAt;
    float lid=1;
    if(t>=0){
      lid=t<105?1-smooth(t/105.f):smooth((t-138)/160.f);
      if(t>=298){blinkAt=now+random(2350,5600);blinks++;}
    }
    float breath=sinf(phase);
    int x=lroundf(lookX*8+1.6f*sinf(phase*.57f));
    int y=107+lroundf(lookY*4+2.6f*breath);
    fillRect(0,30,240,189,0);
    eye(62+x,y,lid*openness,-1);
    eye(178+x,max(100L,y+lroundf(lookX*2)),lid*openness,1);
    float target=state==Speaking?level:0;
    jaw+=(target-jaw)*(1-expf(-dt*(target>jaw?32:14)));
    int mouthY=179+lroundf(breath*2+lookY*2);
    for(int row=0;row<36;row++)
      memcpy(buffer+(mouthY+row)*240+85+x/2,smiles+(lroundf(jaw)*36+row)*70,140);
    show(30,189);
  }
  void caption(const char* text,int y,uint16_t color,int scale=1){
    setTextSize(scale);setTextColor(color);
    setCursor((240-6*scale*strlen(text))/2,y);print(text);
  }
};
