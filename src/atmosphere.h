#pragma once
#include "look.h"

// One quiet layer at a time. Every primitive is clipped to empty background.
// The codes are shared with cloud/morph.py.
class Atmosphere {
public:
  enum Kind:uint8_t {None,Rain,Sea,Embers,Snow,Stars,Leaves,Bubbles,Hearts,Notes,Petals,Glow};
  static Kind trace(int id){
    switch(id){
      case 2:case 140:case 141:return Rain;
      case 1:case 56:case 57:case 58:case 134:case 135:case 136:
      case 212:case 213:case 214:case 251:return Sea;
      case 86:case 133:case 142:case 181:case 253:return Embers;
      case 111:case 112:case 138:case 205:return Snow;
      case 5:case 247:return Hearts;
      case 248:case 249:case 193:return Notes;
      case 252:case 14:case 15:case 46:return Leaves;
      case 3:case 137:case 174:return Bubbles;
      case 89:case 104:case 215:return Petals;
      default:
        if(id>=66 && id<=81)return Bubbles;
        if(id>=116 && id<=122)return Leaves;
        if(id>=124 && id<=128)return Petals;
        if((id>=146 && id<=165)||(id>=87 && id<=94)||(id>=207 && id<=211)||id==250)return Stars;
        return Glow;
    }
  }
private:
  Kind ambient=None,after=None;
  uint32_t ambientAt=0,afterAt=0;
  bool blinkDue=false;
  uint16_t *pixels=nullptr, bg=0,ink=0;
  static constexpr int maxDots=1536;
  uint16_t dots[maxDots];
  int used=0;
  static float frac(float x){return x-floorf(x);}
  static uint16_t tint(uint16_t a,uint16_t b,float f){
    int k=int(256*constrain(f,0.f,1.f));
    // Mixing red and blue in one word leaks fractional red into blue.
    auto channel=[&](int mask){return (((a&mask)*(256-k)+(b&mask)*k)>>8)&mask;};
    return __builtin_bswap16(uint16_t(channel(0xf800)|channel(0x07e0)|channel(31)));
  }
  void dot(int x,int y){
    if(x<6||x>=234||y<6||y>=234||used>=maxDots)return;
    if(x>35&&x<205&&y>53&&y<217)return;
    int pos=y*240+x;
    if(pixels[pos]!=bg)return;
    pixels[pos]=ink; dots[used++]=pos;
  }
  void spark(int x,int y,int r){
    for(int k=-r;k<=r;k++){dot(x+k,y);dot(x,y+k);}
    if(r>2)for(int a:{-1,1})for(int b:{-1,1})dot(x+a,y+b);
  }
  void ring(int x,int y,int r){
    for(int a=-r;a<=r;a++){
      int b=int(.5f+sqrtf(float(r*r-a*a)));
      dot(x+a,y+b);dot(x+a,y-b);dot(x+b,y+a);dot(x-b,y+a);
    }
    dot(x-1,y-r+1);
  }
public:
  void reset(){ambient=None;after=None;blinkDue=false;used=0;}
  // Remove particles before taking the source mask for a new morph.
  void erase(){
    if(pixels)for(int i=0;i<used;i++)pixels[dots[i]]=bg;
    used=0;
  }
  void set(Kind k,uint32_t now){if(k&&k<=Glow){ambient=k;ambientAt=now;}}
  void returned(int id,uint32_t now){
    after=trace(id);afterAt=now;
    blinkDue=(after==Embers||after==Rain||after==Sea||after==Bubbles);
    Serial.printf("TRAIL scene=%d kind=%d ms=%u\n",id,int(after),now);
  }
  bool blink(uint32_t now){
    if(!blinkDue || now-afterAt<240)return false;
    blinkDue=false;return now-afterAt<700;
  }
  void draw(TFT_eSprite &s,const Look &l,uint32_t now){
    used=0;
    if(!l.motion)return;
    if(now-ambientAt>=4300)ambient=None;
    if(now-afterAt>=2300)after=None;
    Kind k=after?after:ambient;
    if(!k)return;
    float t=.001f*(now-(after?afterAt:ambientAt));
    float opacity=min(1.f,t*6)*min(1.f,((after?2.3f:4.3f)-t)*1.45f);
    if(!after && now-afterAt<2600 && afterAt)opacity*=float(now-afterAt-2300)/300;
    if(opacity<=.01f)return;
    pixels=(uint16_t*)s.getPointer();bg=__builtin_bswap16(l.bg);
    static const uint16_t palette[]={0,0x459f,0x35fe,0xfd02,0xdfff,0xff51,0x76eb,0x65df,0xfaab,0xc51f,0xfcb8,0xff95};
    uint16_t color=k==Glow?l.eye:palette[k];
    if(k==Sea){
      for(int j=0;j<2;j++)for(int x=9+14*j;x<231-14*j;x++){
        ink=tint(l.bg,color,opacity*(j?.31f:.72f));
        int y=222+j*8+2.35f*sinf(.088f*x+3.1f*t+j)+1.2f*cosf(.15f*x-2*t);
        dot(x,y);dot(x,y+1);
      }
    }
    int n=k==Rain?24:k==Sea?6:k==Glow?7:k==Hearts||k==Notes?6:14;
    for(int i=0;i<n;i++){
      float seed=frac(.618034f*i+.13f),u=frac(t*(.45f+.31f*seed)+i*.38197f);
      int side=i&1?1:-1;
      int x=120+side*(91+int(16*seed))+int(5*sinf(i+4*t));
      int y=222-int(209*u);
      float pulse=sinf(PI*u);
      ink=tint(l.bg,color,opacity*pulse*(.58f+.4f*seed));
      switch(k){
        case Rain:
          if(i%3==0){x=19+int(202*seed);y=10+int(41*frac(t*1.9f+seed));}
          else y=10+int(208*frac(t*(.92f+seed*.3f)+seed));
          for(int b=0;b<10;b++){dot(x-b/4,y+b);dot(x-b/4+1,y+b);}
          break;
        case Embers:{
          float rise=frac(t*(.53f+.35f*seed)+.272f*i);
          x+=int(5*sinf(9*rise+i));y=229-int(217*rise);
          ink=tint(l.bg,i%3?0xfd02:0xf926,opacity*(1-rise));
          for(int b=0;b<4;b++){dot(x,y+b);dot(x+1,y+b);}
          if(i%3==0)spark(x,y,2);
          break;
        }
        case Snow:case Leaves:case Petals:
          y=11+int(211*u);
          if(i%3==0){x=15+int(210*seed);y=10+int(40*u);}
          if(k==Snow)spark(x,y,2+int(2*pulse));
          else for(int a=-4;a<=4;a++)for(int b=-2;b<=2;b++)
            if(a*a+4*b*b<=16)dot(x+a,y+b+int(a*sinf(t*3+i)));
          break;
        case Bubbles:case Sea:
          if(k==Sea)y=221-int(62*u);
          ring(x,y,2+int(3*pulse));break;
        case Hearts:
          for(int b=-4;b<=4;b++){
            int h=abs(b);
            for(int a=h==0?0:-2+(h==4);a<=5-h;a++)dot(x+b,y+a);
          }
          break;
        case Notes:
          ring(x,y,2);for(int a=0;a<10;a++)dot(x+2,y-a);
          for(int a=0;a<5;a++)dot(x+2+a,y-9+a/2);break;
        default:
          if(i%2==0){x=17+int(203*seed);y=14+int(28*frac(seed*7));}
          else y=16+int(199*seed);
          spark(x,y,1+int(3*pulse));break;
      }
    }
  }
};
