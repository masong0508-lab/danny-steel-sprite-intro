#include <string.h>
#include "hd_battle_controls.h"
#include "hd_canvas.h"
#include "hd_world_mesh.h"
#include "story_brawl.h"
#include "hd_arena_cache.h"
#include "hd_combat_costume.h"
#include "hd_limb_shape.h"
#include "hd_fighter_motion.h"
#include "hd_limb_shapes.inc"
#if defined(DANNY_FIGHTER_CACHE)
#include "hd_fighter_cache.h"
#endif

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
static const HdLimbOffset *limb_offsets(Hd3 a,Hd3 b,unsigned width){
 int x=b.x-a.x,y=b.y-a.y,z=b.z-a.z;
 if(hd_mesh_abs(x)>127u||hd_mesh_abs(y)>127u||hd_mesh_abs(z)>127u)return 0;
 uint32_t key=hd_limb_shape_key(x,y,z,width);unsigned slot=hd_limb_slot(key);
 for(unsigned id=hd_limb_slots[slot];id;id=hd_limb_slots[slot]){
  const HdLimbShape *shape=&hd_limb_shapes[id-1u];
  if(shape->key==key)return shape->offsets;
  slot=(slot+1u)&(HD_LIMB_SLOTS-1u);
 }
 return 0;
}
static void segment(uint8_t *p,Hd3Camera c,Hd3 a,Hd3 b,int w,unsigned main,unsigned dark,unsigned light){
 const HdLimbOffset *offsets=limb_offsets(a,b,(unsigned)w);
 if(!offsets){
  hd3_limb(p,c,a,b,w,w-1,main,dark,light);return;
 }
 /* The stored cross-sections are exact Q8 results. They still join the
    live animated joints and project through the current world camera. */
 if(!c.scale&&(c.c||c.s)){
  Hd3Camera axes=hd3_yaw_axes(c);
  Hd3YawOrigin lo=hd3_yaw_origin(axes,a),hi=hd3_yaw_origin(axes,b);
  if(hd3_yaw_inside(lo,w*3)&&hd3_yaw_inside(hi,w*3)){
   Hd3Screen q[16];
   for(unsigned i=0;i<8u;i++){
    HdLimbOffset l=offsets[i],h=offsets[i+8u];
    q[i]=hd3_yaw_pixel(c.street_depth,lo.x+l.x*axes.c-l.z*axes.s,a.y+l.y,lo.z+l.x*axes.s+l.z*axes.c);
    q[i+8]=hd3_yaw_pixel(c.street_depth,hi.x+h.x*axes.c-h.z*axes.s,b.y+h.y,hi.z+h.x*axes.s+h.z*axes.c);
   }
   hd3_prism_projected(p,q,main,dark,light,1);return;
  }
 }
 Hd3 v[16];
 for(unsigned i=0;i<8u;i++){
  HdLimbOffset lo=offsets[i],hi=offsets[i+8u];
  v[i]=hd3_view(c,(Hd3){a.x+lo.x,a.y+lo.y,a.z+lo.z});
  v[i+8u]=hd3_view(c,(Hd3){b.x+hi.x,b.y+hi.y,b.z+hi.z});
 }
 hd3_prism(p,c,v,main,dark,light,1);
}
/* Joints stay in world space through the full pose, including torso tilt,
   contralateral weight transfer and planted feet. Paint far limbs first. */
