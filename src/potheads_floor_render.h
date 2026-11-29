#pragma once
#include "potheads_floor_trace.h"

typedef struct { int co,si,shift,squash; } PotRoll;
static PotRoll pot_roll_transform(unsigned t){
 static const int16_t turn[9][2]={
  {256,0},{251,50},{237,98},{213,142},{181,181},
  {142,213},{98,237},{50,251},{0,256}
 };
 if(t>CINE_OPEN_ROLL_TICKS)t=CINE_OPEN_ROLL_TICKS;
 unsigned pivot=t>32u?32u:t, i=pivot/4u, n=pivot%4u;
 unsigned travel=t>12u?t-12u:0u;
 PotRoll r={turn[i][0],turn[i][1],(int)(travel*travel/32u),(int)(t<16u?t:16u)};
 if(i<8u){
  r.co=pot_trace_lerp(r.co,turn[i+1u][0],n,4u);
  r.si=pot_trace_lerp(r.si,turn[i+1u][1],n,4u);
 }
 return r;
}
static PotPoint pot_roll_point(PotPoint p,PotPoint palm,const PotRoll *r,int shift){
 int x=p.x-palm.x,y=(p.y-palm.y)*(64-r->squash)/64;
 return (PotPoint){palm.x+pot_set_round(x*r->co-y*r->si,256)+shift,
                   palm.y+pot_set_round(x*r->si+y*r->co,256)};
}

typedef struct {
 const PotFloorKey *a,*b;
 unsigned elapsed,span,weight;
 PotRoll roll;
 PotPoint palm;
} PotFloorSample;
static void pot_floor_sample(PotFloorSample *s,unsigned tick){
 const PotFloorKey *keys;unsigned last;
 s->weight=0;
 if(tick>580u&&tick<690u){
  keys=pot_floor_inversion;last=sizeof pot_floor_inversion/sizeof *keys-1u;
  s->weight=tick<596u?(tick-580u):tick>674u?(690u-tick):16u;
 }else if(tick>1000u&&tick<=POT_TRACE_LAST_TICK){
  keys=pot_floor_crop;last=sizeof pot_floor_crop/sizeof *keys-1u;
  s->weight=tick<1016u?tick-1000u:16u;
 }else return;
 unsigned first=0;
 while(first+1u<last){
  unsigned mid=(first+last)/2u;
  if(keys[mid].tick<=tick)first=mid;else last=mid;
 }
 s->a=&keys[first];s->b=&keys[first+1u];
 s->elapsed=tick-s->a->tick;s->span=s->b->tick-s->a->tick;
}
static PotPoint pot_floor_mix(PotPoint a,PotPoint b,unsigned n,unsigned span){
 return (PotPoint){pot_trace_lerp(a.x,b.x,n,span),pot_trace_lerp(a.y,b.y,n,span)};
}
/* The authored points already occupy the settled camera plane. Preserve each
   native pixel through the first held roll sample; transform only once.
   A photographed intersection with the right edge cannot swing in as a
   fabricated cut end during the authored departure. */
static void pot_floor_points(PotPoint *out,const PotFloorPixel *a,const PotFloorPixel *b,
 unsigned count,const PotFloorSample *s,const PotCamera *c){
 for(unsigned i=0;i<count;i++){
  PotPoint p=pot_floor_mix((PotPoint){a[i].x,a[i].y},(PotPoint){b[i].x,b[i].y},
                           s->elapsed,s->span);
  if(s->roll.squash){
   int boundary=p.x==239;
   p=pot_roll_point(p,s->palm,&s->roll,pot_set_round(s->roll.shift*9,8));
   if(boundary&&p.x<239)p.x=239;
  }
  out[i]=pot_project(c,p.x,14,131-p.y);
 }
}
/* At the two short seams the regular costume and the keyed costume use
   different vertex origins/windings. Match perimeter order and morph the
   actual old polygons, so a large shoulder pouch neither flashes nor pops. */
