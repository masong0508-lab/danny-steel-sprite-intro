#include "hd_canvas.h"
#include "hd_render_copy.h"
#include "studio.h"

enum { ROOM_BYTES=240*140, BUILDING_BYTES=2*ROOM_BYTES+240*32 };
extern const uint8_t hd_interior_art[14*BUILDING_BYTES];

/* Native cassette case with two exposed hubs, a carry handle and grille. */
static void player(uint8_t *p,int x,int y,unsigned turn){
 hd_rect(p,x+6,y-5,16,6,HD_INK);hd_rect(p,x+8,y-3,12,4,HD_STONE);
 hd_rect(p,x,y,32,22,HD_INK);hd_rect(p,x+1,y+1,30,19,HD_STONE_DARK);
 hd_rect(p,x+2,y+1,28,2,HD_STONE_LIT);
 hd_rect(p,x+3,y+5,19,11,HD_INK);hd_rect(p,x+4,y+6,17,8,HD_GLASS);
 for(int k=0;k<2;k++){
  int cx=x+8+k*9;hd_ellipse(p,cx,y+10,3,3,HD_PAPER);
  hd_rect(p,cx-1,y+9,2,2,HD_INK);
  hd_pixel(p,cx+(turn&1u?2:0),y+10-(turn&1u?0:2),HD_COPPER);
 }
 for(int row=0;row<4;row++)hd_rect(p,x+24,y+5+row*3,5,1,HD_INK);
 hd_rect(p,x+4,y+17,7,2,HD_RED_SHADE);hd_rect(p,x+12,y+17,8,2,HD_COPPER);
}
static void sleeve(uint8_t *p,int x,int y,int street,int insert){
 int card_y=y-13+insert;
 hd_rect(p,x+1,y+2,68,19,HD_SHADOW);
 hd_rect(p,x+2,card_y,64,19,HD_PAPER);hd_rect(p,x+3,card_y+1,62,1,HD_CHALK);
 hd_text(p,x+6,card_y+3,street?"OUR STREET":"DANNY",HD_INK,1,0);
 hd_rect(p,x,y+10,68,10,street?HD_LEAF_DARK:HD_RED_SHADE);
 hd_line(p,x+2,y+11,x+32,y+16,street?HD_LEAF_LIT:HD_BRICK_LIT);
 hd_line(p,x+32,y+16,x+65,y+11,street?HD_LEAF_LIT:HD_BRICK_LIT);
}
static void receipt(uint8_t *p,int x,int y,int filed){
 hd_rect(p,x+2,y+2,41,19,HD_SHADOW);hd_rect(p,x,y,41,18,HD_PAPER);
 hd_rect(p,x+3,y+3,34,1,HD_COPPER);
 for(int k=0;k<3;k++)hd_rect(p,x+4,y+6+3*k,15+k*3,1,HD_STONE);
 if(filed){hd_rect(p,x+29,y+8,8,6,HD_RED_SHADE);hd_rect(p,x+31,y+10,4,2,HD_PAPER);}
}
void hd_relay_draw(uint8_t *p,const Story *s,unsigned frame){
 unsigned scene=story_relay_scene(s);
 if(!scene||scene>9u){hd_rect(p,0,0,240,160,HD_INK);return;}
 unsigned phase=scene-1u,page=s->dialogue?s->page:0;
 int park=story_relay_venue(s)==10;
 unsigned room=phase==1?3u:phase==4?4u:(phase==5||phase==6||phase==8)?(unsigned)story_relay_venue(s):7u;
 /* Borrow the actual entry or workroom art. The foreground is a close
    view of its work surface; only the small readout moves with the music. */
 hd_render_copy(p,hd_interior_art+BUILDING_BYTES*room+(phase==2?ROOM_BYTES:0),240u*122u);
 hd_rect(p,0,122,240,38,HD_INK);
 int progress=page==0?0:page>=2?32:s->studio_cursor>32?32:s->studio_cursor;
 int listening=story_relay_listening(s);
 int right_role=park&&(phase==5||phase==6||phase==8)?4:3;
 int left=70,right=170;
 int who=s->dialogue&&(page==1u);
 if(phase==1){left=78+progress/4;right=152+progress/8;}
 int listen_pose=listening&&page>0;
 hd_actor_stage_directed(p,left,108,1,frame,listen_pose?5:phase==1?3:0,who,1);
 hd_actor_stage_directed(p,right,108,right_role,frame+8,listen_pose?5:0,s->dialogue&&!who,-1);
 hd_rect(p,18,90,204,25,HD_BARK);hd_rect(p,18,90,204,3,HD_COPPER);
 hd_rect(p,19,94,202,3,HD_BRICK_DARK);hd_rect(p,23,115,9,7,HD_SHADOW);
 hd_rect(p,206,115,9,7,HD_SHADOW);
 if(phase==0||phase==7){
  receipt(p,97,74,phase==7&&page>=2);
  if(phase==7)sleeve(p,146,82,story_relay_street_credit(s),12);
 }else if(phase==1){
  /* Hand the case across the bench; each caption owns its own clock. */
  int x=120-progress*24/32,y=73-progress*4/32;
  player(p,x,y,0);
  int hand=x+12;
  hd_line(p,(page?left+22:right-17),page?60:80,hand,y-3,HD_SKIN);
  hd_rect(p,hand-2,y-5,6,4,HD_SKIN_LIT);
 }else if(phase==2){
  player(p,104,69,0);
  hd_rect(p,70,94,102,11,HD_INK);
  for(unsigned i=0;i<STUDIO_STEPS;i++){
   int h=studio_patch()->notes[i];
   hd_rect(p,75+(int)i*12,103-h,7,h,HD_GLASS_LIT);
  }
 }else{
  int x=phase==3?134:100;
  player(p,x,68, listening?studio_playhead():0u);
  int sx=phase==3?55:146;
  sleeve(p,sx,90,story_relay_street_credit(s),phase==3?progress*12/32:12);
  if(phase==3&&page==1&&progress<32){
   int yy=78+progress*12/32;
   hd_line(p,left+16,80,sx+8,yy,HD_SKIN);hd_rect(p,sx+6,yy-1,6,3,HD_SKIN_LIT);
  }
  if(listening){
   /* One lead splits at the table edge. The buds reach their ears on
      Danny's line and stay there while the neighbor finishes their task. */
   hd_line(p,x+31,79,137,92,HD_INK);hd_line(p,137,92,122,96,HD_INK);
   int ear_y=75-progress*21/32;
   hd_line(p,122,96,87,90,HD_INK);hd_line(p,87,90,left+8,ear_y,HD_INK);
   hd_line(p,122,96,153,87,HD_INK);hd_line(p,153,87,right-8,ear_y,HD_INK);
   hd_rect(p,left+6,ear_y-2,4,4,HD_GLASS_LIT);
   hd_rect(p,right-10,ear_y-2,4,4,HD_GLASS_LIT);
   if(park){
    hd_ellipse(p,192,89,4,3,HD_GOLD);hd_ellipse(p,192,89,2,1,HD_BARK);
    hd_line(p,195,90,201,95,HD_GOLD);hd_rect(p,199,94,2,4,HD_GOLD);
   }else{
    hd_rect(p,184,86,25,5,HD_GLASS_LIT);hd_rect(p,182,91,28,4,HD_GLASS);
    hd_rect(p,186,95,23,3,HD_PAPER);
   }
  }
 }
}
