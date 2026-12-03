#include "hd_arena_cache.h"
#include "story_brawl.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t want[HD_BYTES],actual[HD_BYTES];
int main(void){
 unsigned count=0;
 for(unsigned rival=0;rival<3u;rival++)for(unsigned from=0;from<3u;from++)for(unsigned to=0;to<3u;to++){
  if(from+1u<to||to+1u<from)continue;
  for(unsigned n=0;n<=8u;n++){
   int x=brawl_lateral(to,(from<<4)|n);
   memset(want,0xA5,sizeof want);memset(actual,0xA5,sizeof actual);
   hd_arena_background_draw(want,rival,x);
   assert(hd_arena_cached_room(actual,rival,x));
   assert(!memcmp(want+ARENA_TOP*HD_W,actual+ARENA_TOP*HD_W,ARENA_ROOM_BYTES));
   for(int y=0;y<HD_H;y++)if(y<ARENA_TOP||y>=ARENA_BOTTOM)
    for(int k=0;k<HD_W;k++)assert(actual[y*HD_W+k]==0xA5);
   count++;
  }
 }
 assert(count==189u);
 assert(!hd_arena_cached_room(actual,0,-45));
 assert(!hd_arena_cached_room(actual,3,0));
 assert(!hd_arena_cached_room(actual,0,1));
 puts("Arena cache: 189 exact live-room comparisons; invalid poses rejected");
 return 0;
}
