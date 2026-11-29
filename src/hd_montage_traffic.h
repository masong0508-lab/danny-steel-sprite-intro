#pragma once

#define POT_TRAFFIC_FRAMES 103u
#define POT_TRAFFIC_BANK_LIMIT 409600u
#define POT_TRAFFIC_MAGIC 0x32465254u  /* TRF2 */
#define POT_TRAFFIC_HEADER_BYTES ((4u+POT_TRAFFIC_FRAMES+1u)*4u)
_Static_assert(CINE_OPEN_TRAFFIC_TICKS==POT_TRAFFIC_FRAMES*2u,"traffic source clock");

/* A single, top-cropped passing sedan in 3788.mp4. Coordinates are
   estimated in the native 240x135 reference view. The first rear wheel
   lies outside the crop; its position is inferred for image placement.
   Body ends and both wheel centres are tracked separately: apparent
   wheelbase and body height change at different rates in this view. */
typedef struct {
 int frame,left,rear_x,rear_y,front_x,front_y,right,radius;
} TrafficCarKey;
static const TrafficCarKey traffic_sedan_keys[]={
 {0,-305,-260,-15,-42,-8,-13,24},{5,-224,-174,-13,29,6,56,21},
 {10,-114,-76,-6,93,13,117,18},{15,-36,5,3,136,18,156,15},
 {20,40,70,9,164,21,181,12},{25,70,110,15,180,24,195,11},
 {30,91,135,18,190,28,203,10},{35,105,152,21,197,30,209,9},
 {40,117,164,24,201,32,214,8},{50,134,180,28,207,34,218,7},
 {60,148,188,30,209,34,219,6},{80,159,196,35,215,38,225,5},
 {90,165,201,36,219,39,228,5},{102,162,191,37,207,40,215,5}
};
static TrafficCarKey montage_sedan_position(unsigned frame){
 unsigned i=0,last=sizeof traffic_sedan_keys/sizeof traffic_sedan_keys[0]-1u;
 while(i<last&&frame>(unsigned)traffic_sedan_keys[i+1u].frame)i++;
 TrafficCarKey a=traffic_sedan_keys[i];
 if(i==last)return a;
 TrafficCarKey b=traffic_sedan_keys[i+1u];
 unsigned n=frame-(unsigned)a.frame,d=(unsigned)(b.frame-a.frame);
 return (TrafficCarKey){(int)frame,montage_mix(a.left,b.left,n,d),
  montage_mix(a.rear_x,b.rear_x,n,d),montage_mix(a.rear_y,b.rear_y,n,d),
  montage_mix(a.front_x,b.front_x,n,d),montage_mix(a.front_y,b.front_y,n,d),
  montage_mix(a.right,b.right,n,d),montage_mix(a.radius,b.radius,n,d)};
}
static inline unsigned montage_shadow_ink(unsigned ink){
 switch(ink){
 case 20u:case HD_PAPER:return HD_STONE_LIT;
 case HD_STONE_LIT:case 57u:return HD_STONE;
 case HD_GLASS_LIT:return HD_GLASS;
 case HD_STONE:case HD_PLASTER_LIT:case HD_PLASTER:return HD_ROAD_COOL;
 case HD_RED:return HD_RED_SHADE;
 default:return ink;
 }
}
static inline int traffic_shade_at(uint8_t ink){return ink==21u||ink==29u||ink==HD_SHADOW;}

/* Keep corresponding wheels anchored while the original side and rear
   artwork come into view. The tail occupies progressively more of the
   visible left side of the vehicle as it turns away. */
