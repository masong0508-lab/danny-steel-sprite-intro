#include "hd_stone_rain.h"
#include "hd_floor_static.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t a[HD_BYTES+16],b[HD_BYTES+16];
static uint32_t hash(unsigned x,unsigned y){
 uint32_t n=(x+31u)*1664525u+(y+79u)*1013904223u;
 n^=n>>13;n*=2246822519u;return n^(n>>11);
}
static unsigned ref_stone(unsigned x,unsigned y){
 if(x<8u||y<7u)return HD_MORTAR;
 if(x>244u||y>244u)return HD_STONE_DARK;
 return ((x>>5)^(y>>6))&1u?HD_STONE_LIT:HD_STONE;
}
static void compare(unsigned t){
 memset(a,0xA6,sizeof a);memset(b,0xA6,sizeof b);
 memset(a+8,HD_ROAD,HD_BYTES);memset(b+8,HD_ROAD,HD_BYTES);
 for(unsigned i=0;i<24u;i++){
  uint32_t v=hash(i+31u,i*7u+41u);
  int x=(int)((v+t*2u)%252u)-8;
  int y=20+(int)(((v>>9)+t*3u)%116u);
  hd_line(a+8,x,y,x-2,y+4+(int)(i&3u),
          (i&3u)==0u?HD_STONE_LIT:HD_GLASS_LIT);
 }
 hd_rain_draw(b+8,t);
 assert(!memcmp(a,b,sizeof a));
 for(unsigned i=0;i<8u;i++)assert(b[i]==0xA6&&b[HD_BYTES+8+i]==0xA6);
}
static void verify_projected_static(void){
 unsigned cases=0,samples=0;
 for(int neg=0;neg<2;neg++)for(int phase=0;phase<4;phase++)
  for(int y=80;y<140;y++){
   int dist=13500/(y-75);if(dist>2304)dist=2304;
   int unit=dist*768/480,step=y<98?2:1,sign=neg?-1:1;
   for(int offset=0;offset<2;offset++)
    for(int along=0;along<2;along++)for(int state=0;state<4;state++)
     for(unsigned kind=4u;kind<=5u;kind++){
      int origin=phase*64+offset*17-256;
      int fixed=state==0?0:state==1?255:state==2?(along?64:32):16;
      uint8_t want[HD_W+12],got[HD_W+12];
      memset(want,0xA6,sizeof want);memset(got,0xA6,sizeof got);
      uint8_t *ref=want+4+offset,*row=got+4+offset;
      int begin=step*3,end=HD_W-step*2,x=begin;
      for(int i=begin;i<end;i+=step){
       int v=origin+sign*(((i-120)*unit)>>8);
       unsigned ink=kind==4u?HD_BRICK_DARK:
        along?ref_stone((unsigned)v&255u,(unsigned)fixed):ref_stone((unsigned)fixed,(unsigned)v&255u);
       for(int k=0;k<step;k++)ref[i+k]=(uint8_t)ink;
       samples+=(unsigned)step;
      }
      while(x<end){
       int q=origin*256+sign*(x-120)*unit+(sign<0?255:0);
       int expected=x+step;
       while(expected<end&&
         ((origin+sign*(((expected-120)*unit)>>8))>>8)==(q>>16))
        expected+=step;
       int next=hd_floor_static_tile(row,x,end,q,sign*unit*step,y,origin,fixed,along,kind);
       assert(next==expected);x=next;
      }
      assert(!memcmp(want,got,sizeof want));cases++;
     }
  }
 assert(cases==15360u);
 printf("Projected static materials: %u guarded rows, %u original sample pixels\\n",cases,samples);
}
int main(void){
 verify_projected_static();
 unsigned count=0;
 for(unsigned y=0;y<256u;y++)for(unsigned x=0;x<256u;x++){
  unsigned c=ref_stone(x,y);
  assert(hd_stone_strip(1,y)[x]==c&&hd_stone_strip(0,x)[y]==c);
 }
 for(unsigned t=0;t<5000u;t+=7u){compare(t);count++;}
 for(unsigned i=0;i<256u;i++){
  compare(UINT32_MAX-i);compare(0x7fffffffu+i);compare(0x55555555u+i);count+=3u;
 }
 printf("Flagstone: 131072 exact shade samples. Rain: %u guarded full frames including unsigned wraps\n",count);
 return 0;
}