typedef struct {Hd3 shoulder,elbow,hand;} FighterArm;
typedef struct {Hd3 hip,knee,ankle,toe;} FighterLeg;
static void fighter_leg(uint8_t *p,Hd3Camera c,FighterLeg leg,const FighterBuild *b,int heavy){
 segment(p,c,leg.hip,leg.knee,heavy?11:9,b->pants,HD_INK,HD_STONE_DARK);
 segment(p,c,leg.knee,leg.ankle,heavy?8:7,b->pants,HD_INK,HD_ROAD_LIGHT);
 Hd3 sole=leg.toe;sole.y-=4;
 hd3_solid(p,c,sole,leg.ankle,8,10,7,6,b->boot,HD_INK,HD_STONE_DARK);
}
static void fighter_arm(uint8_t *p,Hd3Camera c,FighterArm arm,const FighterBuild *b,int rear,unsigned kind,int dir){
 int heavy=!rear&&kind==1u;
 segment(p,c,arm.shoulder,arm.elbow,heavy?11:8,b->coat,b->dark,b->light);
 unsigned sleeve=!rear&&kind==3u?HD_SKIN:b->coat;
 segment(p,c,arm.elbow,arm.hand,heavy?8:7,sleeve,b->dark,!rear&&kind==3u?HD_SKIN_LIT:b->light);
 /* Bare knuckles and a short cuff stay distinguishable from a sleeve even
    when a side-on view reduces the entire forearm to a few native pixels. */
 Hd3 cuff={(arm.elbow.x+arm.hand.x*3)/4,(arm.elbow.y+arm.hand.y*3)/4,(arm.elbow.z+arm.hand.z*3)/4};
 hd3_solid(p,c,(Hd3){cuff.x,cuff.y-3,cuff.z},(Hd3){cuff.x,cuff.y+3,cuff.z},6,5,6,5,b->wrap,b->dark,b->wrap);
 Hd3 hand=arm.hand;hand.z+=dir*2;
 hd3_solid(p,c,(Hd3){hand.x,hand.y-5,hand.z},(Hd3){hand.x,hand.y+5,hand.z+dir*2},7,7,7,6,
           heavy?HD_BARK:HD_SKIN,HD_COPPER,heavy?HD_COPPER:HD_SKIN_LIT);
}
void hd_arena_fighter_model(uint8_t *p,Hd3Camera c,int x,int z,unsigned kind,int rear,
                    unsigned strike,int attack_side,int target_x,unsigned tick,int guard,
                    int recoil,int gait_x,int gait_z,unsigned windup,unsigned kick){
 const FighterBuild *b=&fighter_builds[rear?4u:kind<4u?kind:3u];
 const FighterJab *jab=&fighter_jabs[rear&&strike<=7u?strike:0u];
 const FighterKick *leg=&fighter_kicks[rear&&kick<=9u?kick:0u];
 int dir=rear?1:-1,breath=(strike||kick||windup||recoil||guard)?0:(int)((tick/12u)&1u);
 int brace=(!rear&&recoil==9&&guard);
 int stagger=recoil>=0&&recoil<=8?fighter_recoil[recoil]:0;
 int low=!rear&&guard==2,high=!rear&&guard==1;
 int draw_back=(!rear&&strike==0u)?(int)windup:0;
 int reach=rear?0:(int)strike;
 int thrust=reach/4-draw_back;
 int hip_ahead=jab->hip_forward+leg->hip_forward+thrust/2-stagger/3;
 int chest_ahead=jab->chest_forward+leg->hip_forward+leg->lean+thrust-stagger;
 int twist=jab->turn+leg->turn+(rear?0:(int)strike/5-draw_back);
 int stance_side=b->lead;
 int support_shift=-attack_side*leg->side_shift;
 int dip=jab->hip_y+leg->hip_y-low*10-brace*3-stagger/6;
 Hd3 hip={x+support_shift+stance_side*stagger/6,b->hip+dip,z+dir*hip_ahead};
 Hd3 chest={x+support_shift+attack_side*jab->chest_side+stance_side*stagger/3,
            b->chest+dip+breath-low*3-stagger/6,z+dir*chest_ahead};
 Hd3 head={chest.x+stance_side*stagger/5,b->head+dip+breath-low*3-stagger/7,
           chest.z+dir*(4-stagger/2)};
 FighterLeg legs[2];FighterArm arms[2];
 for(unsigned i=0;i<2u;i++){
  int side=i?1:-1,lead=side==stance_side,active=side==attack_side;
  int foot_z=z+dir*(lead?b->stride:-b->stride)+side*gait_z;
  int catch_step=stagger&&lead?0:stagger/2;
  FighterLeg *l=&legs[i];
  l->hip=(Hd3){hip.x+side*(b->waist-4),hip.y,hip.z+dir*(active?twist/2:-twist/2)};
  l->ankle=(Hd3){x+side*(b->stance+gait_x),8,foot_z-dir*catch_step};
  l->knee=(Hd3){(l->ankle.x+l->hip.x)/2+side*3,(l->ankle.y+l->hip.y)/2+2,
                (l->ankle.z+l->hip.z)/2+dir*(lead?13:6)};
  int toe_side=side*2,toe_reach=10;
  if(kick&&rear){
   if(active){
    /* Once the knee is chambered the ankle swings around it. Aim through
       the opponent; a sidestep still displaces the entire strike. */
    l->ankle.x=x+side*leg->foot_side-(x*leg->reach)/16;
    l->ankle.y=leg->foot_y;l->ankle.z=z+dir*leg->foot_forward;
    l->knee=(Hd3){hip.x+side*(b->waist+6),leg->knee_y,z+dir*leg->knee_forward};
    toe_reach=leg->reach?13:6;
   }else{
    l->knee.x+=side*leg->pivot/3;
    toe_side+=side*leg->pivot/2;toe_reach-=leg->pivot/3;
   }
  }else if(rear&&strike&&active){
   l->ankle.z+=dir*(jab->hip_forward/2);
  }
  l->toe=(Hd3){l->ankle.x+toe_side,l->ankle.y-3,l->ankle.z+dir*toe_reach};
  FighterArm *a=&arms[i];
  a->shoulder=(Hd3){chest.x+side*b->shoulder,chest.y+(active?twist/5:-twist/5),
                     chest.z+dir*((active?twist:-twist)+(lead?4:-4))};
  a->elbow=(Hd3){chest.x+side*(b->shoulder+5),chest.y-16+breath,
                 chest.z+dir*(lead?12:2)};
  a->hand=(Hd3){chest.x+side*(b->shoulder-5),chest.y+(lead?9:17)+breath,
                chest.z+dir*(lead?32:18)};
  if(rear&&guard){
   a->hand.x=chest.x+side*12;a->hand.y=head.y-12;a->hand.z=chest.z+dir*18;
   a->elbow.x=chest.x+side*19;a->elbow.y=chest.y-9;
  }
  if(high||low){
   a->hand.x=chest.x+side*(brace?3:9);
   a->hand.y=high?head.y-11:hip.y+13;a->hand.z=chest.z+dir*(brace?13:20);
   a->elbow.x=chest.x+side*(b->shoulder+(high?4:0));
   a->elbow.y=chest.y-(high?4:16);a->elbow.z=chest.z+dir*10;
  }
  if(!rear&&draw_back&&active){
   a->elbow.z-=dir*draw_back*2;a->hand.z-=dir*draw_back*2;
   a->elbow.x+=side*draw_back;a->hand.y+=draw_back;
  }
  if(active&&strike){
   if(rear){
    a->hand.z=z+dir*jab->wrist_forward;
    a->elbow.z=z+dir*jab->elbow_forward;
    a->elbow.x=chest.x+side*(b->shoulder+jab->elbow_side);
    a->elbow.y=chest.y+jab->elbow_y;a->hand.y=chest.y+jab->wrist_y;
    int blend=jab->wrist_forward>26?jab->wrist_forward-26:0;
    a->hand.x+=(target_x-a->hand.x)*blend/80;
   }else{
    int from=a->hand.x;
    a->hand.x=from+(target_x-from)*reach/56;
    a->hand.y=b->chest+(kind==0u?-2:kind==2u?9:3);
    a->hand.z=z+dir*(30+reach*5/4);
    a->elbow=(Hd3){(a->shoulder.x+a->hand.x)/2+side*(56-reach)/6,
                  (a->shoulder.y+a->hand.y)/2-(56-reach)/3,(a->shoulder.z+a->hand.z)/2};
   }
  }else if(rear&&kick){
   /* Opposite arm opens behind the hip as a counterweight to the boot. */
   a->elbow.z-=dir*(active?leg->pivot/3:leg->pivot*2);
   a->hand.z-=dir*(active?leg->pivot/4:leg->pivot*3);
   a->hand.y+=active?leg->pivot/3:-leg->pivot/2;
  }
  if(stagger){
   a->elbow.x+=side*stagger/2;a->hand.x+=side*stagger/2;
   a->hand.z-=dir*stagger;a->hand.y+=lead?stagger/2:-stagger/2;
  }
 }
 shadow(p,c,x,z,30);
 unsigned near_leg=hd3_view(c,legs[0].hip).z<=hd3_view(c,legs[1].hip).z?0u:1u;
 unsigned near_arm=hd3_view(c,arms[0].shoulder).z<=hd3_view(c,arms[1].shoulder).z?0u:1u;
 fighter_leg(p,c,legs[near_leg^1u],b,!rear&&kind==1u);
 fighter_leg(p,c,legs[near_leg],b,!rear&&kind==1u);
 fighter_arm(p,c,arms[near_arm^1u],b,rear,kind,dir);
 if(!rear&&kind==2u){
  /* A split coat hangs beyond the hips without welding the knees together. */
  for(int side=-1;side<=1;side+=2)
   hd3_solid(p,c,(Hd3){hip.x+side*12,hip.y-17,hip.z+5},(Hd3){hip.x+side*10,hip.y+11,hip.z},
             9,12,8,10,HD_LEAF_DARK,HD_SHADOW,HD_LEAF);
 }
 hd3_solid(p,c,(Hd3){hip.x,hip.y-4,hip.z},(Hd3){hip.x,hip.y+5,hip.z},b->waist+1,11,b->waist,11,
           HD_ROAD,HD_INK,HD_STONE_DARK);
 hd3_solid(p,c,hip,chest,b->waist,11,b->shoulder,15,b->coat,b->dark,b->light);
 hd3_solid(p,c,(Hd3){chest.x,chest.y-2,chest.z},(Hd3){chest.x,chest.y+8,chest.z+dir*2},
           b->shoulder,14,10,9,b->coat,b->dark,b->light);
 hd3_solid(p,c,(Hd3){chest.x,chest.y+7,chest.z+dir*2},(Hd3){head.x,head.y-18,head.z},
           7,6,7,7,HD_SKIN,HD_COPPER,HD_SKIN_LIT);
 hd3_solid(p,c,(Hd3){head.x,head.y-23,head.z+dir*2},(Hd3){head.x,head.y-5,head.z},
           b->head_w-2,9,b->head_w+1,12,HD_SKIN,HD_BARK,HD_SKIN_LIT);
 hd3_solid(p,c,(Hd3){head.x,head.y-8,head.z},head,b->head_w+1,12,b->head_w-3,10,HD_HAIR,HD_INK,HD_BARK);
 hd_combat_costume(p,c,hip,chest,head,kind,rear);
 fighter_arm(p,c,arms[near_arm],b,rear,kind,dir);
}
static void fighter(uint8_t *p,Hd3Camera c,int x,int z,unsigned kind,int rear,
                    unsigned strike,int side,int target_x,unsigned tick,int guard,
                    int recoil,int gait_x,int gait_z,unsigned windup,unsigned kick){
#if defined(DANNY_FIGHTER_CACHE)
 if(hd_fighter_cached(p,c,x,z,kind,rear,strike,side,target_x,tick,guard,recoil,gait_x,gait_z,windup,kick))return;
#endif
 hd_arena_fighter_model(p,c,x,z,kind,rear,strike,side,target_x,tick,guard,recoil,gait_x,gait_z,windup,kick);
}
/* Each block is one real unit of focus or rival health. The two meters
   drain toward the outside edges, leaving room for the round indicator. */