static unsigned pot_floor_correspondence(const PotPoint *to,const PotPoint *from,unsigned count){
 unsigned best=0,best_cost=~0u;
 for(unsigned dir=0;dir<2u;dir++)for(unsigned start=0;start<count;start++){
  unsigned cost=0;
  for(unsigned i=0;i<count;i++){
   unsigned j=(start+(dir?count-i:i))%count;
   int x=to[i].x-from[j].x,y=to[i].y-from[j].y;cost+=(unsigned)(x*x+y*y);
  }
  if(cost<best_cost){best_cost=cost;best=start+dir*count;}
 }
 return best;
}
static void pot_floor_morph(PotPoint *to,const PotPoint *from,unsigned count,
 unsigned mapping,unsigned weight){
 unsigned start=mapping%count,reverse=mapping/count;
 for(unsigned i=0;i<count;i++){
  unsigned j=(start+(reverse?count-i:i))%count;
  to[i]=pot_floor_mix(from[j],to[i],weight,16u);
 }
}
static void pot_floor_reveal(PotPoint *points,unsigned count,unsigned weight){
 if(weight==16u)return;
 int x=0,y=0;
 for(unsigned i=0;i<count;i++){x+=points[i].x;y+=points[i].y;}
 PotPoint center={x/(int)count,y/(int)count};
 for(unsigned i=0;i<count;i++)points[i]=pot_floor_mix(center,points[i],weight,16u);
}
static int pot_floor_area(const PotPoint *points,unsigned count){
 int area=0;
 for(unsigned i=0,j=count-1;i<count;j=i++)
  area+=points[j].x*points[i].y-points[i].x*points[j].y;
 return area!=0;
}
/* Four connected strips round the folds without a convex hull cutting
   across the armhole. Endpoint spacing follows the local cloth width. */
