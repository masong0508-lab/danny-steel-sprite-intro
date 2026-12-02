#pragma once
#include "hd_street_vehicle_trace.h"
#include "hd_street_wheel_motion.h"
#define POT_TRAFFIC_FRAMES 164u
#define POT_TRAFFIC_BANK_LIMIT 409600u
#define POT_TRAFFIC_MAGIC 0x33465254u  /* TRF3 */
#define POT_TRAFFIC_HEADER_BYTES ((4u+POT_TRAFFIC_FRAMES+1u)*4u)
_Static_assert(CINE_OPEN_TRAFFIC_TICKS==POT_TRAFFIC_FRAMES*2u,"traffic source clock");

typedef struct {
 const StreetKey *keys;
 unsigned count,first_pose,last_pose;
 const uint8_t *panels;
 unsigned wheel_style;
} StreetCar;
#define STREET_CAR(name,first,last,style) {street_##name##_track,sizeof street_##name##_track/sizeof(StreetKey),first,last,street_##name##_panels,style}
static const StreetCar street_cars[]={
 STREET_CAR(suv,0,14,0),STREET_CAR(silver,28,74,1),STREET_CAR(pearl,105,141,2)
};
#undef STREET_CAR
/* Sixteenths of one native pixel. Map the stabilized street into the
   240px frame, leaving headroom above the distant roofs. */
typedef struct {int rear_x,rear_y,front_x,front_y,left,right,height,radius;} StreetView;
static int street_coord(int a,int b,unsigned n,unsigned d){
 return pot_set_round(32*((int)(d-n)*a+(int)n*b),5*(int)d);
}
static StreetView street_pose(const StreetCar *car,unsigned frame){
 unsigned i=1;while(i+1u<car->count&&frame>(unsigned)car->keys[i].frame)i++;
 StreetKey a=car->keys[i-1u],b=car->keys[i];
 unsigned d=(unsigned)(b.frame-a.frame),n=frame-(unsigned)a.frame;
 #define COORD(field) street_coord(a.field,b.field,n,d)
 return (StreetView){COORD(rear_x),COORD(rear_y)+18*16,COORD(front_x),COORD(front_y)+18*16,
                     COORD(left),COORD(right),COORD(height),COORD(radius)};
 #undef COORD
}
static PotPoint street_panel_point(const StreetView *v,int u,int h){
 /* Input landmarks retain 8 fractional bits during the turn. Bumper
    overhangs, both axles and roof height each follow their own trace. */
 int x;
 if(u<39*256)x=v->left+pot_set_round((v->rear_x-v->left)*u,39*256);
 else if(u<121*256)x=v->rear_x+pot_set_round((v->front_x-v->rear_x)*(u-39*256),82*256);
 else x=v->front_x+pot_set_round((v->right-v->front_x)*(u-121*256),38*256);
 int sill=v->rear_y+pot_set_round((v->front_y-v->rear_y)*(x-v->rear_x),v->front_x-v->rear_x);
 return (PotPoint){x,sill+pot_set_round((h-45*256)*v->height,38*256)};
}
/* The grade uses the HD material palette plus the two off-whites already
   used by the opening for daylight. */
