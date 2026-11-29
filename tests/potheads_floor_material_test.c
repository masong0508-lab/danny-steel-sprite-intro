#include "hd_potheads_film.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static struct { uint8_t before[16], pixels[HD_BYTES], after[16]; } frame;
static uint8_t other[HD_BYTES];

enum Material { CLOTH, FLANK, TROUSER, NO_FLANK, FACE, BEARD };
static int matches(unsigned ink,enum Material material){
 switch(material){
 case CLOTH: return ink==HD_GOLD||ink==HD_LAMP;
 case FACE: case FLANK: return ink==HD_SKIN||ink==HD_SKIN_LIT;
 case BEARD: return ink==HD_COPPER||ink==HD_BARK;
 case NO_FLANK: return !matches(ink,FLANK);
 case TROUSER: return ink==HD_ROAD||ink==HD_ROAD_COOL||ink==HD_STONE_DARK||ink==HD_INK;
 }
 return 0;
}
static uint32_t native_hash(const uint8_t *pixels){
 uint32_t hash=2166136261u;
 for(unsigned i=0;i<HD_BYTES;i++)hash=(hash^pixels[i])*16777619u;
 return hash;
}
int main(void){
 /* Small interior windows of visible materials on the original film.
    Scene ink, face and palms must not satisfy a body-material probe. */
 static const struct {unsigned tick;enum Material mat;int x,y,w,h,min;} samples[]={
  {630,CLOTH,76,92,6,5,15}, {640,CLOTH,55,82,5,4,8},
  {650,CLOTH,66,96,7,4,10}, {650,FLANK,81,70,7,8,30},
  {660,CLOTH,58,87,7,6,22}, {670,CLOTH,90,60,4,4,10},
  /* Frame 335 is covered, one side of the face clears the cuff at
     336, and the complete jaw is visible by frames 337 and 338. */
  {672,FACE,89,62,7,6,9}, {672,CLOTH,98,63,4,6,16},
  {674,FACE,92,64,8,4,12}, {676,BEARD,97,73,7,4,9},
  {1030,CLOTH,208,80,4,4,10}, {1040,CLOTH,202,74,9,5,20},
  {1040,CLOTH,207,79,6,3,15}, {1093,CLOTH,212,78,3,4,5},
  {1050,FLANK,208,83,5,10,13}, {1060,TROUSER,236,101,4,10,38},
  {1070,TROUSER,237,99,3,10,28}, {1080,NO_FLANK,232,61,8,11,88},
  {1093,CLOTH,233,82,7,14,82}
 };
 unsigned failures=0;
 PotCamera camera=pot_camera(POT_CACHE_DESCENT);
 memset(&frame,0xA5,sizeof frame);
 for(unsigned i=0;i<sizeof samples/sizeof samples[0];i++){
  memset(frame.pixels,0,HD_BYTES);
  pot_dancer(frame.pixels,&camera,samples[i].tick+POT_CACHE_DESCENT);
  int hits=0;
  for(int y=samples[i].y;y<samples[i].y+samples[i].h;y++)
   for(int x=samples[i].x;x<samples[i].x+samples[i].w;x++)
    hits+=matches(frame.pixels[y*HD_W+x],samples[i].mat);
  if(hits<samples[i].min){
   fprintf(stderr,"floor tick %u material %d: %d/%d interior pixels\n",
           samples[i].tick,samples[i].mat,hits,samples[i].min);failures++;
  }
 }
 static const struct { unsigned tick,mask;int lx,ly,rx,ry; } supports[]={
  {630,POT_LEFT_PALM,60,134,0,0}, {640,POT_LEFT_PALM|POT_RIGHT_PALM,58,134,92,129},
  {650,POT_LEFT_PALM|POT_RIGHT_PALM|POT_RIGHT_SOLE,58,134,89,130},
  {1040,0,0,0,0,0}, {1050,POT_RIGHT_PALM,0,0,223,133},
  {1060,0,0,0,0,0}, {1093,POT_RIGHT_PALM,0,0,221,134}
 };
 for(unsigned i=0;i<sizeof supports/sizeof supports[0];i++){
  PotPose pose;pot_render_sample(supports[i].tick,&pose,0);
  assert(pose.contact_mask==supports[i].mask);
  pot_film_live(frame.pixels,supports[i].tick);
  for(unsigned j=0;j<2u;j++)if(pose.contact_mask&(POT_LEFT_PALM<<j)){
   PotPoint contact=pot_actor_point(&camera,pose.contact[j+2u]);
   assert(contact.x==(j?supports[i].rx:supports[i].lx));
   assert(contact.y==(j?supports[i].ry:supports[i].ly));
   assert(matches(frame.pixels[contact.y*HD_W+contact.x],FLANK));
  }
 }
 /* Source-only baseline native frames outside both material intervals. */
 static const struct { unsigned tick; uint32_t hash; } regular[]={
  {0,0x11be3c6bu},{570,0x5caa1efbu},{580,0x48d06ba4u},{690,0x290384a6u},
  {810,0x96a2d441u},{1000,0xabe78a5au}
 };
 for(unsigned i=0;i<sizeof regular/sizeof regular[0];i++){
  pot_film_live(frame.pixels,regular[i].tick);
  assert(native_hash(frame.pixels)==regular[i].hash);
 }
 /* A stationary or prematurely discarded material would fail this even
    if the articulated arms correctly rotated away from the last pose. */
 static const struct {unsigned tick;int min_left,max_left,min_pixels;} roll[]={
  {1094,208,213,420},{1098,218,224,150},{1102,228,233,45},{1106,235,239,10}
 };
 for(unsigned i=0;i<sizeof roll/sizeof roll[0];i++){
  memset(frame.pixels,0,HD_BYTES);
  pot_dancer(frame.pixels,&camera,roll[i].tick+POT_CACHE_DESCENT);
  int left=HD_W,count=0;
  for(int y=0;y<135;y++)for(int x=0;x<HD_W;x++)if(matches(frame.pixels[y*HD_W+x],CLOTH)){
   if(x<left)left=x;
   count++;
  }
  assert(left>=roll[i].min_left&&left<=roll[i].max_left&&count>=roll[i].min_pixels);
 }
 for(unsigned t=1080;t<=POT_TRACE_LAST_TICK;t++){
  memset(frame.pixels,0,HD_BYTES);pot_dancer(frame.pixels,&camera,t+POT_CACHE_DESCENT);
  for(unsigned y=57;y<74;y++)for(unsigned x=231;x<240;x++)
   assert(matches(frame.pixels[y*HD_W+x],NO_FLANK));
 }
 for(unsigned t=0;t<=POT_CACHE_LAST;t++){
  pot_film_live(frame.pixels,t);
  for(unsigned k=135u*HD_W;k<HD_BYTES;k++)assert(frame.pixels[k]==HD_INK);
 }
 pot_film_live(other,POT_TRACE_LAST_TICK);pot_film_live(frame.pixels,POT_TRACE_LAST_TICK+1u);
 assert(!memcmp(other,frame.pixels,HD_BYTES));
 pot_film_live(frame.pixels,POT_TRACE_LAST_TICK+15u);assert(memcmp(other,frame.pixels,HD_BYTES));
 PotPose pose;pot_render_sample(POT_TRACE_LAST_TICK,&pose,0);
 pot_scene_fixed(other);pot_bag_draw(other,&camera,&pose);hd_rect(other,0,135,HD_W,25,HD_INK);
 pot_film_live(frame.pixels,POT_CACHE_LAST);assert(!memcmp(other,frame.pixels,HD_BYTES));
 for(unsigned i=0;i<16u;i++)assert(frame.before[i]==0xA5&&frame.after[i]==0xA5);
 if(failures)return 1;
 puts("Floor clothing, waist visibility, crop, supports and roll passed.");
 return 0;
}