static void montage_passing_sedan(uint8_t *p,unsigned frame){
 TrafficCarKey k=montage_sedan_position(frame);
 int left=k.left<0?0:k.left,right=k.right>=HD_W?HD_W-1:k.right;
 /* The near car casts into frame before its nose enters. Its contact
    shadow narrows underneath the receding wheels as the car moves away. */
 int reach=2*k.radius;
 PotPoint shadow[6]={
  {k.left,k.rear_y},{k.rear_x,k.rear_y+k.radius},
  {k.front_x,k.front_y+k.radius*3/4},{k.right+reach,k.front_y-2},
  {k.right+reach/2,k.front_y-k.radius},{k.rear_x,k.rear_y-2}
 };
 pot_shape(p,shadow,6u,HD_SHADOW);
 if(left>right)return;
 int turn=frame<=25u?0:frame>=43u?100:montage_mix(0,100,frame-25u,18u);
 for(int x=left;x<=right;x++){
  int rear=turn>0&&(turn==100||(x-k.left)*100<(k.right-k.left)*turn);
  const uint8_t *art=rear?montage_sedan_rear:montage_sedan_side;
  int u0=rear?28:10,u1=rear?51:56;
  int v0=rear?24:12,v1=rear?25:18;
  int u;
  if(x<k.rear_x)u=montage_mix(0,u0,(unsigned)(x-k.left),(unsigned)(k.rear_x-k.left));
  else if(x<k.front_x)u=montage_mix(u0,u1,(unsigned)(x-k.rear_x),(unsigned)(k.front_x-k.rear_x));
  else u=montage_mix(u1,MONTAGE_CAR_W-1,(unsigned)(x-k.front_x),(unsigned)(k.right-k.front_x));
  int dx=k.front_x-k.rear_x;
  int baseline=k.rear_y+pot_set_round((k.front_y-k.rear_y)*(x-k.rear_x),dx);
  int texbase=v0+pot_set_round((v1-v0)*(u-u0),u1-u0);
  int across=x<k.rear_x?0:x>k.front_x?dx:x-k.rear_x;
  int radius=k.radius-pot_set_round(k.radius*across,4*dx);
  int bottom=baseline+radius+3;if(bottom>134)bottom=134;
  for(int y=0;y<=bottom;y++){
   int v=texbase+pot_set_round((y-baseline)*(rear?5:6),radius);
   /* A source-cropped vehicle entering from the top has material above
      its available side-view sprite. The far end of the shot shows the
      complete roof, so retain that sprite's transparency. */
   if(v<0){if(rear)continue;v=0;}
   if(v>=MONTAGE_CAR_H)continue;
   unsigned ink=art[v*MONTAGE_CAR_W+u];if(!ink)continue;
   uint8_t *dst=p+y*HD_W+x;
   *dst=(uint8_t)(traffic_shade_at(*dst)?montage_shadow_ink(ink):ink);
  }
 }
}
static void montage_far_suv(uint8_t *p,int x,int y,int w,int h,int tilt,int dark){
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){
  int dx=x+i,dy=y+j+(i-w/2)*tilt/w;
  if(dx<0||dx>=HD_W||dy<0||dy>=135)continue;
  unsigned ink=montage_white_suv[(j*MONTAGE_CAR_H/h)*MONTAGE_CAR_W+i*MONTAGE_CAR_W/w];
  if(ink){
   uint8_t *dst=p+dy*HD_W+dx;
   if(dark&&(ink==20u||ink==HD_PAPER||ink==HD_CHALK||ink==HD_STONE_LIT))ink=HD_STONE_DARK;
   *dst=(uint8_t)(traffic_shade_at(*dst)?montage_shadow_ink(ink):ink);
  }
 }
}
static void montage_traffic_back(uint8_t *p,unsigned frame){
 hd_rect(p,0,0,240,135,HD_PLASTER);
 int c0=montage_mix(60,55,frame,102),c1=montage_mix(60,57,frame,102);
 int c2=montage_mix(62,70,frame,102),c3=montage_mix(67,90,frame,102);
 PotPoint sidewalk[6]={{0,c0},{80,c1},{160,c2},{240,c3},{240,135},{0,135}};
 pot_shape(p,sidewalk,6u,HD_CHALK);
 PotPoint kerb[8]={{0,c0-4},{80,c1-4},{160,c2-4},{240,c3-4},{240,c3+1},{160,c2+1},{80,c1+1},{0,c0+1}};
 pot_shape(p,kerb,8u,21u);
 for(int i=0;i<3;i++){
  PotPoint a=sidewalk[i],b=sidewalk[i+1];
  hd_line(p,a.x,a.y+2,b.x,b.y+2,20u);hd_line(p,a.x,a.y+4,b.x,b.y+4,38u);
 }
 /* Static road grit in ground coordinates. Randomness does not advance
    between pictures; newly entering pavement has its own material. */
 int shift=montage_mix(0,69,frame,102);
 uint32_t rng=0x3788u;
 for(unsigned i=0;i<840u;i++){
  rng=rng*1664525u+1013904223u;int x=(int)((rng>>16)%312u)-shift;
  rng=rng*1664525u+1013904223u;int y=(int)((rng>>16)%135u);
  if(x>=0&&x<240){
   unsigned base=p[y*240+x];
   if(base==HD_PLASTER||base==HD_CHALK)
    hd_pixel(p,x,y,base==HD_PLASTER?HD_STONE:HD_STONE_LIT);
  }
 }
 int a=montage_mix(104,25,frame,102),b=montage_mix(164,83,frame,102);
 hd_line(p,a,c1+4,b,134,HD_STONE_DARK);hd_line(p,a+1,c1+5,b+1,134,20u);
 hd_line(p,195-shift/2,84,239-shift/2,115,HD_STONE_LIT);
 hd_ellipse(p,86-shift,35,5,1,HD_ROAD_COOL);
 hd_ellipse(p,210-shift,112,5,2,HD_PLASTER);
 /* Measured intermediate board travel (x=100,78,56,45,34 at source
    frames 0,30,60,80,102). At the right/left crops individual parts of
    the same silhouette may leave the picture. */
 static const PotPoint end[31]={
  {34,17},{49,4},{69,8},{81,13},{83,8},{89,10},{91,16},
  {103,24},{116,40},{99,44},{86,39},{84,48},{77,60},{65,86},
  {53,112},{43,135},{22,135},{39,91},{48,77},{33,96},{15,119},
  {1,135},{-20,135},{2,105},{20,82},{39,61},{49,51},{55,39},
  {69,31},{56,30},{44,24}
 };
 PotPoint shadow[31];
 int travel=frame<=60u?montage_mix(0,44,frame,60u):montage_mix(44,55,frame-60u>20u?20u:frame-60u,20u);
 for(unsigned i=0;i<31u;i++){
  int x=montage_shadow_keys[1][i][0],y=montage_shadow_keys[1][i][1];
  if(frame<=80u)shadow[i]=(PotPoint){montage_mix(montage_shadow_keys[0][i][0],x,(unsigned)travel,55u),
    montage_mix(montage_shadow_keys[0][i][1],y,(unsigned)travel,55u)};
  else shadow[i]=(PotPoint){montage_mix(x,end[i].x,frame-80u,22u),montage_mix(y,end[i].y,frame-80u,22u)};
 }
 montage_trace_poly(p,shadow,31u,21u);
 int px=montage_mix(183,116,frame,102),qx=montage_mix(239,149,frame,102);
 PotPoint pole[4]={{px,0},{px+3,0},{qx+6,135},{qx,135}};pot_shape(p,pole,4u,21u);
 PotPoint farpole[4]={{px+31,0},{px+34,0},{240,67+shift/4},{240,61+shift/4}};
 pot_shape(p,farpole,4u,21u);
}
static void pot_montage_traffic_reference(uint8_t *p,unsigned tick){
 unsigned frame=tick/2u;if(frame>=POT_TRAFFIC_FRAMES)frame=POT_TRAFFIC_FRAMES-1u;
 montage_traffic_back(p,frame);
 int pan=montage_mix(0,67,frame,102);
 /* The far kerb, sky and parked vehicles enter the upper-right crop
    as the camera tilts. Their projected baseline follows the road. */
 int horizon=montage_mix(-16,33,frame,102);
 PotPoint verge[3]={{240-horizon*3,0},{240,0},{240,horizon}};
 if(horizon>0){
  pot_shape(p,verge,3,HD_REFLECT);
  hd_line(p,240-horizon*3,0,239,horizon,HD_STONE_DARK);
 }
 int tilt=montage_mix(4,18,frame,102);
 montage_far_suv(p,169-pan,-15+(int)frame/9,60,23,tilt,1);
 montage_far_suv(p,238-pan,-13+(int)frame/7,46,20,tilt,0);
 if(frame>56u)montage_far_suv(p,258-(int)(frame-56u),1+(int)(frame-56u)/4,42,20,tilt,1);
 montage_passing_sedan(p,frame);
 hd_rect(p,0,135,240,25,HD_INK);
}
/* TRF2 stores a shared dictionary of complete four-pixel words and
   independently addressable pictures. 0..127 are common words; 128..143
   introduce a 12-bit index. 144..199 repeat the previous word, while
   200..255 copy the corresponding stretch of the previous 240px row.
   Each run restores 1..56 aligned words directly to the normal canvas. */