static uint16_t street_rgb(unsigned ink){
 if(ink==15u)return 30u|(29u<<5)|(25u<<10);
 if(ink==20u)return 31u|(30u<<5)|(26u<<10);
 return hd_extra_palette[ink-32u];
}
static uint8_t street_edge(unsigned base,unsigned ink,int coverage){
 if(coverage<=0)return (uint8_t)base;
 if(coverage>=32||base==ink)return (uint8_t)ink;
 static const uint8_t shades[]={HD_INK,HD_SHADOW,HD_WET,HD_ROAD,HD_ROAD_LIGHT,HD_STONE_DARK,
  HD_ROAD_COOL,HD_GLASS,HD_MORTAR,HD_STONE,HD_PLASTER,HD_GLASS_LIT,HD_CHALK,HD_PAPER,
  HD_RED_SHADE,HD_BRICK,HD_PLASTER_LIT,15u,20u};
 uint16_t a=street_rgb(base),b=street_rgb(ink);
 int r=((a&31)*(32-coverage)+(b&31)*coverage+16)/32;
 int g=(((a>>5)&31)*(32-coverage)+((b>>5)&31)*coverage+16)/32;
 int blue=((a>>10)*(32-coverage)+(b>>10)*coverage+16)/32;
 unsigned best=base;int error=4096;
 for(unsigned i=0;i<sizeof shades;i++){
  uint16_t c=street_rgb(shades[i]);
  int dr=r-(c&31),dg=g-((c>>5)&31),db=blue-(c>>10);
  int distance=dr*dr+2*dg*dg+db*db;
  if(distance<error){best=shades[i];error=distance;}
 }
 return (uint8_t)best;
}
static void street_panel(uint8_t *p,const PotPoint *q,unsigned n,unsigned ink){
 int ymin=135*16,ymax=-1,xmin=HD_W*16,xmax=-1;
 for(unsigned i=0;i<n;i++){
  if(q[i].y<ymin)ymin=q[i].y;
  if(q[i].y>ymax)ymax=q[i].y;
  if(q[i].x<xmin)xmin=q[i].x;
  if(q[i].x>xmax)xmax=q[i].x;
 }
 int left=xmin<0?0:xmin/16,right=xmax>=16*HD_W?HD_W:(xmax+15)/16;
 if(left>=right)return;
 for(int y=ymin<0?0:ymin/16;y<135&&y*16<ymax;y++){
  uint8_t coverage[HD_W];memset(coverage+left,0,(unsigned)(right-left));
  for(int j=4;j<=12;j+=8){
   int sy=y*16+j,hits[20];unsigned used=0;
   for(unsigned i=0;i<n;i++){
    PotPoint a=q[i],b=q[(i+1u)%n];
    if(a.y>b.y){PotPoint z=a;a=b;b=z;}
    if(sy<a.y||sy>=b.y)continue;
    int x=a.x+(b.x-a.x)*(sy-a.y)/(b.y-a.y);
    unsigned k=used;while(k&&hits[k-1u]>x){hits[k]=hits[k-1u];k--;}
    hits[k]=x;used++;
   }
   for(unsigned k=0;k+1u<used;k+=2u){
    int l=hits[k]<0?0:hits[k],r=hits[k+1u]>HD_W*16?HD_W*16:hits[k+1u];
    for(int x=l/16;x*16<r;x++){
     int a=l>x*16?l:x*16,b=r<(x+1)*16?r:(x+1)*16;
     coverage[x]+=(uint8_t)(b-a);
    }
   }
  }
  for(int x=left;x<right;x++){
   uint8_t *dst=p+y*HD_W+x;
   *dst=street_edge(*dst,ink,coverage[x]);
  }
 }
}
/* Two-by-two coverage at the measured subpixel centre keeps the tyre,
   rim and arch concentric through the small end of each pass. */
