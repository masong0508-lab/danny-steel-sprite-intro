#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "hd_potheads_film.h"

static unsigned count_rim(const uint8_t *p,int x,int y,int radius){
 unsigned count=0;
 for(int j=y-radius;j<=y+radius;j++)for(int i=x-radius;i<=x+radius;i++){
  if(i<0||i>=240||j<0||j>=135)continue;
  uint8_t shade=p[j*240+i];
  if(shade==HD_PAPER||shade==20u||shade==HD_STONE_LIT)count++;
 }
 return count;
}
/* One valid independently addressed picture at the last table slot. The
   other offsets are outside this request. Deliberately invalidate each
   boundary reached by the decoder, including a truncated ROM bank. */
static void malformed_cache(void){
 uint32_t words[256]={0},out_words[HD_BYTES/4u];
 uint8_t *bank=(uint8_t *)(void *)words,*out=(uint8_t *)(void *)out_words;
 unsigned start=POT_TRAFFIC_HEADER_BYTES+4u,n=start;
 words[POT_TRAFFIC_HEADER_BYTES/4u]=0x2a2a2a2au;
 bank[n++]=0u; /* word dictionary slot 0 */
 unsigned remain=ROTO_WORDS-1u;
 while(remain){unsigned run=remain<56u?remain:56u;bank[n++]=(uint8_t)(143u+run);remain-=run;}
 words[0]=POT_TRAFFIC_MAGIC;words[1]=POT_TRAFFIC_FRAMES;words[2]=n;words[3]=1u;
 words[4]=start;words[3u+POT_TRAFFIC_FRAMES]=start;words[4u+POT_TRAFFIC_FRAMES]=n;
 assert(pot_traffic_unpack(out,words,n,102u));
 for(unsigned i=0;i<HD_BYTES;i++)assert(out[i]==(i<ROTO_PIXELS?42u:HD_INK));
 assert(!pot_traffic_unpack(out,words,n,103u));
 assert(!pot_traffic_unpack(out,words,n-1u,102u));
 assert(!pot_traffic_unpack(out,words,8u,102u));
 words[3u+POT_TRAFFIC_FRAMES]=n;assert(!pot_traffic_unpack(out,words,n,102u));
 words[3u+POT_TRAFFIC_FRAMES]=start-1u;assert(!pot_traffic_unpack(out,words,n,102u));
 words[3u+POT_TRAFFIC_FRAMES]=start;words[5]=n+1u;
 assert(!pot_traffic_unpack(out,words,n,0u));
 bank[start]=1u;assert(!pot_traffic_unpack(out,words,n,102u)); /* invalid word */
 bank[start]=144u;assert(!pot_traffic_unpack(out,words,n,102u)); /* no preceding word */
 bank[start]=200u;assert(!pot_traffic_unpack(out,words,n,102u)); /* no preceding row */
 bank[start]=0;bank[n-1u]=199u;assert(!pot_traffic_unpack(out,words,n,102u)); /* oversized run */
 bank[n-1u]=128u;assert(!pot_traffic_unpack(out,words,n,102u)); /* truncated word */
}
int main(void){
 malformed_cache();
 /* Approximate wheel centres independently observed in the native-sized
    owner reference. One top-cropped car crosses from a near side profile
    into the receding rear view. At EOF it is still on the upper right. */
 static const struct {unsigned frame;int x,y,r,min;} wheels[]={
  {5,29,6,7,18},{10,93,14,6,12},{20,70,10,7,15},
  {20,164,22,5,6},{35,152,21,5,4},{60,189,30,4,3},{102,191,37,4,2}
 };
 struct {uint8_t guard1[16],pixels[HD_BYTES],guard2[16];} canvas;
 uint8_t prev[ROTO_PIXELS];unsigned moving_cars=0;
 memset(&canvas,0xa5,sizeof canvas);
 /* One physical shadow changes value where it crosses from road to
    concrete. Both values must survive the actual vehicle pass below. */
 montage_traffic_back(canvas.pixels);
 assert(canvas.pixels[30u*HD_W+100u]==HD_ROAD);
 assert(canvas.pixels[109u*HD_W+65u]==HD_ROAD_COOL);
 assert(canvas.pixels[115u*HD_W+125u]==HD_CHALK);
 for(unsigned k=0;k<sizeof wheels/sizeof wheels[0];k++){
  pot_montage_traffic(canvas.pixels,2u*wheels[k].frame);
  if(count_rim(canvas.pixels,wheels[k].x,wheels[k].y,wheels[k].r)<(unsigned)wheels[k].min){
   fprintf(stderr,"missing measured wheel at source frame %u (%d,%d)\n",wheels[k].frame,wheels[k].x,wheels[k].y);
   return 1;
  }
 }
 for(unsigned k=0;k<103u;k++){
  pot_montage_traffic(canvas.pixels,2u*k);
  if(k){
   /* The sign-holder, his legs and the curb stay locked beneath passing traffic. */
   assert(!memcmp(prev+50u*240,canvas.pixels+50u*240,85u*240));
   if(memcmp(prev,canvas.pixels,50u*240))moving_cars++;
  }
  memcpy(prev,canvas.pixels,sizeof prev);
  pot_montage_traffic(canvas.pixels,2u*k+1u);
  assert(!memcmp(canvas.pixels,prev,ROTO_PIXELS));
  for(unsigned j=0;j<HD_BYTES;j++)
   assert(j<ROTO_PIXELS?canvas.pixels[j]<64u:canvas.pixels[j]==HD_INK);
 }
 assert(moving_cars>=86u);
 pot_montage_traffic(canvas.pixels,1000u);assert(!memcmp(prev,canvas.pixels,ROTO_PIXELS));
 for(unsigned k=0;k<16u;k++)assert(canvas.guard1[k]==0xa5&&canvas.guard2[k]==0xa5);
 printf("103 source-time road frames; measured wheel landmarks and locked pavement and %u vehicle changes\n",moving_cars);
 return 0;
}
