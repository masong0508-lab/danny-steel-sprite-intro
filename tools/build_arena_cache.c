/* Bake exact native pixels from the same projection code as the ROM. */
#include "hd_arena_cache.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>
static uint8_t canvas[HD_BYTES];
int main(int argc,char **argv){
 if(argc!=2)return 2;
 uint8_t map[ARENA_MAP_BYTES];int positions[ARENA_CAMERA_COUNT];
 unsigned used=0;memset(map,255,sizeof map);
 for(unsigned from=0;from<3u;from++)for(unsigned to=0;to<3u;to++){
  if(from+1u<to||to+1u<from)continue;
  for(unsigned n=0;n<=BRAWL_SIDE_TICKS;n++){
   int x=brawl_lateral(to,(from<<4)|n);
   unsigned i=0;
   for(;i<used;i++)if(arena_camera_x(x)==arena_camera_x(positions[i])&&arena_camera_yaw(x)==arena_camera_yaw(positions[i]))break;
   if(i==used){if(used>=ARENA_CAMERA_COUNT)return 1;positions[used++]=x;}
   map[x-ARENA_X_MIN]=(uint8_t)i;
  }
 }
 if(used!=ARENA_CAMERA_COUNT)return 1;
 FILE *out=fopen(argv[1],"wb");if(!out)return 1;
 if(fwrite(map,1,sizeof map,out)!=sizeof map)return 1;
 for(unsigned i=0;i<used;i++)for(unsigned rival=0;rival<ARENA_RIVALS;rival++){
  memset(canvas,0,sizeof canvas);hd_arena_background_draw(canvas,rival,positions[i]);
  for(unsigned k=ARENA_TOP*HD_W;k<ARENA_BOTTOM*HD_W;k++)if(canvas[k]<32u||canvas[k]>=64u)return 1;
  if(fwrite(canvas+ARENA_TOP*HD_W,1,ARENA_ROOM_BYTES,out)!=ARENA_ROOM_BYTES)return 1;
 }
 if(fclose(out))return 1;
 printf("Arena: %u exact camera poses, %u room images, %u ROM bytes\n",used,used*ARENA_RIVALS,ARENA_MAP_BYTES+used*ARENA_RIVALS*ARENA_ROOM_BYTES);
 return 0;
}