static void street_ellipse(uint8_t *p,int cx,int cy,int rx,int ry,unsigned ink){
 if(rx<1||ry<1)return;
 int left=(cx-rx)/16-1,right=(cx+rx)/16+1;
 int top=(cy-ry)/16-1,bottom=(cy+ry)/16+1;
 if(left<0)left=0;
 if(right>=HD_W)right=HD_W-1;
 if(top<0)top=0;
 if(bottom>=135)bottom=134;
 for(int y=top;y<=bottom;y++)for(int x=left;x<=right;x++){
  int covered=0;
  for(int j=4;j<=12;j+=8)for(int i=4;i<=12;i+=8){
   int dx=x*16+i-cx,dy=y*16+j-cy;
   covered+=dx*dx*ry*ry+dy*dy*rx*rx<=rx*rx*ry*ry;
  }
  uint8_t *dst=p+y*HD_W+x;*dst=street_edge(*dst,ink,8*covered);
 }
}
static void street_wheel(uint8_t *p,int cx,int cy,int rx,int ry,unsigned style,unsigned phase){
 street_ellipse(p,cx,cy-3,rx+10,ry+9,HD_STONE_DARK);
 street_ellipse(p,cx,cy,rx,ry,HD_INK);
 street_ellipse(p,cx,cy,rx*7/10,ry*7/10,HD_STONE_LIT);
 street_ellipse(p,cx,cy,rx/2,ry/2,HD_STONE_DARK);
 /* Five broad lobes on the second sedan, finer slots on the first. */
 static const signed char ring[12][2]={{16,0},{14,8},{8,14},{0,16},{-8,14},{-14,8},{-16,0},{-14,-8},{-8,-14},{0,-16},{8,-14},{14,-8}};
 unsigned spokes=style==2u?5u:style==1u?8u:6u;
 for(unsigned i=0;i<spokes;i++){
  unsigned a=(i*12u/spokes+phase)%12u;
  int x=cx+rx*ring[a][0]/40,y=cy+ry*ring[a][1]/40;
  street_ellipse(p,x,y,rx/7+2,ry/6+2,HD_CHALK);
 }
 street_ellipse(p,cx,cy,rx/5,ry/5,HD_PAPER);
}
static void street_vehicle(uint8_t *p,const StreetCar *car,unsigned frame){
 if(frame<(unsigned)car->keys[0].frame||frame>(unsigned)car->keys[car->count-1u].frame)return;
 StreetView v=street_pose(car,frame);
 if(v.right<=0||v.left>=HD_W*16)return;
 unsigned blend=frame<=car->first_pose?0u:frame>=car->last_pose?256u:
                (frame-car->first_pose)*256u/(car->last_pose-car->first_pose);
 /* A narrow contact shadow touches the wheels and body on the same
    sloping road baseline as the trace. */
 const PotPoint contact[]={{v.left,v.rear_y+v.radius/2},{v.rear_x,v.rear_y+v.radius},
  {v.front_x,v.front_y+v.radius},{v.right,v.front_y+v.radius/3},
  {v.front_x,v.front_y},{v.rear_x,v.rear_y}};
 street_panel(p,contact,6u,HD_ROAD_LIGHT);
 const uint8_t *data=car->panels;
 while(*data){
  unsigned n=*data++,ink=*data++;PotPoint q[20];
  for(unsigned i=0;i<n;i++,data+=4){
   int x=data[0]*(256-(int)blend)+data[2]*(int)blend;
   int y=data[1]*(256-(int)blend)+data[3]*(int)blend;
   q[i]=street_panel_point(&v,x,y);
  }
  street_panel(p,q,n,ink);
 }
 StreetWheelPhase phase=street_wheel_motion(car->keys,car->count,frame);
 int rear_width=v.radius*(100-(int)blend/12)/100;
 street_wheel(p,v.rear_x,v.rear_y,rear_width,v.radius,car->wheel_style,phase.rear>>8);
 street_wheel(p,v.front_x,v.front_y,rear_width*9/10,v.radius*9/10,car->wheel_style,phase.front>>8);
}
/* Locked view across the lanes. Building footprints and the curved shop
   roof are placed from the stabilized take. Signs are original game art. */