static void pot_floor_fabric(uint8_t *p,const PotPoint hem[8],const PotPoint fold[2]){
 PotPoint inner[5]={hem[0],hem[1],fold[0],hem[2],hem[3]};
 PotPoint outer[5]={hem[7],hem[6],fold[1],hem[5],hem[4]};
 PotPoint lip[8],edge[8],bottom[8];
 unsigned count=0;
 for(unsigned i=0;i<5u;i++){
  unsigned sides=(i==0u||i==4u)?1u:2u;
  for(unsigned j=0;j<sides;j++){
   unsigned next=i;
   if(sides==2u)next=j?i+1u:i-1u;
   lip[count]=pot_floor_mix(inner[i],inner[next],1,5);
   bottom[count]=pot_floor_mix(outer[i],outer[next],1,5);
   unsigned depth=i==1u?5u:i==3u?2u:4u;
   edge[count]=pot_floor_mix(lip[count],bottom[count],depth,8);
   count++;
  }
 }
 for(unsigned i=1;i<count;i++){
  PotPoint shadow[4]={edge[i-1],edge[i],bottom[i],bottom[i-1]};
  PotPoint light[4]={lip[i-1],lip[i],edge[i],edge[i-1]};
  pot_shape(p,shadow,4,HD_GOLD);
  pot_shape(p,light,4,HD_LAMP);
 }
 /* Two short, tapered pleats turn towards opposite sides of the same
    pocket. Keep their ends inside the lit edge and lower material. */
 PotPoint crease[3]={pot_floor_mix(lip[2],edge[2],3,8),edge[3],
                     pot_floor_mix(lip[3],edge[3],4,8)};
 pot_shape(p,crease,3,HD_GOLD);
 PotPoint gleam[3]={edge[4],pot_floor_mix(edge[5],bottom[5],3,8),edge[6]};
 pot_shape(p,gleam,3,HD_LAMP);
}
static void pot_floor_lining(uint8_t *p,const PotPoint q[4],unsigned ink){
 if(!pot_floor_area(q,4))return;
 PotPoint rounded[8];
 for(unsigned i=0;i<4u;i++){
  rounded[2*i]=pot_floor_mix(q[i],q[(i+3u)%4u],1,4);
  rounded[2*i+1u]=pot_floor_mix(q[i],q[(i+1u)%4u],1,4);
 }
 pot_shape(p,rounded,8,ink);
}
static void pot_floor_fold(uint8_t *p,const PotCamera *c,const PotFloorSample *s,
 const PotFloorFold *keys,unsigned count){
 if(!s->weight)return;
 unsigned tick=s->a->tick+s->elapsed;
 if(tick<keys[0].tick||tick>keys[count-1u].tick)return;
 unsigned i=0;
 while(i+2u<count&&keys[i+1].tick<=tick)i++;
 PotFloorSample part=*s;
 part.elapsed=tick-keys[i].tick;part.span=keys[i+1].tick-keys[i].tick;
 PotPoint q[6];
 pot_floor_points(q,keys[i].outline,keys[i+1].outline,6,&part,c);
 if(!pot_floor_area(q,6))return;
 pot_shape(p,q,6,HD_GOLD);
 q[4]=pot_floor_mix(q[4],q[2],2,8);q[5]=pot_floor_mix(q[5],q[1],2,8);
 pot_shape(p,q,6,HD_LAMP);
}
static void pot_floor_costume(uint8_t *p,const PotCamera *c,const PotFloorSample *s,
 const PotPoint *old_chest,const PotPoint *old_suit,const PotPoint *old_light){
 PotPoint shirt[6],waist[6],trousers[8],hem[8],lip[8],fold[2],lining[4];
 pot_floor_points(shirt,s->a->shirt,s->b->shirt,6,s,c);
 pot_floor_points(waist,s->a->waist,s->b->waist,6,s,c);
 pot_floor_points(trousers,s->a->trousers,s->b->trousers,8,s,c);
 pot_floor_points(hem,s->a->hem,s->b->hem,8,s,c);
 pot_floor_points(fold,s->a->fold,s->b->fold,2,s,c);
 pot_floor_points(lining,s->a->lining,s->b->lining,4,s,c);
 /* The bright folded lip shares the yellow edge. The lower face hangs
    under it, remaining broad enough to read at native resolution. */
 for(unsigned i=0;i<4u;i++){
  lip[i]=hem[i];
  lip[7u-i]=pot_floor_mix(hem[i],hem[7u-i],i==1u?6u:4u,8u);
 }
 if(s->weight<16u){
  unsigned order=pot_floor_correspondence(hem,old_suit,8);
  pot_floor_morph(hem,old_suit,8,order,s->weight);
  pot_floor_morph(lip,old_light,8,order,s->weight);
  pot_floor_morph(shirt,old_chest,6,pot_floor_correspondence(shirt,old_chest,6),s->weight);
  pot_floor_reveal(waist,6,s->weight);
  pot_floor_reveal(trousers,8,s->weight);
 }
 pot_shape(p,shirt,6,HD_STONE_DARK);
 PotPoint tuck[4]={pot_floor_mix(shirt[0],shirt[3],2,8),
                   pot_floor_mix(shirt[1],shirt[3],4,8),
                   pot_floor_mix(shirt[4],shirt[5],6,8),shirt[5]};
 pot_shape(p,tuck,4,HD_ROAD);
 if(pot_floor_area(waist,6)){
  pot_shape(p,waist,6,HD_SKIN);
  /* The shaded side turns under the dark waistband. */
  PotPoint side[3]={waist[3],waist[4],pot_floor_mix(waist[4],waist[1],3,8)};
  pot_shape(p,side,3,HD_COPPER);
 }
 if(pot_floor_area(trousers,8)){
  pot_shape(p,trousers,8,HD_ROAD);
  /* A narrow, softer plane turns the flank into the near hip without
     drawing a rail across the whole cropped thigh. */
  PotPoint hip[4]={trousers[0],trousers[1],trousers[2],
                   pot_floor_mix(trousers[1],trousers[5],2,8)};
  pot_shape(p,hip,4,HD_STONE_DARK);
 }
 if(s->weight<16u){
  pot_shape(p,hem,8,HD_GOLD);
  pot_shape(p,lip,8,HD_LAMP);
  if(s->weight<8u)return;
  /* Finish easing the extra crease out of the regular tunic perimeter. */
  unsigned w=s->weight-8u;
  fold[0]=pot_floor_mix(pot_floor_mix(hem[1],hem[2],1,2),fold[0],w,8);
  fold[1]=pot_floor_mix(pot_floor_mix(hem[5],hem[6],1,2),fold[1],w,8);
  pot_floor_reveal(lining,4,s->weight);
 }
 pot_floor_fold(p,c,s,pot_floor_front_flap,sizeof pot_floor_front_flap/sizeof *pot_floor_front_flap);
 pot_floor_fabric(p,hem,fold);
 pot_floor_lining(p,lining,s->a->tick>=1074u?HD_ROAD:HD_INK);
}
