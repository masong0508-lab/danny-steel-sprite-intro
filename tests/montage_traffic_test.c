#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "hd_potheads_film.h"

/* First and last records can independently overlay the same background.
   Validate sizes, alignment, table offsets, word ranges and empty patches. */
static void malformed_cache(void){
 enum { first=POT_TRAFFIC_HEADER_BYTES+ROTO_PIXELS, bytes=first+8 };
 static uint32_t bank[bytes/4u],out[HD_BYTES/4u];
 bank[0]=POT_TRAFFIC_MAGIC;bank[1]=POT_TRAFFIC_FRAMES;bank[2]=bytes;bank[3]=ROTO_PIXELS;
 for(unsigned i=0;i<=POT_TRAFFIC_FRAMES;i++)bank[4+i]=i==POT_TRAFFIC_FRAMES?bytes:first;
 memset((uint8_t *)bank+POT_TRAFFIC_HEADER_BYTES,HD_CHALK,ROTO_PIXELS);
 bank[first/4u]=(1u<<16)|(ROTO_WORDS-1u);bank[first/4u+1u]=0x25252525u;
 uint8_t *canvas=(uint8_t *)(void *)out;
 const unsigned last=POT_TRAFFIC_FRAMES-1u;
 assert(pot_traffic_unpack(canvas,bank,bytes,last));
 assert(canvas[0]==HD_CHALK&&canvas[ROTO_PIXELS-1u]==HD_STONE&&canvas[HD_BYTES-1u]==HD_INK);
 assert(pot_traffic_unpack(canvas,bank,bytes,0u));assert(canvas[ROTO_PIXELS-1u]==HD_CHALK);
 assert(!pot_traffic_unpack(canvas,bank,bytes,POT_TRAFFIC_FRAMES));
 assert(!pot_traffic_unpack(canvas,bank,bytes-4u,last));
 assert(!pot_traffic_unpack(canvas+1,bank,bytes,last));
 assert(!pot_traffic_unpack(canvas,bank,8u,last));
 bank[3u+POT_TRAFFIC_FRAMES]=first-4u;assert(!pot_traffic_unpack(canvas,bank,bytes,last));
 bank[3u+POT_TRAFFIC_FRAMES]=first+1u;assert(!pot_traffic_unpack(canvas,bank,bytes,last));
 bank[3u+POT_TRAFFIC_FRAMES]=bytes+4u;assert(!pot_traffic_unpack(canvas,bank,bytes,last));
 bank[3u+POT_TRAFFIC_FRAMES]=first;
 bank[first/4u]=1u<<16|ROTO_WORDS;assert(!pot_traffic_unpack(canvas,bank,bytes,last));
 bank[first/4u]=2u<<16;assert(!pot_traffic_unpack(canvas,bank,bytes,last));
 bank[first/4u]=0;assert(!pot_traffic_unpack(canvas,bank,bytes,last));
 bank[3]=0;assert(!pot_traffic_unpack(canvas,bank,bytes,0u));
}
int main(void){
 malformed_cache();
 /* Wheel centres read from the registered take, measured in final native
    coordinates. Include both wheels and both sides of each lane entry. */
 static const struct {unsigned f;int x,y;} hubs[]={
  {0,152,52},{0,191,50},{14,186,50},{14,221,48},
  {28,22,62},{28,72,59},{51,118,55},{51,157,53},{74,196,50},
  {105,34,62},{105,78,59},{123,119,55},{123,154,52},{141,191,49}
 };
 struct {uint32_t before[4];uint8_t pixels[HD_BYTES];uint32_t after[4];} shot;
 static uint8_t previous[HD_BYTES],back[HD_BYTES];
 memset(&shot,0xa5,sizeof shot);montage_traffic_back(back);
 for(unsigned k=0;k<sizeof hubs/sizeof hubs[0];k++){
  unsigned dark=0,light=0,change=0;pot_montage_traffic(shot.pixels,hubs[k].f*2u);
  for(int y=hubs[k].y-3;y<=hubs[k].y+3;y++)for(int x=hubs[k].x-3;x<=hubs[k].x+3;x++){
   unsigned at=(unsigned)(y*HD_W+x),ink=shot.pixels[at];
   dark+=ink==HD_INK||ink==HD_ROAD||ink==HD_STONE_DARK||ink==HD_WET;
   light+=ink==HD_CHALK||ink==HD_STONE_LIT||ink==HD_PAPER||ink==HD_STONE;
   change+=ink!=back[at];
  }
  if(dark<5||light<3||change<18){
   fprintf(stderr,"missing traced wheel at picture %u (%d,%d)\n",hubs[k].f,hubs[k].x,hubs[k].y);
   return 1;
  }
 }
 unsigned changed=0;
 for(unsigned f=0;f<POT_TRAFFIC_FRAMES;f++){
  pot_montage_traffic(shot.pixels,f*2u);
  assert(!memcmp(shot.pixels+75*HD_W,back+75*HD_W,60*HD_W));
  assert(!memcmp(shot.pixels,back,25u*HD_W));
  if(f&&memcmp(previous,shot.pixels,ROTO_PIXELS))changed++;
  memcpy(previous,shot.pixels,HD_BYTES);
  pot_montage_traffic(shot.pixels,f*2u+1u);assert(!memcmp(previous,shot.pixels,HD_BYTES));
  for(unsigned i=0;i<HD_BYTES;i++)assert(i<ROTO_PIXELS?shot.pixels[i]<64u:shot.pixels[i]==HD_INK);
 }
 for(unsigned i=0;i<4;i++)assert(shot.before[i]==0xa5a5a5a5u&&shot.after[i]==0xa5a5a5a5u);
 assert(changed>=160u);
 pot_montage_traffic(shot.pixels,1000u);assert(!memcmp(previous,shot.pixels,HD_BYTES));
 printf("164 registered-take pictures, %u traffic changes, three passes, locked foreground and sky\n",changed);
 return 0;
}
