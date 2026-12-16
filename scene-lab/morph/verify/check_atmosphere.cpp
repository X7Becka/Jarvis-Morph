#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
using namespace std;
constexpr float PI=3.14159265f;
template<class T>T constrain(T x,T a,T b){return clamp(x,a,b);}
struct TFT_eSprite {uint16_t pixels[57600]={}; void* getPointer(){return pixels;}};
struct {void printf(const char*,...){} } Serial;
#include "atmosphere.h"
int main(){
  Look look;
  TFT_eSprite sprite;
  Atmosphere sky;
  for(int id=1;id<=254;id++)assert(Atmosphere::trace(id)>0 && Atmosphere::trace(id)<=11);
  for(int k=1;k<=11;k++){
    sky.set(Atmosphere::Kind(k),100);
    sky.draw(sprite,look,1000);
    int dots=0,last=0;
    for(int i=0;i<57600;i++)if(sprite.pixels[i]){
      int x=i%240,y=i/240;
      assert(x<36||x>=205||y<54||y>=217);
      if(k==3)assert((__builtin_bswap16(sprite.pixels[i])&31)<=6);
      dots++;last=i;
    }
    assert(dots>0);
    sky.erase();
    sprite.pixels[last]=65535;
    sky.draw(sprite,look,1000);
    sky.erase();
    assert(sprite.pixels[last]==65535);
    sprite.pixels[last]=0;
    sky.draw(sprite,look,4400);
    for(auto pixel:sprite.pixels)assert(!pixel);
  }
  sky.returned(86,5000);
  assert(!sky.blink(5239)&&sky.blink(5240)&&!sky.blink(5241));
  sky.draw(sprite,look,7300);
  for(auto pixel:sprite.pixels)assert(!pixel);
  puts("11 effects and 254 scene mappings OK");
}