static void street_parked(uint8_t *p,int x,int y,int w,unsigned paint,int truck){
 int h=w>19?6:3;
 PotPoint side[]={{x,y-1},{x+1,y-h+2},{x+w/4,y-h+1},{x+w/3,y-h-1},
  {x+w*3/5,y-h-1},{x+w*3/4,y-h+1},{x+w-1,y-h+2},{x+w,y-1}};
 pot_shape(p,side,8,paint);
 hd_rect(p,x+w/3,y-h,w/5,2,HD_ROAD);
 if(truck)hd_rect(p,x+w*2/3,y-h+1,w/4,1,HD_ROAD_LIGHT);
 hd_line(p,x+1,y-1,x+w-1,y-1,HD_STONE_DARK);
 hd_ellipse(p,x+w/5,y,1+(w>20),1+(w>20),HD_INK);
 hd_ellipse(p,x+w*4/5,y,1+(w>20),1+(w>20),HD_INK);
 if(w>17){
  hd_pixel(p,x+w/5,y,HD_STONE);hd_pixel(p,x+w*4/5,y,HD_STONE);
  hd_line(p,x+w/3+1,y-h-1,x+w*3/5,y-h-1,HD_STONE_LIT);
  hd_pixel(p,x+w-2,y-h+2,HD_PAPER);hd_pixel(p,x+1,y-h+2,HD_BRICK_LIT);
 }
}
static void montage_traffic_back(uint8_t *p){
 hd_rect(p,0,0,HD_W,135,HD_GLASS_LIT);
 /* Broken cloud bands, low on the bright side of the sky. */
 const PotPoint cloud[]={{0,10},{14,8},{32,10},{49,7},{60,7},{68,10},{82,11},
  {97,8},{115,10},{125,8},{142,9},{152,7},{174,8},{183,6},{203,8},{222,5},{240,6},
  {240,21},{0,27}};
 montage_trace_poly(p,cloud,sizeof cloud/sizeof cloud[0],HD_CHALK);
 const PotPoint high[]={{0,6},{17,5},{27,7},{43,5},{50,6},{38,9},{7,9}};
 pot_shape(p,high,7,HD_GLASS_LIT);
 const PotPoint cloud_edge[]={{110,12},{124,10},{138,11},{149,9},{162,10},{156,12},{135,13},{113,14}};
 pot_shape(p,cloud_edge,8,HD_PAPER);
 /* Irregular tree canopy behind the roofs, on the same horizon as the
    recorded row of parked cars. */
 hd_rect(p,0,34,240,15,HD_LEAF_DARK);
 static const uint8_t crown[][3]={{0,29,9},{9,26,7},{17,22,7},{22,25,8},{34,28,6},
  {42,31,8},{58,30,8},{66,28,6},{75,29,8},{85,27,7},{95,26,9},{105,24,5},
  {113,26,7},{126,22,9},{136,21,6},{155,24,9},{169,23,8},{180,24,8},
  {195,25,10},{210,25,8},{223,23,9},{235,23,9}};
 for(unsigned i=0;i<sizeof crown/sizeof crown[0];i++){
  int x=crown[i][0],y=crown[i][1],r=crown[i][2];
  hd_ellipse(p,x,y+4,r+2,r,HD_LEAF_DARK);
  hd_ellipse(p,x-2,y,r,r*2/3, i%3?HD_LEAF_DARK:HD_STONE_DARK);
  hd_line(p,x-3,y+r,x+1,y+2,HD_BARK);
 }
 /* Dappled treetops sampled as small connected masses. Keep them below
    the roofline openings so the street silhouettes read at native size. */
 for(unsigned i=0;i<sizeof crown/sizeof crown[0];i++){
  int x=crown[i][0],y=crown[i][1],r=crown[i][2];
  PotPoint tuft[]={{x-r,y+1},{x-r+2,y-2},{x-2,y-3},{x+1,y-1},{x-1,y+1},{x-5,y}};
  pot_shape(p,tuft,6u,i%4?HD_STONE_DARK:HD_BARK);
  hd_line(p,x,y+5,x+3,y+2,HD_LEAF_DARK);
 }
 const PotPoint lot[]={{0,47},{240,34},{240,48},{0,58}};
 pot_shape(p,lot,4,HD_STONE);
 /* Ochre corner store and its low red plinth. */
 const PotPoint corner[]={{0,30},{27,31},{28,48},{0,50}};
 pot_shape(p,corner,4,HD_GOLD);
 const PotPoint plinth[]={{0,44},{28,42},{28,48},{0,50}};
 pot_shape(p,plinth,4,HD_BRICK);
 hd_line(p,0,28,26,30,HD_COPPER);hd_line(p,0,29,26,31,HD_BARK);
 hd_rect(p,0,35,7,5,HD_BRICK_DARK);hd_rect(p,10,35,7,5,HD_WET);
 hd_rect(p,20,35,5,9,HD_LEAF_DARK);
 const PotPoint annex[]={{32,33},{58,28},{60,29},{59,43},{33,45}};
 pot_shape(p,annex,5,HD_PLASTER_LIT);hd_line(p,30,33,61,27,HD_BARK);
 hd_line(p,57,31,57,42,HD_MORTAR);
 hd_line(p,32,34,57,29,HD_PAPER);hd_line(p,36,34,36,43,HD_PLASTER);
 for(int x=38;x<56;x+=4)hd_line(p,x,34,x,42,HD_CHALK);
 hd_rect(p,45,37,7,6,HD_PLASTER);hd_line(p,45,37,51,37,HD_STONE_DARK);
 hd_line(p,1,33,24,34,HD_PLASTER_LIT);
 hd_line(p,3,36,6,36,HD_BRICK_LIT);hd_pixel(p,6,38,HD_GOLD);
 hd_line(p,12,36,15,36,HD_GLASS);hd_line(p,20,43,24,43,HD_BARK);
 /* Curved white garage roof, loading doors and small blue entrance. */
 const PotPoint garage[]={{96,38},{98,30},{102,26},{108,24},{163,20},
  {171,20},{177,22},{181,28},{182,37},{100,44}};
 montage_trace_poly(p,garage,sizeof garage/sizeof garage[0],15u);
 const PotPoint frontage[]={{98,35},{165,30},{165,38},{98,44}};
 pot_shape(p,frontage,4,HD_CHALK);
 hd_line(p,103,34,103,42,HD_STONE);hd_line(p,111,31,111,41,HD_STONE);
 hd_rect(p,113,29,21,12,HD_STONE_LIT);hd_rect(p,114,31,17,9,HD_CHALK);
 hd_line(p,113,29,137,28,HD_MORTAR);hd_line(p,128,33,133,32,HD_GLASS);
 hd_rect(p,142,31,3,8,HD_GLASS);hd_line(p,138,30,146,32,HD_REFLECT);
 hd_rect(p,165,28,15,9,HD_ROAD_COOL);hd_rect(p,167,30,4,6,HD_GLASS);
 hd_line(p,164,28,179,27,HD_REFLECT);hd_rect(p,169,25,6,2,HD_GOLD);
 hd_line(p,175,22,179,28,HD_STONE);
 hd_rect(p,182,28,24,9,HD_LEAF);hd_rect(p,184,31,9,6,HD_LEAF_DARK);
 hd_rect(p,197,31,5,5,HD_ROAD);hd_line(p,182,28,205,27,HD_STONE_DARK);
 /* Vertical ribs on the curved roof and painted loading dock. */
 for(int x=106;x<165;x+=7){
  int y=25-(x-106)/18;
  hd_line(p,x,y+1,x-2,y+6,HD_CHALK);
 }
 hd_line(p,99,42,111,41,HD_PLASTER);hd_line(p,113,40,139,38,HD_STONE);
 for(int y=33;y<39;y+=2)hd_line(p,115,y,127,y-1,HD_STONE_LIT);
 hd_rect(p,135,32,3,6,HD_MORTAR);hd_pixel(p,136,36,HD_CHALK);
 hd_rect(p,168,31,2,3,HD_REFLECT);hd_rect(p,172,30,3,5,HD_GLASS);
 hd_line(p,165,36,179,35,HD_STONE_DARK);
 hd_rect(p,187,32,3,3,HD_GLASS);hd_rect(p,192,31,2,4,HD_PAPER);
 /* Roadside utilities, signboard and vehicles on the far lot. */
 hd_line(p,22,0,29,48,HD_BARK);hd_line(p,23,0,30,48,HD_STONE_DARK);
 hd_line(p,100,4,102,31,HD_STONE_DARK);hd_line(p,146,3,147,41,HD_BARK);
 hd_line(p,0,6,99,12,HD_MORTAR);hd_line(p,99,12,146,10,HD_MORTAR);
 hd_line(p,146,10,239,4,HD_MORTAR);
 hd_line(p,214,17,215,38,HD_STONE_DARK);
 hd_rect(p,208,17,23,6,HD_PAPER);hd_rect(p,211,19,13,1,HD_GLASS);
 street_parked(p,6,49,19,HD_GLASS,1);street_parked(p,32,47,33,HD_BRICK,1);
 street_parked(p,64,40,9,HD_CHALK,0);street_parked(p,73,39,12,HD_PAPER,0);
 street_parked(p,83,39,11,HD_STONE_LIT,0);street_parked(p,175,37,14,HD_STONE,0);
 street_parked(p,197,36,11,HD_STONE_LIT,0);
 const PotPoint asphalt[]={{0,54},{240,40},{240,135},{0,135}};
 pot_shape(p,asphalt,4,HD_PLASTER);
 hd_line(p,0,53,239,39,HD_STONE_DARK);
 hd_line(p,0,52,239,38,HD_CHALK);
 const PotPoint lane[]={{0,66},{240,48},{240,53},{0,71}};
 pot_shape(p,lane,4,HD_STONE);
 const PotPoint resurfaced[]={{0,76},{107,68},{178,61},{240,57},{240,59},{167,65},{97,71},{0,79}};
 pot_shape(p,resurfaced,8,HD_STONE);
 const PotPoint edge[]={{0,117},{82,103},{159,92},{240,83},{240,85},{161,94},{67,109},{0,119}};
 pot_shape(p,edge,8,HD_STONE);
 hd_line(p,8,97,65,90,HD_PLASTER_LIT);hd_line(p,134,80,178,75,HD_PLASTER_LIT);
 hd_line(p,107,61,126,60,HD_CHALK);hd_line(p,169,55,181,54,HD_CHALK);
 hd_line(p,7,129,37,123,HD_STONE);hd_line(p,37,123,49,124,HD_STONE);
 uint32_t grit=0x13312065u;
 for(unsigned i=0;i<440;i++){
  grit=1664525u*grit+1013904223u;int x=(int)((grit>>16)%240u);
  grit=1664525u*grit+1013904223u;int y=55+(int)((grit>>16)%80u);
  if(p[y*HD_W+x]==HD_PLASTER)hd_rect(p,x,y,1+(int)((grit>>9)&1u),1,HD_STONE);
 }
 /* Transfer the retained sign-holder's shadow to near pavement. Only
    the vehicles move in the locked composition. */
 PotPoint shadow[31];
 for(unsigned i=0;i<31u;i++){
  int x=montage_shadow_keys[1][i][0],y=montage_shadow_keys[1][i][1];
  int screen_y=y<44?70+y*3/4:103+(y-44)*32/91;
  if(i==4u||i==5u)screen_y-=3;
  shadow[i]=(PotPoint){12+x*9/10,screen_y};
 }
 montage_trace_poly(p,shadow,31u,MONTAGE_CAST_SHADOW);
}
static void pot_montage_traffic_reference(uint8_t *p,unsigned tick){
 unsigned frame=tick/2u;if(frame>=POT_TRAFFIC_FRAMES)frame=POT_TRAFFIC_FRAMES-1u;
 montage_traffic_back(p);
 for(unsigned i=0;i<sizeof street_cars/sizeof street_cars[0];i++)street_vehicle(p,&street_cars[i],frame);
 hd_rect(p,0,135,HD_W,25,HD_INK);
}
/* One aligned ROM backdrop and independently addressed absolute word
   spans. Every picture is seekable, including an empty patch after a car
   leaves. The opening's existing bounded span decoder handles each patch. */
