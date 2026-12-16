#include <vector>
#include <algorithm>
#include <cassert>
#include <set>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string_view>
#include <cstdint>
using namespace std;
void* ps_malloc(size_t n){return malloc(n);}
#include <cstring>
struct TFT_eSprite {
 uint16_t pixels[57600];void *getPointer(){return pixels;}
 void fillSprite(uint16_t c){fill_n(pixels,57600,__builtin_bswap16(c));}
 void put(int x,int y,int c){if(unsigned(x)<240&&unsigned(y)<240)pixels[y*240+x]=__builtin_bswap16(c);}
 void drawFastVLine(int x,int y,int h,int c){for(int i=0;i<h;i++)put(x,y+i,c);}
 void drawLine(int x,int y,int u,int v,int c){
   int n=max(1,max(abs(x-u),abs(y-v)));for(int j=0;j<=n;j++)put(x+(u-x)*j/n,y+(v-y)*j/n,c);
 }
 void fillCircle(int x,int y,int r,int c){for(int i=-r;i<=r;i++)for(int j=-r;j<=r;j++)if(i*i+j*j<=r*r)put(x+i,y+j,c);}
 void fillTriangle(int x,int y,int u,int v,int w,int z,int c){for(int i=0;i<80;i++)drawLine(x,y,u+i*(w-u)/80,v+i*(z-v)/80,c);}
};
struct grokEyes {
 TFT_eSprite s;
 TFT_eSprite& sprite(){return s;}
 void paintContour(float *x,float*y,int c){
  for(int j=0;j<240;j++){
   vector<int> xs;
   for(int a=0;a<48;a++){int b=(a+1)%48;if((y[a]>j)!=(y[b]>j))xs.push_back(x[a]+(j-y[a])*(x[b]-x[a])/(y[b]-y[a]));}
   sort(xs.begin(),xs.end());
   for(int k=1;k<xs.size();k+=2)s.drawLine(xs[k-1],j,xs[k],j,c);
  }
 }
};
namespace grok_eyes{constexpr int kContourPoints=48;}
struct Look {uint16_t bg=0,eye=0x7ff;};
unsigned tick=0;
unsigned millis(){return tick;}
static int rng=0;
unsigned esp_random(){return rng++;}
struct {void println(const char*){abort();} void printf(const char*,...){} } Serial;
template<class T>T constrain(T v,T a,T b){return clamp(v,a,b);}
#include "morph.h"
extern "C" size_t tinfl_decompress_mem_to_mem(void* dst,size_t cap,const void* src,size_t len,int){
  auto i=(const uint8_t*)src-atlasData;
  ifstream f("raw/"+to_string(i),ios::binary);
  f.read((char*)dst,cap);return f.gcount();
}
int main(){
 grokEyes eyes;
 auto &s=eyes.s;
 Look look;
 Morph m;
 assert(m.begin(s));m.background(0);
 s.fillSprite(0);
 for(int x:{80,160})for(int y=85;y<133;y++)fill_n(s.pixels+y*240+x-15,30,0xff07);
 int frames=0,worst=99999;
 ofstream out("flow.raw",ios::binary);
 for(int j=0;j<254;j++){
   int id=(j*107+250)%254+1;
   m.cue(id,1140);unsigned start=tick;
   bool demo=j<5;
   ofstream outAction("raw/"+to_string(id)+".anim",ios::binary);
   int size=id<6?16:atlasIndex[id-6].frames;
   int ms=id<6?1400:atlasIndex[id-6].ms;
   set<size_t> seen;
   for(int k=0;k<57+size;k++){
     tick=start+(k<57?k*1462/57:1462+((k-57)*ms+size-1)/size);
     assert(m.render(eyes,look,0));
     int n=0;
     for(auto c:s.pixels){if(k>=57)assert(!c||c==__builtin_bswap16(sceneColors[id]) || (id==1 && c==__builtin_bswap16(0xfd03)) || (id>=6 && c==__builtin_bswap16(atlasIndex[id-6].accent)));n+=c!=0;}
     assert(n>=100);
     worst=min(n,worst);
     if(demo)out.write((char*)s.pixels,sizeof s.pixels);
     if(k>=57){
       outAction.write((char*)s.pixels,sizeof s.pixels);
       seen.insert(hash<string_view>{}(string_view((char*)s.pixels,sizeof s.pixels)));frames++;
       if(k==57+size/4)ofstream("raw/"+to_string(id)+".rgb",ios::binary).write((char*)s.pixels,sizeof s.pixels);
     }
   }
   assert(seen.size()>=6);
   // No idle callback and no new cue: the narrator must reappear on its own.
   tick=start+4461;
   assert(m.render(eyes,look,0) && m.hiddenEyes());
   tick=start+4462;
   assert(m.render(eyes,look,0) && !m.hiddenEyes());
   for(int k=0;k<=22;k++){
     s.fillSprite(0);
     for(int x:{80,160})for(int y=85;y<133;y++)fill_n(s.pixels+y*240+x-15,30,0xff07);
     tick=start+4462+k*50;
     assert(m.render(eyes,look,0)==(k<22));
   }
   assert(!m.busy());
 }
 cout<<"scenes 254, action frames "<<frames<<", transitions "<<254*57<<", minimum area "<<worst<<endl;
}
