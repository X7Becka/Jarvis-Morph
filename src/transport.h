#pragma once
#include "atlas_motion.h"

// Signed distances, in thirds of one 2x2 cell. Negative is inside the ink.
// A travelling shear advects the two fields in opposite directions. The
// zero contour can branch and reconnect anywhere on the display.
class InkTransport {
  static constexpr int W=120, count=W*W;
  struct Field {
    int16_t d[count];
    static int relax(int a,int b,int cost){
      if(a<0)return b>=0?-1:max(a,b-cost);
      return b<0?1:min(a,b+cost);
    }
    void scan(const uint16_t *image,uint16_t bg){
      for(int y=0;y<W;y++){
        auto row=image+480*y;
        for(int x=0;x<W;x++,row+=2){
          int n=(row[0]!=bg)+(row[1]!=bg)+(row[240]!=bg)+(row[241]!=bg);
          int v=n==4?-512:n?-1:512;
          int i=y*W+x;
          if(x)v=relax(v,d[i-1],3);
          if(y){
            v=relax(v,d[i-W],3);
            if(x)v=relax(v,d[i-W-1],4);
            if(x+1<W)v=relax(v,d[i-W+1],4);
          }
          d[i]=v;
        }
      }
      for(int y=W-1;y>=0;y--)for(int x=W-1;x>=0;x--){
        int i=y*W+x,v=d[i];
        if(x+1<W)v=relax(v,d[i+1],3);
        if(y+1<W){
          v=relax(v,d[i+W],3);
          if(x)v=relax(v,d[i+W-1],4);
          if(x+1<W)v=relax(v,d[i+W+1],4);
        }
        d[i]=v;
      }
    }
    int sample(int x,int y)const{
      x=constrain(x,0,16*(W-1)-1);y=constrain(y,0,16*(W-1)-1);
      auto r=d+(y>>4)*W+(x>>4);
      int a=x&15,b=y&15;
      return ((r[0]*(16-a)+r[1]*a)*(16-b)+(r[W]*(16-a)+r[W+1]*a)*b)>>8;
    }
  };
  Field *from=nullptr,*to=nullptr;
  uint16_t *image=nullptr,background=0;
  bool pending=false;
  int style=-1,dir=1;
  static float ease(float p){return p*p*(3-2*p);}
  static uint16_t blend565(uint16_t a,uint16_t b,int k){
    return ((((a&0xf81f)*(256-k)+(b&0xf81f)*k)>>8)&0xf81f)
          |((((a&0x07e0)*(256-k)+(b&0x07e0)*k)>>8)&0x07e0);
  }
public:
  bool begin(TFT_eSprite &s){
    image=(uint16_t*)s.getPointer();
    from=(Field*)ps_malloc(sizeof(Field)*2);
    if(!from || !image)return false;
    to=from+1;return true;
  }
  void capture(int id,int ms,bool){
    from->scan(image,background);
    pending=true;
    int i=esp_random()%(style<0?7:6);
    if(style>=0 && i>=style)i++;
    style=i;dir=(esp_random()&1)?1:-1;
    Serial.printf("FLOW %d %d %d %d\n",id,style,dir,ms);
  }
  void setBackground(uint16_t bg){background=__builtin_bswap16(bg);}
  bool needPose()const{return pending;}
  void render(TFT_eSprite &s,uint16_t bg,uint16_t source,uint16_t dest,float p){
    if(p>=1)return;
    if(pending){to->scan(image,background);pending=false;}
    float q=ease(p),swell=4*q*(1-q),angle=dir*2*PI*p;
    int mix=int(256*q);
    uint16_t ink=__builtin_bswap16(blend565(source,dest,mix));
    s.fillSprite(bg);
    // Axis lookup tables avoid per-pixel trig. Deformation falls to zero
    // at both ends, so the exact animated pose takes over without a cut.
    int dx[W],dy[W],wave[W],edge[W];
    for(int i=0;i<W;i++){
      float z=i-59.5f;
      float u=sinf(.082f*z+angle),v=cosf(.12f*z-angle*1.3f);
      float a=0,b=0;
      switch(style){
        case 0:a=15*u;b=8*v;break;
        case 1:a=.48f*z+6*v;b=-.48f*z+6*u;break;
        case 2:a=8*v;b=16*sinf(z*.056f+angle);break;
        case 3:a=14*u+5*v;b=14*v;break;
        case 4:a=.37f*z+11*u;b=-.37f*z+10*v;break;
        case 5:a=13*cosf(.055f*z-angle);b=10*u+6*v;break;
        default:a=17*u;b=12*sinf(z*.11f+angle);break;
      }
      dx[i]=int(a*16*swell*dir);dy[i]=int(b*16*swell);
      wave[i]=int(swell*(6*u+4*v));
      edge[i]=int(max(0.f,fabsf(z)-50)*10);
    }
    int last[W]={},row[W];
    for(int y=0;y<W;y++){
      for(int x=0;x<W;x++){
        int a=from->sample(16*x-dx[y],16*y-dy[x]);
        int b=to->sample(16*x+dx[y],16*y+dy[x]);
        // A broad moving bridge of ink joins widely separated components.
        int d=((256-mix)*a+mix*b)>>8;
        int spread=int(swell*23)+wave[x]+wave[y];
        int rim=edge[x]+edge[y];
        row[x]=d-spread+int(swell*rim);
      }
      auto line=image+480*y;
      for(int x=0;x<W;x++){
        int n=x?x-1:x,v=row[x],l=row[n];
        if(v<=0)line[2*x+241]=ink;
        if(l+v<=0)line[2*x+240]=ink;
        if(last[x]+v<=0)line[2*x+1]=ink;
        if(last[n]+last[x]+l+v<=0)line[2*x]=ink;
      }
      memcpy(last,row,sizeof row);
    }
  }
};