static void vitality(uint8_t *p,int x,unsigned points,unsigned color,int right){
 for(int i=0;i<4;i++){
  int left=x+22*i;
  int filled=(unsigned)(right?3-i:i)<points;
  hd_rect(p,left,12,20,4,filled?color:HD_STONE_DARK);
  if(filled)hd_rect(p,left,12,20,1,right?HD_BRICK_LIT:HD_CHALK);
 }
}
static void hud(uint8_t *p,const Story *s,int street){
 hd_rect(p,0,0,HD_W,street?20:25,HD_INK);
 hd_rect(p,0,19,HD_W,1,HD_STONE_DARK);
 hd_text(p,6,2,"DANNY",HD_PAPER,1,1);
 if(street)hd_text(p,44,2,s->battle_choice?"CARE":"FACTS",HD_STONE_LIT,1,0);
 const char *name=story_enemy_name(s);
 hd_text(p,234-(int)strlen(name)*6,2,name,HD_PAPER,1,1);
 vitality(p,6,s->battle_focus,HD_GOLD,0);
 vitality(p,147,s->battle_damage<STORY_BRAWL_HP?STORY_BRAWL_HP-s->battle_damage:0,HD_RED,1);
 hd_text(p,110,7,s->battle_drill?"DRILL":(s->battle_progress?"R2/2":"R1/2"),HD_GOLD,1,0);
 if(!street)hd_rect(p,0,136,HD_W,4,HD_INK);
 if(s->battle==BATTLE_SPAR_RESULT||s->battle==BATTLE_MENU){
  hd_rect(p,0,140,HD_W,20,HD_INK);hd_rect(p,0,140,HD_W,1,HD_COPPER);
 }
 if(s->battle==BATTLE_SPAR_RESULT){
  hd_text(p,8,145,story_spar_result(s),HD_GOLD,1,1);
  hd_text(p,142,145,"A RETURN TO PARK",HD_PAPER,1,0);
 }else if(s->battle==BATTLE_MENU){
  static const char *const names[]={"FACTS","CARE","EXIT"};
  for(unsigned i=0;i<3u;i++){
   int x=5+(int)i*79;hd_rect(p,x,141,72,16,i==s->battle_choice?HD_BARK:HD_STONE_DARK);
   hd_text(p,x+9,145,names[i],i==s->battle_choice?HD_GOLD:HD_STONE_LIT,1,0);
  }
  hd_text(p,6,30,"A START",HD_PAPER,1,0);
  hd_text(p,6,40,s->battle_choice==0u?"FAST COUNTER":s->battle_choice==1u?"ONE GUARD":"SAFE EXIT",HD_STONE_LIT,1,0);
  hd_text(p,6,50,"L AFTER B HITS",HD_GOLD,1,0);
  if(s->cult_enemy==STORY_SPAR_PARTNER&&!s->battle_progress){
   hd_rect(p,4,59,129,22,HD_INK);
   hd_text(p,6,61,"R DRILL / SEL NEXT",HD_LAMP,1,0);
   hd_text(p,6,71,story_spar_drill_name(s),HD_GOLD,1,0);
  }
 }else{
  hd_battle_controls(p);
  unsigned event=brawl_impact_kind(s->battle_impact);
  const char *note=street?"R STANCE":"";
  unsigned ink=HD_STONE_LIT;
  if(s->battle_drill==STORY_DRILL_LINK){note="JAB THEN L";ink=HD_GOLD;}
  else if(s->battle_drill==STORY_DRILL_COUNTER){
   note=story_brawl_phase(s)>=20u?"A COUNTER NOW":"WATCH WINDUP";ink=HD_GOLD;
  }else if(s->battle_drill==STORY_DRILL_FOOTWORK){
   unsigned target=story_brawl_target(s);
   note=s->battle_drill_ready?"CENTER + L":
        story_brawl_phase(s)<12u?"ALIGN WITH JAB":
        s->battle_drill_evading?"KEEP YOUR LINE":
        s->battle_lane==target?(target==0u?"DODGE RIGHT":"DODGE LEFT"):"ALIGN FIRST";
   ink=HD_GOLD;
  }
  if(street&&!event){
   unsigned phase=story_brawl_phase(s);
   unsigned guard=story_brawl_rival_guard(s->cult_enemy,phase,story_brawl_target(s));
   if(!s->battle_parry_cd&&phase>=22u&&
      brawl_strike_reaches(story_brawl_x(s),story_brawl_z(s),story_brawl_target(s))){
    note="A COUNTER NOW";ink=HD_GOLD;
   }else if(guard){
    note=guard==BRAWL_GUARD_HIGH?(s->battle_range?"HIGH GUARD":"UP+B BREAK"):"LOW GUARD";
    ink=HD_PAPER;
   }
  }
  if(story_brawl_can_link(s)){note="L FOLLOW-UP";ink=HD_GOLD;}
  else if(story_brawl_can_riposte(s)){note="L RIPOSTE";ink=HD_GOLD;}
  else if(event==BRAWL_LINK_HIT){note="2 HIT COMBO";ink=HD_GOLD;}
  else if(event==BRAWL_BREAK){note="GUARD BROKEN";ink=HD_GOLD;}
  else if(event==BRAWL_COUNTER){note="COUNTER";ink=HD_GOLD;}
  else if(event==BRAWL_BLOCK||event==BRAWL_DEFLECT){note="BLOCK";ink=HD_PAPER;}
  if(s->battle==BATTLE_STREET_FINISH){note="BOUT WON";ink=HD_GOLD;}
  hd_text(p,6,147,note,ink,1,1);
 }
}
typedef void (*FighterOcclusion)(uint8_t *,int,int);
typedef void (*FighterWeather)(uint8_t *,unsigned);
typedef struct {
 int x,z,side,target,guard,recoil,gait_x,gait_z;
 unsigned kind,strike,windup,kick;
} FighterDraw;
static void fighter_contact(uint8_t *p,Hd3Camera c,const FighterDraw *pose,int rear,
                           unsigned event,unsigned remaining,int kick){
 if(remaining<6u)return;
 int blocked=event==BRAWL_DEFLECT||event==BRAWL_BLOCK;
 int received=rear?(event==BRAWL_HURT||event==BRAWL_BLOCK):
                   (event==BRAWL_HIT||event==BRAWL_LINK_HIT||event==BRAWL_COUNTER||event==BRAWL_DEFLECT||
                    event==BRAWL_BREAK);
 if(!received)return;
 const FighterBuild *b=&fighter_builds[rear?4u:pose->kind];
 int height=blocked?(pose->guard==2?b->hip+15:b->head-14):kick?76:88;
 Hd3Screen q;
 if(!hd3_project(c,(Hd3){pose->x+8,height,pose->z+(rear?13:-15)},&q))return;
 int sign=rear?-1:1,spread=9-(int)remaining;
 unsigned rim=blocked?HD_GLASS_LIT:HD_LAMP,core=blocked?HD_REFLECT:HD_PAPER;
 hd_line(p,q.x+sign*spread,q.y-3,q.x+sign*(spread+2),q.y-6,rim);
 hd_line(p,q.x+sign*spread,q.y+2,q.x+sign*(spread+2),q.y+4,rim);
 hd_rect(p,q.x-1,q.y-1,2,2,core);
}
static void draw_fighters(uint8_t *p,const Story *s,unsigned frame,int street,
                          FighterOcclusion occlude,FighterWeather weather){
 unsigned rival=s->cult_enemy==STORY_SPAR_PARTNER?3u:s->cult_enemy%3u,phase=story_brawl_phase(s);
 int x=story_brawl_x(s),z=story_brawl_z(s);
 Hd3Camera cam=street?hd3_street_camera():hd3_camera(arena_camera_x(x),arena_camera_yaw(x));
 if(street)cam.x=hd_battle_camera_side(x);
 int active=s->battle==BATTLE_DODGE;
 unsigned lane=story_brawl_target(s);
 /* The fist crossing the beat belongs to the old target, including the
    first recovery frames. The opening stance has no preceding strike. */
 if(phase<6u&&story_brawl_beat(s)&&!story_brawl_feint(s,story_brawl_beat(s)-1u))
  lane=(unsigned)story_attack_lane(s,(int)story_brawl_beat(s)-1);
 unsigned event=brawl_impact_kind(s->battle_impact),remaining=brawl_impact_left(s->battle_impact);
 unsigned stagger=(remaining+1u)&~1u;
 FighterDraw actors[2]={
  {.z=275,.kind=rival,.side=lane==0u?-1:1,.target=brawl_lane_x(lane)},
  {.x=x,.z=z,.side=1}
 };
 FighterDraw *enemy=&actors[0],*danny=&actors[1];
 if(active){
  enemy->windup=arena_windup(phase);
  enemy->strike=s->battle_timer<6u?0:arena_extension(phase);
  enemy->x=((int)lane-1)*(int)enemy->windup*8/10;
  if(street)enemy->guard=(int)story_brawl_rival_guard(rival,phase,story_brawl_target(s));
 }
 int ring_contact=!street&&enemy->strike&&(phase>=25u||phase<6u);
 if(brawl_rival_staggered(s->battle_impact)&&!ring_contact){
  enemy->x=0;enemy->side=1;enemy->target=0;enemy->strike=enemy->windup=0;
  enemy->guard=0;enemy->recoil=(int)stagger;
 }else if(event==BRAWL_DEFLECT&&remaining>=6u&&enemy->guard)enemy->recoil=9;
 unsigned attack=story_brawl_attack_ticks(s),hand=s->battle_damage;
 int kicking=story_brawl_is_kick(s);
 if(attack&&event==BRAWL_HIT&&hand)--hand;
 if(kicking){
  danny->kick=arena_player_kick_pose(attack);hand=!!(s->battle_punch&STORY_BRAWL_LEFT_LEG_FLAG);
 }else danny->strike=arena_player_jab_pose(attack);
 if(event==BRAWL_COUNTER){danny->strike=arena_player_counter_pose(remaining);if(hand)--hand;}
 danny->side=(hand&1u)?-1:1;danny->guard=s->battle_parry!=0u;
 unsigned lat=s->anim&15u,dep=s->battle_depth_ticks;
 danny->gait_x=lat<=BRAWL_SIDE_TICKS?(int)(lat<4u?lat:8u-lat):0;
 danny->gait_z=dep<=BRAWL_DEPTH_TICKS?(int)(dep<3u?dep:6u-dep)*2:0;
 if(s->battle_range)danny->gait_z=-danny->gait_z;
 if(event==BRAWL_HURT||event==BRAWL_BLOCK){
  unsigned recoil=event==BRAWL_HURT?stagger:((remaining/2u+1u)&~1u);
  if(recoil){
   danny->strike=danny->kick=0;danny->guard=0;danny->side=1;danny->recoil=(int)recoil;
  }
 }
 Hd3 roots[2]={hd3_view(cam,(Hd3){enemy->x,0,enemy->z}),hd3_view(cam,(Hd3){x,0,z})};
 unsigned far=roots[1].z>roots[0].z?1u:0u;
 for(unsigned layer=0;layer<2u;layer++){
  unsigned i=far^layer;const FighterDraw *f=&actors[i];
  fighter(p,cam,f->x,f->z,f->kind,(int)i,f->strike,f->side,f->target,frame,f->guard,
          f->recoil,f->gait_x,f->gait_z,f->windup,f->kick);
  fighter_contact(p,cam,f,(int)i,event,remaining,kicking||event==BRAWL_LINK_HIT);
  Hd3Screen q;
  if(occlude&&hd3_project_view(cam,roots[i],&q))occlude(p,q.x,roots[i].z);
 }
 if(weather)weather(p,frame);
 hud(p,s,street);
}
void hd_arena_fighters_draw(uint8_t *p,const Story *s,unsigned frame,int street){
 draw_fighters(p,s,frame,street,0,0);
}
void hd_arena_street_fighters_draw(uint8_t *p,const Story *s,unsigned frame,
                                   FighterOcclusion occlude,FighterWeather weather){
 draw_fighters(p,s,frame,1,occlude,weather);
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
