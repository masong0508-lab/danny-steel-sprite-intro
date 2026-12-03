#include "hd_canvas.h"
#include "hd_world_mesh.h"
#include "story_brawl.h"
#include "hd_arena_cache.h"

/* Original, solid 3D meshes. The previous arena art remains archived in
   hd_arena_art.c; no Genesis program, model, bitmap or palette is copied. */
static void ring_floor(uint8_t *p,Hd3Camera c,unsigned rival){
 static const uint8_t wall[3]={HD_BRICK_DARK,HD_ROAD_COOL,HD_STONE_DARK};
 /* Opaque HUD owns rows 0..24 and 136..159. */
 hd_rect(p,0,25,HD_W,111,HD_ROAD);
 /* Ground perspective (Mode-7-style inverse-depth bands). Exact horizon
    and camera height are shared by the projected world-space props. */
 for(int y=70;y<136;y++){
  int z=hd_ground_depth(y,HD3_HORIZON,HD3_FOCAL*HD3_EYE,HD3_FAR);
  unsigned ink=(z/40)&1?HD_STONE_DARK:HD_ROAD_COOL;
  hd_rect(p,0,y,HD_W,1,ink);
 }
 hd3_quad(p,c,(Hd3){-220,0,500},(Hd3){220,0,500},(Hd3){220,180,500},(Hd3){-220,180,500},wall[rival]);
 hd3_quad(p,c,(Hd3){-220,0,500},(Hd3){-220,0,100},(Hd3){-220,180,100},(Hd3){-220,180,500},HD_SHADOW);
 hd3_quad(p,c,(Hd3){220,0,100},(Hd3){220,0,500},(Hd3){220,180,500},(Hd3){220,180,100},HD_STONE_DARK);
 for(int x=-200;x<=200;x+=50){
  hd3_line(p,c,(Hd3){x,0,500},(Hd3){x,180,500},HD_MORTAR);
  hd3_line(p,c,(Hd3){x,0,500},(Hd3){x,0,102},HD_ROAD_LIGHT);
 }
 for(int z=140;z<=480;z+=40)hd3_line(p,c,(Hd3){-220,0,z},(Hd3){220,0,z},HD_ROAD_LIGHT);
 /* The same town bench and information-board meshes now live in
    arena world coordinates. Paint behind the ring and its rails. */
 (void)hd_world_mesh_instance(p,c,'u',-155,432,128u);
 (void)hd_world_mesh_instance(p,c,'i',156,440,128u);
 /* Solid platform, raised edge, rails and corner posts. All their
    points are in the same world coordinates as the fighters. */
 hd3_quad(p,c,(Hd3){-106,2,380},(Hd3){106,2,380},(Hd3){106,2,105},(Hd3){-106,2,105},HD_WET);
 for(int z=120;z<360;z+=80)
  hd3_quad(p,c,(Hd3){-106,2,z+40},(Hd3){106,2,z+40},(Hd3){106,2,z},(Hd3){-106,2,z},HD_ROAD);
 hd3_line(p,c,(Hd3){-106,3,380},(Hd3){106,3,380},HD_STONE_LIT);
 hd3_line(p,c,(Hd3){-106,3,380},(Hd3){-106,3,105},HD_COPPER);
 hd3_line(p,c,(Hd3){106,3,380},(Hd3){106,3,105},HD_COPPER);
 for(int x=-100;x<=100;x+=200){
  hd3_solid(p,c,(Hd3){x,0,380},(Hd3){x,85,380},6,6,6,6,HD_BARK,HD_SHADOW,HD_COPPER);
  for(int y=36;y<=72;y+=18)hd3_line(p,c,(Hd3){x,y,380},(Hd3){x,y,130},HD_COPPER);
 }
 for(int y=36;y<=72;y+=18)hd3_line(p,c,(Hd3){-100,y,380},(Hd3){100,y,380},HD_COPPER);
 /* Lamps on the far wall read as real fixtures, not random screen effects. */
 for(int x=-150;x<=150;x+=100){
  hd3_quad(p,c,(Hd3){x-22,123,498},(Hd3){x+22,123,498},(Hd3){x+22,150,498},(Hd3){x-22,150,498},HD_BARK);
  hd3_quad(p,c,(Hd3){x-18,128,497},(Hd3){x+18,128,497},(Hd3){x+18,146,497},(Hd3){x-18,146,497},HD_LAMP);
 }
}
void hd_arena_background_draw(uint8_t *p,unsigned rival,int x){
 ring_floor(p,hd3_camera(arena_camera_x(x),arena_camera_yaw(x)),rival%3u);
}
static void shadow(uint8_t *p,Hd3Camera c,int x,int z,int width){
 Hd3Screen q;Hd3 v=hd3_view(c,(Hd3){x,1,z});
 if(hd3_project_view(c,v,&q))hd_ellipse(p,q.x,q.y,width*(c.street_depth?HD_BATTLE_FOCAL:HD3_FOCAL)/v.z,3,HD_INK);
}
static void segment(uint8_t *p,Hd3Camera c,Hd3 a,Hd3 b,int w,unsigned main,unsigned dark,unsigned light){
 hd3_limb(p,c,a,b,w,w-1,main,dark,light);
}
static void glove(uint8_t *p,Hd3Camera c,Hd3 hand,unsigned color){
 Hd3 a={hand.x,hand.y-6,hand.z},b={hand.x,hand.y+6,hand.z};
 hd3_solid(p,c,a,b,8,8,8,8,color,HD_BRICK_DARK,HD_COPPER);
}
static void fighter(uint8_t *p,Hd3Camera c,int x,int z,unsigned kind,int rear,
                    unsigned strike,int attack_side,int target_x,unsigned tick,int guard,
                    int recoil,int gait_x,int gait_z,unsigned windup,unsigned kick){
 unsigned coat=rear?HD_RED:kind==0u?HD_STONE:kind==1u?HD_GLASS:HD_LEAF_DARK;
 unsigned dark=rear?HD_RED_SHADE:kind==0u?HD_STONE_DARK:kind==1u?HD_ROAD_COOL:HD_SHADOW;
 unsigned light=rear?HD_BRICK_LIT:kind==0u?HD_STONE_LIT:kind==1u?HD_GLASS_LIT:HD_LEAF;
 int bob=(int)((tick/12u)&1u),lean=(int)strike/6;
 if(!rear&&!strike)lean=-(int)windup/2;
 int torso_z=z+(rear?lean-recoil:recoil-lean),head_y=(rear?111:128)+bob-recoil/4;
 int chest=rear?81:93,hip=rear?43:49;
 shadow(p,c,x,z,30);
 for(int side=-1;side<=1;side+=2){
  int foot=x+side*(13+gait_x),foot_z=z+side*gait_z,foot_y=8;
  if(kick&&side==attack_side){
   foot_z+=(rear?1:-1)*(int)kick;foot_y+=(int)kick*3/4;
  }
  hd3_solid(p,c,(Hd3){foot,foot_y-7,foot_z-3},(Hd3){foot,foot_y,foot_z-2},9,12,8,10,HD_INK,HD_SHADOW,HD_STONE_DARK);
  Hd3 knee={x+side*(12+gait_x/2),hip/2+(foot_y-8)/2,(foot_z+z)/2+(rear?5:-5)};
  Hd3 ankle={foot,foot_y,foot_z},pelvis={x+side*10,hip,z};
  segment(p,c,ankle,knee,7,HD_ROAD_COOL,HD_INK,HD_STONE_DARK);
  segment(p,c,knee,pelvis,9,HD_ROAD_COOL,HD_INK,HD_STONE_DARK);
 }
 /* Player's far-side arms are drawn before the back; the opponent's
    near-side arms afterwards. Segment endpoints share elbows/wrists. */
 for(int layer=0;layer<2;layer++){
  if((rear&&layer==0)||(!rear&&layer==1)){
   for(int side=-1;side<=1;side+=2){
    int active=side==attack_side;
    int ext=active?(int)strike:0;
    Hd3 shoulder={x+side*19,chest+bob,torso_z};
    Hd3 elbow={x+side*(23+(guard?0:2)),chest-18,torso_z+(rear?8:-8)};
    Hd3 hand={x+side*17,chest+(guard?16:5),torso_z+(rear?24:-24)};
    if(!rear&&active&&windup){
     elbow.x+=side*(int)windup/2;
     hand.y+=(int)windup;
     hand.z+=(int)windup;
    }
    if(ext){
     int start=x+side*17,span=rear?48:56;
     hand.x=start+(target_x-start)*ext/span;hand.y=chest+4;
     hand.z=torso_z+(rear?24+ext:-(24+ext));
     elbow.x=x+side*21;elbow.y=chest-6;
     elbow.z=torso_z+(rear?12+ext/2:-(12+ext/2));
    }
    segment(p,c,shoulder,elbow,8,coat,dark,light);
    segment(p,c,elbow,hand,7,coat,dark,light);
    glove(p,c,hand,rear?HD_RED_SHADE:HD_BARK);
   }
  }else{
   hd3_solid(p,c,(Hd3){x,hip-3,z},(Hd3){x,hip+5,z},18,10,17,11,HD_ROAD,HD_INK,HD_STONE_DARK);
   hd3_solid(p,c,(Hd3){x,hip,z},(Hd3){x,chest+bob,torso_z},16,10,23,14,coat,dark,light);
   hd3_solid(p,c,(Hd3){x,chest-1,torso_z},(Hd3){x,chest+9+bob,torso_z},22,13,10,9,coat,dark,light);
   hd3_solid(p,c,(Hd3){x,chest+8,torso_z},(Hd3){x,chest+15,torso_z},6,6,6,6,HD_SKIN,HD_COPPER,HD_SKIN_LIT);
   hd3_solid(p,c,(Hd3){x,head_y-22,torso_z},(Hd3){x,head_y-4,torso_z},12,11,14,12,rear?HD_HAIR:HD_SKIN,HD_BARK,rear?HD_BARK:HD_SKIN_LIT);
   hd3_solid(p,c,(Hd3){x,head_y-7,torso_z},(Hd3){x,head_y,torso_z},14,12,9,10,HD_HAIR,HD_INK,HD_BARK);
   if(rear){
    /* Jacket seams and the familiar cross-body bag, on the back plane. */
    hd3_line(p,c,(Hd3){x-16,chest-4,torso_z-15},(Hd3){x+11,hip+4,z-12},HD_COPPER);
    hd3_line(p,c,(Hd3){x-14,chest-4,torso_z-15},(Hd3){x+13,hip+4,z-12},HD_BARK);
    hd3_solid(p,c,(Hd3){x+12,hip-4,z-13},(Hd3){x+12,hip+7,z-13},8,4,8,4,HD_BARK,HD_SHADOW,HD_COPPER);
   }else{
    int facez=torso_z-13;
    for(int side=-1;side<=1;side+=2)hd3_line(p,c,(Hd3){x+side*3,head_y-12,facez},(Hd3){x+side*8,head_y-12,facez},HD_INK);
    hd3_line(p,c,(Hd3){x-4,head_y-18,facez},(Hd3){x+4,head_y-18,facez},HD_BARK);
    if(kind==0u){for(int side=-1;side<=1;side+=2)hd3_solid(p,c,(Hd3){x+side*12,head_y-4,torso_z},(Hd3){x+side*14,head_y+10,torso_z},5,4,5,4,HD_STONE,HD_STONE_DARK,HD_STONE_LIT);}
    if(kind==1u)hd3_quad(p,c,(Hd3){x-5,chest-12,torso_z-15},(Hd3){x+5,chest-12,torso_z-15},(Hd3){x+5,chest,torso_z-15},(Hd3){x-5,chest,torso_z-15},HD_GOLD);
    if(kind==2u)hd3_solid(p,c,(Hd3){x,head_y-4,torso_z},(Hd3){x,head_y+9,torso_z},17,13,8,9,HD_LEAF_DARK,HD_SHADOW,HD_LEAF);
   }
  }
 }
}
static void bar(uint8_t *p,int x,int y,unsigned n,unsigned color){
 for(unsigned i=0;i<4u;i++)hd_rect(p,x+(int)i*11,y,9,5,i<n?color:HD_STONE_DARK);
}
static void hud(uint8_t *p,const Story *s){
 hd_rect(p,0,0,HD_W,25,HD_INK);hd_rect(p,0,24,HD_W,1,HD_COPPER);
 hd_text(p,5,3,"DANNY",HD_PAPER,1,0);bar(p,5,13,s->battle_focus,HD_GOLD);
 hd_text(p,80,3,story_enemy_name(s),HD_PAPER,1,0);
 unsigned hp=s->battle_damage>=STORY_BRAWL_HP?0u:STORY_BRAWL_HP-s->battle_damage;
 bar(p,192,13,hp,HD_RED);
 char round[]="ROUND 1/2";round[6]=(char)('1'+(s->battle_progress&1u));
 hd_text(p,90,13,round,HD_STONE_LIT,1,0);
 hd_rect(p,0,136,HD_W,24,HD_INK);hd_rect(p,0,136,HD_W,1,HD_COPPER);
 if(s->battle==BATTLE_MENU){
  static const char *const names[]={"FACTS","CARE","EXIT"};
  for(unsigned i=0;i<3u;i++){
   int x=5+(int)i*79;hd_rect(p,x,141,72,16,i==s->battle_choice?HD_BARK:HD_STONE_DARK);
   hd_text(p,x+9,145,names[i],i==s->battle_choice?HD_GOLD:HD_STONE_LIT,1,0);
  }
  hd_text(p,6,30,"A START",HD_PAPER,1,0);
  hd_text(p,6,40,s->battle_choice==0u?"FAST COUNTER":s->battle_choice==1u?"ONE GUARD":"SAFE EXIT",HD_STONE_LIT,1,0);
 }else{
  hd_text(p,5,140,"D-PAD MOVE",HD_PAPER,1,0);hd_text(p,66,140,"A COUNTER",HD_GOLD,1,0);
  hd_text(p,132,140,"B HIT",HD_PAPER,1,0);hd_text(p,178,140,"L KICK",HD_PAPER,1,0);
  hd_text(p,5,151,"UP IN / DOWN OUT",HD_STONE_LIT,1,0);hd_text(p,150,151,"START EXIT",HD_STONE_LIT,1,0);
  static const char *const tells[]={"LEFT JAB","STRAIGHT","RIGHT JAB"};
  const char *msg=story_brawl_open(s)?(story_brawl_z(s)<BRAWL_PUNCH_Z?"STEP IN":
    !brawl_overlap(story_brawl_x(s),0,BRAWL_HIT_RADIUS)?"CENTER":"OPEN"):tells[story_brawl_target(s)%3u];
  unsigned event=brawl_impact_kind(s->battle_impact);
  if(event==BRAWL_HIT)msg=story_brawl_is_kick(s)?"KICK HIT":"HIT";
  else if(event==BRAWL_COUNTER)msg="COUNTER HIT";
  else if(event==BRAWL_BLOCK)msg="BLOCKED";
  else if(event==BRAWL_HURT)msg="HIT TAKEN";
  hd_rect(p,4,28,75,11,HD_INK);hd_text(p,7,30,msg,story_brawl_open(s)?HD_GOLD:HD_LAMP,1,0);
  /* Countdown is tied to the same simulation clock as actual contact. */
  unsigned phase=story_brawl_phase(s);
  hd_rect(p,4,40,75,3,HD_SHADOW);
  hd_rect(p,5,41,(int)(73u*(phase+1u)/STORY_BATTLE_BEAT),1,phase<12u?HD_GOLD:HD_RED);
  hd_rect(p,163,28,73,11,HD_INK);
  hd_text(p,166,30,s->battle_parry?"COUNTER":s->battle_parry_cd?"RECOVER":s->battle_guard?"GUARD UP":"READY",HD_PAPER,1,0);
 }
}
void hd_arena_fighters_draw(uint8_t *p,const Story *s,unsigned frame,int street){
 unsigned rival=s->cult_enemy%3u,phase=story_brawl_phase(s);
 int x=story_brawl_x(s),z=story_brawl_z(s);
 Hd3Camera cam=street?hd3_street_camera():hd3_camera(arena_camera_x(x),arena_camera_yaw(x));
 unsigned windup=s->battle==BATTLE_DODGE?arena_windup(phase):0u;
 unsigned strike=s->battle==BATTLE_DODGE?arena_extension(phase):0u;
 int side=story_brawl_target(s)==0u?-1:1;
 int enemy_x=((int)story_brawl_target(s)-1)*(int)windup*8/10;
 unsigned event=brawl_impact_kind(s->battle_impact),remaining=brawl_impact_left(s->battle_impact);
 int enemy_recoil=(event==BRAWL_HIT||event==BRAWL_COUNTER)?(int)remaining:0;
 int player_recoil=event==BRAWL_HURT?(int)remaining:event==BRAWL_BLOCK?(int)remaining/2:0;
 fighter(p,cam,enemy_x,275,rival,0,strike,side,brawl_lane_x(story_brawl_target(s)),frame,0,enemy_recoil,0,0,windup,0);
 unsigned attack=story_brawl_attack_ticks(s);
 int is_kick=story_brawl_is_kick(s);
 unsigned punch=is_kick?0u:attack>12u?12u:attack;
 unsigned kick=is_kick?(attack>10u?(18u-attack)*9u:attack*7u):0u;
 unsigned reach=punch?((punch>8u?(12u-punch)*12u:punch*6u)):0u;
 unsigned lat=s->anim&15u,dep=s->battle_depth_ticks;
 int gx=lat<=BRAWL_SIDE_TICKS?(int)(lat<4u?lat:8u-lat):0;
 int gz=dep<=BRAWL_DEPTH_TICKS?(int)(dep<3u?dep:6u-dep)*2:0;
 if(s->battle_range)gz=-gz;
 /* Damage increments on contact; do not swap the active fist halfway
    through the same punch. A counter gets its own short extension. */
 unsigned hand_index=s->battle_damage;
 if(attack&&event==BRAWL_HIT&&hand_index)--hand_index;
 if(event==BRAWL_COUNTER){reach=remaining*6u;if(hand_index)--hand_index;}
 fighter(p,cam,x,z,0,1,reach,(hand_index&1u)?-1:1,0,frame,s->battle_parry!=0u,player_recoil,gx,gz,0u,kick);
 hud(p,s);
}

/* Preserve the alternate arena renderer and its existing ROM bank. */
void hd_arena_draw(uint8_t *p,const Story *s,unsigned frame){
 unsigned rival=s->cult_enemy%3u;int x=story_brawl_x(s);
 Hd3Camera cam=hd3_camera(arena_camera_x(x),arena_camera_yaw(x));
#if defined(DANNY_ARENA_CACHE)
 if(!hd_arena_cached_room(p,rival,x))ring_floor(p,cam,rival);
#else
 ring_floor(p,cam,rival);
#endif
 hd_arena_fighters_draw(p,s,frame,0);
}