static inline int pot_traffic_unpack(uint8_t *p,const uint32_t *bank,unsigned bytes,unsigned frame){
 const unsigned first=POT_TRAFFIC_HEADER_BYTES+ROTO_PIXELS;
 if(!p||!bank||(((uintptr_t)p|(uintptr_t)bank|bytes)&3u)||frame>=POT_TRAFFIC_FRAMES||
    bytes<first||bytes>POT_TRAFFIC_BANK_LIMIT)return 0;
 if(bank[0]!=POT_TRAFFIC_MAGIC||bank[1]!=POT_TRAFFIC_FRAMES||bank[2]!=bytes||
    bank[3]!=ROTO_PIXELS||bank[4]!=first||bank[4u+POT_TRAFFIC_FRAMES]!=bytes)return 0;
 unsigned start=bank[4u+frame],end=bank[5u+frame];
 if(((start|end)&3u)||start<first||start>end||end>bytes||end-start>ROTO_PACKET_MAX)return 0;
 const uint8_t *src=(const uint8_t *)bank;
 hd_render_copy(p,src+POT_TRAFFIC_HEADER_BYTES,ROTO_PIXELS);
 if(!roto_apply_words(p,src+start,end-start))return 0;
 hd_rect(p,0,135,HD_W,25,HD_INK);
 return 1;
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
