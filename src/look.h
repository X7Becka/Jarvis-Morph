#pragma once
// JVS1. Little endian RGB565 followed by bounded byte fields.
struct Look {
  uint16_t bg=0,eye=0x07ff,lip=0xcfff,accent=0x07ff;
  uint8_t scale=126,gap=129,y=103,blink=34,drift=33,motion=1;
  uint8_t idle=25,listen=12,think=6,mouth=1,width=17,baseline=189,thick=2;
  uint8_t cheeks=0,frame=0,labels=1,mirror=0,speak=25;
  bool valid()const{
    return bg!=eye && scale>=70 && scale<=150 && gap>=90 && gap<=160 &&
      y>=80 && y<=120 && (blink==0 || (blink>=10 && blink<=100)) &&
      drift<=100 && motion<=1 && idle<=25 && listen<25 && think<25 &&
      mouth<=4 && width>=9 && width<=36 && baseline>=168 && baseline<=198 &&
      thick>=1 && thick<=4 && cheeks<=2 && frame<=2 && labels<=1 && mirror<=1 && speak<=25;
  }
};
static_assert(sizeof(Look)==26,"JVS1 layout");