/* Smaller Thumb instructions reduce cartridge fetch time for this
   branch-heavy stream decoder. Keep its code and dictionary in ROM. */
#if defined(__arm__)
#define POT_TRAFFIC_DECODE __attribute__((target("thumb"),optimize("Os"),long_call,noinline,unused))
#else
#define POT_TRAFFIC_DECODE __attribute__((unused))
#endif
static POT_TRAFFIC_DECODE int pot_traffic_unpack(uint8_t *p,const uint32_t *bank,unsigned bytes,unsigned frame){
 if(!p||!bank||((uintptr_t)p&3u)||frame>=POT_TRAFFIC_FRAMES||
    bytes<POT_TRAFFIC_HEADER_BYTES||bytes>POT_TRAFFIC_BANK_LIMIT)return 0;
 unsigned count=bank[3],first=POT_TRAFFIC_HEADER_BYTES+count*4u;
 if(bank[0]!=POT_TRAFFIC_MAGIC||bank[1]!=POT_TRAFFIC_FRAMES||bank[2]!=bytes||
    !count||count>4096u||first>=bytes||bank[4]!=first||
    bank[4u+POT_TRAFFIC_FRAMES]!=bytes)return 0;
 unsigned start=bank[4u+frame],end=bank[5u+frame];
 if(start<first||start>=end||end>bytes)return 0;
 const uint8_t *in=(const uint8_t *)bank+start,*limit=(const uint8_t *)bank+end;
 const uint32_t *dict=bank+POT_TRAFFIC_HEADER_BYTES/4u;
 PotCameraWord *base=(PotCameraWord *)(void *)p,*out=base,*stop=base+ROTO_WORDS;
 while(in<limit){
  unsigned op=*in++;
  if(op<144u){
   unsigned id=op;
   if(op>=128u){
    if(in==limit)return 0;
    id=((op-128u)<<8)|*in++;
   }
   if(id>=count||out==stop)return 0;
   *out++=dict[id];
  }else if(op<200u){
   unsigned n=op-143u;
   if(out==base||(unsigned)(stop-out)<n)return 0;
   uint32_t word=out[-1];
   while(n>=4u){out[0]=word;out[1]=word;out[2]=word;out[3]=word;out+=4;n-=4u;}
   while(n--)*out++=word;
  }else{
   unsigned n=op-199u;
   if((unsigned)(out-base)<HD_W/4u||(unsigned)(stop-out)<n)return 0;
   const PotCameraWord *above=out-HD_W/4u;
   while(n>=4u){
    out[0]=above[0];out[1]=above[1];out[2]=above[2];out[3]=above[3];
    out+=4;above+=4;n-=4u;
   }
   while(n--)*out++=*above++;
  }
 }
 if(out!=stop)return 0;
 hd_rect(p,0,135,240,25,HD_INK);return 1;
}
static inline void pot_montage_traffic(uint8_t *p,unsigned tick){
 if(tick>=CINE_OPEN_TRAFFIC_TICKS)tick=CINE_OPEN_TRAFFIC_TICKS-1u;
#if defined(DANNY_OPENING_CACHE) && defined(__arm__) && !defined(HOST_TEST)
 extern const uint32_t pot_traffic_cache_bytes[];
 extern const uint8_t pot_traffic_cache_end[];
 unsigned bytes=(unsigned)((uintptr_t)pot_traffic_cache_end-(uintptr_t)pot_traffic_cache_bytes);
 if(pot_traffic_unpack(p,pot_traffic_cache_bytes,bytes,tick/2u))return;
#endif
 pot_montage_traffic_reference(p,tick);
}
