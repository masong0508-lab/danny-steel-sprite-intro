#include "hd_canvas.h"
#include "hd_floor_runs.inc"
#include "hd_floor_short_span.h"
#include <string.h>
#include <assert.h>
#include <stdio.h>
static uint32_t ref_texel(unsigned x,unsigned y){
 uint32_t v=(x+31u)*1664525u+(y+79u)*1013904223u;
 v^=v>>13;v*=2246822519u;return v^(v>>11);
}
/* Every short clipped road span at both sample rates, including odd
   far-ray edges and all four packed shade categories. Compare complete
   guarded rows against independently computed scalar road dither. */
static void verify_short_road_spans(void){
 unsigned cases=0;
 for(int step=1;step<=2;step++)
  for(int left=0;left<HD_W;left++)
   for(int len=2;len<=4&&left+len<=HD_W;len++){
    int right=left+len,x=left&~(step-1);
    for(int y=80;y<140;y++){
     if(step!=(y<98?2:1))continue;
     for(unsigned cat=0;cat<4;cat++){
      uint8_t want[HD_W+8],got[HD_W+8];
      memset(want,0xa6,sizeof want);memset(got,0xa6,sizeof got);
      uint8_t *w=want+4,*p=got+4;
      for(int j=left;j<right;j++){
       int sample=j&~(step-1);
       w[j]=(uint8_t)(cat==0?HD_REFLECT:cat==1?HD_ROAD_LIGHT:
                      (sample+y)%17==0?HD_ROAD_COOL:HD_ROAD);
      }
      unsigned ink=cat==0?HD_REFLECT:cat==1?HD_ROAD_LIGHT:HD_ROAD;
      hd_floor_short_span(p,left,right,(uint8_t)ink);
      if(cat>=2u){
       int mark=x+hd_floor_dither_skip[step-1][x+y];
       for(;mark<right;mark+=17*step){
        if(mark>=left)p[mark]=HD_ROAD_COOL;
        if(step==2&&mark+1<right)p[mark+1]=HD_ROAD_COOL;
       }
      }
      assert(!memcmp(want,got,sizeof want));cases++;
     }
    }
   }
 assert(cases==171360u);
 printf("Short road spans: %u guarded exact pixel/dither fixtures\n",cases);
}
/* Independent scalar comparison of every nonempty visibility interval,
   including both odd endpoints, every one-pixel interval, the screen
   borders, odd host pointers and the raw street-bank byte palette. */
static void verify_sample_edges(void){
 unsigned cases=0;
 for(int step=1;step<=2;step++)
  for(int align=0;align<2;align++)
   for(int begin=0;begin<HD_W;begin++)
    for(int end=begin+1;end<=HD_W;end++){
     uint8_t want[HD_W+10],got[HD_W+10];
     for(unsigned i=0;i<sizeof want;i++)want[i]=got[i]=(uint8_t)(i*73u+begin*7u+end);
     uint8_t *w=want+4+align,*p=got+4+align;
     for(int j=begin;j<end;j++)
      w[j]=(uint8_t)((j&~(step-1))*37u+end);
     unsigned edges=hd_floor_save_edges(p,begin,end,step);
     int first=begin&~(step-1),last=(end+step-1)&~(step-1);
     for(int x=first;x<last;x+=step)
      hd_floor_sample_store(p,x,step,(unsigned)(x*37+end));
     hd_floor_restore_edges(p,begin,end,step,edges);
     assert(!memcmp(want,got,sizeof want));cases++;
    }
 assert(cases==115680u);
 printf("Aligned floor samples: %u exact guarded visibility intervals\n",cases);
}
int main(void){
 verify_short_road_spans();
 verify_sample_edges();
 unsigned checks=0,windows=0,dither=0,coverage=0;
 for(int negative=0;negative<2;negative++)
  for(int y=80;y<140;y++){
   int dist=13500/(y-75);if(dist>2304)dist=2304;
   int unit=dist*768/480,step=y<98?2:1,sign=negative?-1:1;
   for(int phase=-4;phase<=4;phase++)for(int x=0;x<240;x+=step){
    int origin=phase*64;
    int old=origin+sign*(((x-120)*unit)>>8);
    int end=x+step;
    while(end<240&&((origin+sign*(((end-120)*unit)>>8))>>4)==(old>>4))end+=step;
    assert(hd_floor_run_next[negative][y-80][x]==end);checks++;
   }
  }
 for(unsigned far=0;far<2u;far++)for(unsigned n=0;n<400u;n++){
  unsigned k=0,step=far?2u:1u;
  while((n+k)%17u)k+=step;
  assert(hd_floor_dither_skip[far][n]==k);dither++;
 }
 for(int i=-2;i<19;i++){
  int ht=17+(int)(ref_texel((unsigned)(i+33),23u)%22u);
  assert(hd_skyline_material[i+2][0]==ht);
  for(int col=0;col<3;col++){
   int w=3+col*7;unsigned bits=hd_skyline_material[i+2][col+1];
   for(int j=0;j<4;j++){
    int h=7+j*9;
    unsigned lit=(h<ht-2)&&((ref_texel((unsigned)(i+41+w),(unsigned)(h+35))&3u)!=0u);
    assert(((bits>>j)&1u)==lit);windows++;
   }
   for(unsigned phase=0;phase<5u;phase++)
    assert((phase==(bits>>4))==((phase+(unsigned)(i+w))%5u==0u));
  }
 }
 /* Wall paint and floor paint cover complementary regions for every
    possible original hit depth, so the lower sky clear is dead work. */
 for(unsigned depth=32;depth<=2304;depth+=32){
  unsigned d=depth>2300?2300:depth,h=20800/(d+60u);
  if(h>150u)h=150u;
  for(unsigned y=80;y<140;y++){
   int wall=y<79u+h/2u;
   int floor=(int)d>(int)(10400u/(y-78u))-60;
   assert(wall!=floor);coverage++;
  }
 }
 printf("Floor runs: %u exact camera-phase spans, %u dither offsets, %u skyline cells, %u complementary wall/floor rows\n",checks,dither,windows,coverage);
 return 0;
}
