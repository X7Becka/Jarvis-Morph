#pragma once
#include "atlas.h"
#include <esp32s3/rom/miniz.h>

// Only the current action occupies PSRAM. All frames share one bit per pixel.
class AtlasMotion {
  static constexpr int side=176,bytes=side*side/8,limit=32;
  uint8_t *frames=nullptr;
  int loaded=0;
public:
  bool begin(){
    frames=(uint8_t*)ps_malloc(limit*bytes);
    return frames!=nullptr;
  }
  bool draw(TFT_eSprite &s,int id,uint32_t elapsed,uint32_t travel,uint16_t ink){
    const auto &entry=atlasIndex[id-6];
    int count=entry.frames*(entry.accent?2:1);
    if(loaded!=id){
      loaded=0;
      if(count>limit || tinfl_decompress_mem_to_mem(frames,limit*bytes,
        atlasData+entry.offset,entry.bytes,0)!=count*bytes)return false;
      loaded=id;
    }
    const uint8_t *p=frames+((elapsed%entry.ms)*entry.frames/entry.ms)*bytes;
    uint16_t *pixels=(uint16_t*)s.getPointer();
    uint16_t c=__builtin_bswap16(ink),detail=__builtin_bswap16(entry.accent);
    // Bound the traverse to the display margin. The whole action advances,
    // so the planted paws remain locked to the passing ground.
    int offset=entry.frames==20 ? -16+int(32*min(travel,1600u)/1600) : 0;
    int x0=(240-entry.width)/2,y0=(240-entry.height)/2;
    uint8_t sample[220];
    for(int x=0;x<entry.width;x++)sample[x]=entry.x+(2*x+1)*entry.w/(2*entry.width);
    for(int y=0;y<entry.height;y++){
      int v=entry.y+(2*y+1)*entry.h/(2*entry.height);
      auto row=pixels+(y+y0)*240+x0+offset;
      auto bits=p+v*(side/8);
      for(int x=0;x<entry.width;x++){
        int u=sample[x];
        unsigned mask=128>>(u&7);
        if(bits[u>>3]&mask)
          row[x]=(entry.accent && (bits[entry.frames*bytes+(u>>3)]&mask))?detail:c;
      }
    }
    return true;
  }
};
