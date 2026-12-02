#include "hd_canvas.h"
#include "hd_potheads_film.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static struct {uint32_t before[8];uint8_t pixels[HD_BYTES];uint32_t after[8];} shot;
static void paint(unsigned tick){
 memset(&shot,0xa5,sizeof shot);
 pot_montage_walk(shot.pixels,tick);
 for(unsigned i=0;i<8u;i++)assert(shot.before[i]==0xa5a5a5a5u&&shot.after[i]==0xa5a5a5a5u);
 for(unsigned i=0;i<HD_BYTES;i++)assert(shot.pixels[i]<64u);
 for(unsigned i=135u*HD_W;i<HD_BYTES;i++)assert(shot.pixels[i]==HD_INK);
}
static unsigned count(unsigned ink,int x,int y,int w,int h){
 unsigned n=0;
 for(int yy=y;yy<y+h;yy++)for(int xx=x;xx<x+w;xx++)
  n+=shot.pixels[yy*HD_W+xx]==ink;
 return n;
}
int main(void){
 /* With camera position and scale frozen, the far lens opens up as the
    face turns. The original single portrait gives both lenses a fixed width. */
 const MontageKey fixed={0,125,40,256,0};
 memset(shot.pixels,0,sizeof shot.pixels);
 montage_actor_trace(shot.pixels,fixed,20u);
 unsigned far_profile=count(21u,96,26,10,13);
 unsigned near_profile=count(21u,106,26,25,15);
 assert(far_profile>0u&&near_profile>4u*far_profile);
 assert(count(22u,88,46,9,8)>0u);
 memset(shot.pixels,0,sizeof shot.pixels);
 montage_actor_trace(shot.pixels,fixed,70u);
 assert(count(21u,106,31,19,12)>far_profile*3u);
 assert(count(22u,88,46,9,8)==0u);
 /* The cardboard rim covers the source of the flash before it clears. */
 for(unsigned frame=74u;frame<=86u;frame+=12u){
  unsigned tick=2u*frame;
  int x=montage_mix(100,82,frame-73u,16u),y=montage_mix(84,73,frame-73u,16u);
  montage_daylight(shot.pixels,montage_camera(tick),tick);
  assert(shot.pixels[y*HD_W+x]==20u);
  montage_board_trace(shot.pixels,tick);
  assert((shot.pixels[y*HD_W+x]==20u)==(frame==86u));
 }
 /* Independently measured print and head pivots. Reusing the head
    camera for the card misaligns the observed print through the reveal. */
 MontageKey board=montage_track(montage_board_keys,sizeof montage_board_keys/sizeof montage_board_keys[0],0u);
 PotPoint print=montage_project(board,180,75);
 assert(print.x>=46&&print.x<=48&&print.y>=130&&print.y<=132);
 board=montage_track(montage_board_keys,sizeof montage_board_keys/sizeof montage_board_keys[0],40u);
 print=montage_project(board,180,75);
 assert(print.x>=120&&print.x<=123&&print.y>=80&&print.y<=83);
 PotPoint head=montage_project(montage_camera(40u),125,40);
 assert(head.x>=39&&head.x<=41&&head.y>=36&&head.y<=38);
 /* The first source frame contains the card and a cropped yellow hem,
    not a prematurely centered face. A coupled/shortened camera loses it. */
 paint(0u);
 assert(count(HD_SKIN,0,0,240,135)==0u);
 assert(count(14u,0,0,240,135)==0u);
 assert(count(HD_GOLD,0,95,36,40)+count(HD_LAMP,0,95,36,40)>100u);
 assert(count(57u,110,10,130,125)>500u);
 assert(shot.pixels[100u*HD_W+239u]==57u||shot.pixels[100u*HD_W+239u]==56u||shot.pixels[100u*HD_W+239u]==51u);
 /* The face actually enters from the left. Later it sits near the
    measured native midpoint with the glasses above the beard. */
 paint(40u);
 assert(count(HD_SKIN,0,15,85,100)+count(14u,0,15,85,100)>40u);
 paint(140u);
 assert(count(56u,100,20,52,30)>100u);
 assert(count(54u,105,54,50,35)>30u);
 /* Before the real sun break and during its veil the actor remains
    legible; a premature opaque disc/flash destroys these regions. */
 paint(148u);
 assert(count(56u,100,20,55,30)>90u);
 paint(164u);
 assert(count(20u,103,20,55,65)<300u);
 assert(count(56u,103,20,55,30)+count(34u,103,20,55,30)+count(35u,103,20,55,30)>80u);
 paint(178u);
 assert(count(20u,0,0,240,135)==32400u);
 uint8_t first[HD_BYTES];
 unsigned different_pairs=0;
 for(unsigned t=0;t<CINE_OPEN_SUN_TICKS;t+=2u){
  paint(t);
  memcpy(first,shot.pixels,sizeof first);
  paint(t+1u);
  if(memcmp(first,shot.pixels,sizeof first))different_pairs++;
 }
 if(different_pairs)fprintf(stderr,"%u sun picture pairs differ\n",different_pairs);
 assert(different_pairs==0u);
 paint(99999u);
 assert(count(20u,0,0,240,135)==32400u);
 puts("sun reveal: source crop, face entry, readable backlight, final flash and all-frame guards passed");
 return 0;
}
