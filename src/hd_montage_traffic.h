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
/* Project each panel of a single solid car to sixteenths of a pixel. Units along the near sill
   are rear bumper -20, rear axle 0, front axle 100 and front bumper 120.
   Across is a percentage of body width. Height is in hundredths of a
   wheel radius. Both wheel centres and bumper ends come from the trace. */
typedef struct {int along,across,height;} CarPoint;
typedef struct {TrafficCarKey key;int depth,mirror;} CarView;
static PotPoint traffic_point(const CarView *view,CarPoint point){
 TrafficCarKey k=view->key;
 int u=point.along,r=k.radius;
 int back=k.rear_x-(3*r+1)/2;
 if(back<k.left)back=k.left;
 int x;
 if(u<0)x=16*k.rear_x+pot_set_round(16*(k.rear_x-back)*u,20);
 else if(u>100)x=16*k.front_x+pot_set_round(16*(k.right-k.front_x)*(u-100),20);
 else x=16*k.rear_x+pot_set_round(16*(k.front_x-k.rear_x)*u,100);
 int y=16*k.rear_y+pot_set_round((k.front_y-k.rear_y)*(x-16*k.rear_x),k.front_x-k.rear_x);
 int axle=u<0?0:u>100?100:u;
 int radius100=r*(100-axle/5);
 x-=pot_set_round(16*(back-k.left)*point.across,100);
 y-=pot_set_round(16*view->depth*point.across,100)+pot_set_round(16*radius100*point.height,10000);
 return (PotPoint){view->mirror?239*16-x:x,y};
}
/* Coverage is resolved straight to existing cartridge colors. Only edges
   are blended; solid panel interiors stay flat and the ROM needs no
   supersampled framebuffer. Coordinates below are sixteenths of a pixel. */
static uint8_t traffic_edge(uint8_t base,unsigned ink,int coverage){
 if(coverage<=0)return base;
 if(coverage>=32||base==ink)return (uint8_t)ink;
 static const uint8_t ramp[]={HD_INK,HD_SHADOW,HD_WET,HD_ROAD,HD_ROAD_LIGHT,HD_STONE_DARK,
  HD_ROAD_COOL,HD_GLASS,HD_MORTAR,HD_STONE,HD_PLASTER,HD_GLASS_LIT,HD_CHALK,HD_PAPER,HD_RED_SHADE};
 uint16_t a=hd_extra_palette[base-32u],b=hd_extra_palette[ink-32u];
 int r=(((a&31)*(32-coverage)+(b&31)*coverage)+16)/32;
 int g=((((a>>5)&31)*(32-coverage)+((b>>5)&31)*coverage)+16)/32;
 int blue=(((a>>10)*(32-coverage)+(b>>10)*coverage)+16)/32;
 unsigned best=base;int error=4096;
 for(unsigned i=0;i<sizeof ramp;i++){
  uint16_t c=hd_extra_palette[ramp[i]-32u];
  int dr=r-(c&31),dg=g-((c>>5)&31),db=blue-(c>>10);
  int distance=dr*dr+2*dg*dg+db*db;
  if(distance<error){error=distance;best=ramp[i];}
 }
 return (uint8_t)best;
}
static void traffic_panel(uint8_t *p,const CarView *v,const CarPoint *corners,unsigned n,unsigned ink){
 PotPoint q[8];int ymin=135*16,ymax=-1;
 for(unsigned i=0;i<n;i++){
  q[i]=traffic_point(v,corners[i]);
  if(q[i].y<ymin)ymin=q[i].y;
  if(q[i].y>ymax)ymax=q[i].y;
 }
 for(int y=ymin<0?0:ymin/16;y<135&&16*y<ymax;y++){
  int left[2]={HD_W*16,HD_W*16},right[2]={0,0};
  for(unsigned j=0;j<2;j++){
   int sy=16*y+4+(int)j*8;
   for(unsigned i=0;i<n;i++){
    PotPoint a=q[i],b=q[(i+1)%n];
    if(a.y>b.y){PotPoint t=a;a=b;b=t;}
    if(sy<a.y||sy>=b.y)continue;
    int x=a.x+(b.x-a.x)*(sy-a.y)/(b.y-a.y);
    if(x<left[j])left[j]=x;
    if(x>right[j])right[j]=x;
   }
   if(left[j]<0)left[j]=0;
   if(right[j]>HD_W*16)right[j]=HD_W*16;
  }
  int low=left[0]<left[1]?left[0]:left[1],high=right[0]>right[1]?right[0]:right[1];
  for(int x=low/16;x*16<high;x++){
   int coverage=0;
   for(unsigned j=0;j<2;j++){
    int a=left[j]>x*16?left[j]:x*16,b=right[j]<(x+1)*16?right[j]:(x+1)*16;
    if(b>a)coverage+=b-a;
   }
   uint8_t *dst=&p[y*HD_W+x];
   *dst=traffic_edge(*dst,ink,coverage);
  }
 }
}
static void traffic_disc(uint8_t *p,PotPoint hub,int rx,int ry,unsigned ink){
 int limit=16*rx*rx*ry*ry;
 for(int y=hub.y-ry;y<=hub.y+ry;y++){
  if(y<0||y>=135)continue;
  for(int x=hub.x-rx;x<=hub.x+rx;x++){
   if(x<0||x>=HD_W)continue;
   int covered=0;
   for(int j=-1;j<=1;j+=2)for(int i=-1;i<=1;i+=2){
    int dx=4*(x-hub.x)+i,dy=4*(y-hub.y)+j;
    covered+=dx*dx*ry*ry+dy*dy*rx*rx<=limit;
   }
   uint8_t *dst=&p[y*HD_W+x];
   *dst=traffic_edge(*dst,ink,covered*8);
  }
 }
}
static void traffic_wheel(uint8_t *p,const CarView *v,int axle){
 TrafficCarKey k=v->key;
 PotPoint center=traffic_point(v,(CarPoint){axle,0,0});
 PotPoint hub={pot_set_round(center.x,16),pot_set_round(center.y,16)};
 int ry=axle==0?k.radius:(k.radius*4+2)/5;
 int length=k.front_x-k.rear_x;
 int rx=(ry*length+length/2)/(length+(k.rear_x-k.left)/2);
 if(rx<2)rx=2;
 traffic_disc(p,hub,rx+1,ry+1,HD_STONE_DARK);
 traffic_disc(p,hub,rx,ry,HD_INK);
 traffic_disc(p,hub,(rx*2+1)/3,(ry*2+1)/3,HD_STONE_LIT);
 if(ry>=8){
  traffic_disc(p,hub,(rx+1)/3,(ry+1)/3,HD_STONE_DARK);
  hd_pixel(p,hub.x,hub.y,HD_PAPER);
 }
}
/* Corresponding faces on the reference's clipped side and rear views.
   Keep the rear deck, roof, glazing and sill joined throughout the turn. */
static void traffic_vehicle(uint8_t *p,CarView v,int silver){
 static const CarPoint contact[]={{-20,80,-30},{111,90,-25},{120,0,-52},{85,-8,-85},{-6,-12,-93},{-22,0,-55}};
 static const CarPoint flank[]={{-20,0,117},{4,0,154},{25,0,253},{62,0,253},{86,0,158},{116,0,127},{120,0,-8},{-20,0,-8}};
 static const CarPoint rear[]={{-20,99,106},{-20,12,119},{-20,0,110},{-20,0,-8},{-20,95,-12},{-20,100,15}};
 static const CarPoint trunk[]={{-20,100,106},{-20,0,117},{6,0,155},{6,95,151}};
 static const CarPoint backglass[]={{6,92,157},{6,5,160},{25,6,248},{25,91,245}};
 static const CarPoint roof[]={{25,92,250},{25,0,254},{62,0,254},{62,85,249}};
 static const CarPoint windscreen[]={{62,85,248},{62,0,249},{86,0,158},{86,76,162}};
 static const CarPoint hood[]={{86,78,161},{86,0,159},{116,0,127},{117,72,126}};
 static const CarPoint windows[]={{9,0,160},{26,0,237},{60,0,237},{81,0,160}};
 static const CarPoint pillar[]={{43,0,159},{47,0,159},{48,0,241},{44,0,241}};
 static const CarPoint door[]={{46,0,101},{46,0,33},{47,0,32},{47,0,102}};
 static const CarPoint handle[]={{48,0,121},{54,0,121},{54,0,114},{48,0,114}};
 static const CarPoint belt[]={{-15,0,113},{116,0,113},{115,0,103},{-16,0,99}};
 static const CarPoint skirt[]={{-17,0,30},{118,0,31},{120,0,-9},{-19,0,-9}};
 static const CarPoint bumper[]={{-20,94,36},{-20,0,41},{-20,0,19},{-20,95,14}};
 static const CarPoint plate[]={{-20,62,77},{-20,40,80},{-20,40,48},{-20,62,45}};
 static const CarPoint lamp[]={{-20,31,103},{-20,2,109},{-14,0,110},{-15,0,78},{-20,27,76}};
 static const CarPoint farlamp[]={{-20,98,96},{-20,84,99},{-20,84,74},{-20,98,70}};
 static const CarPoint headlamp[]={{107,0,114},{117,0,115},{118,0,85},{110,0,87}};
 #define PANEL(shape,color) traffic_panel(p,&v,shape,sizeof shape/sizeof shape[0],color)
 PANEL(contact,HD_ROAD);
 for(int axle=0;axle<=100;axle+=100){
  PotPoint pt=traffic_point(&v,(CarPoint){axle,0,-98});
  hd_ellipse(p,pot_set_round(pt.x,16),pot_set_round(pt.y,16),(v.key.radius+1)/2,1,HD_ROAD);
 }
 PANEL(flank,silver?HD_STONE_LIT:HD_ROAD_COOL);
 PANEL(rear,silver?HD_STONE:HD_STONE_DARK);
 PANEL(trunk,silver?HD_PAPER:HD_STONE);
 PANEL(backglass,HD_GLASS);
 PANEL(roof,silver?HD_PAPER:HD_STONE_LIT);
 PANEL(windscreen,HD_GLASS_LIT);
 PANEL(hood,silver?HD_STONE_LIT:HD_STONE);
 PANEL(windows,HD_GLASS);PANEL(pillar,HD_ROAD);
 PANEL(belt,silver?HD_PAPER:HD_STONE);
 PANEL(door,silver?HD_STONE:HD_STONE_DARK);PANEL(handle,HD_STONE_DARK);
 PANEL(skirt,HD_STONE_DARK);PANEL(bumper,HD_STONE_DARK);
 PANEL(plate,HD_PAPER);PANEL(lamp,HD_RED_SHADE);PANEL(farlamp,HD_RED_SHADE);
 PANEL(headlamp,HD_PAPER);
 #undef PANEL
 traffic_wheel(p,&v,0);traffic_wheel(p,&v,100);
}
static void montage_passing_sedan(uint8_t *p,unsigned frame){
 TrafficCarKey k=montage_sedan_position(frame);
 traffic_vehicle(p,(CarView){k,(k.radius*2+1)/3,0},1);
}
/* Locked composition, using the sign-holder contour in source picture 80.
   The same concrete joints, curb face and asphalt grain continue through
   the shadow. A narrow penumbra follows the raised sign and the head. */
static void montage_traffic_back(uint8_t *p){
 hd_rect(p,0,0,240,135,HD_PLASTER);
 PotPoint sidewalk[]={{0,55},{80,59},{160,68},{240,85},{240,135},{0,135}};
 pot_shape(p,sidewalk,6u,HD_CHALK);
 for(int i=0;i<3;i++){
  PotPoint a=sidewalk[i],b=sidewalk[i+1];
  PotPoint gutter[]={{a.x,a.y-8},{b.x,b.y-8},{b.x,b.y-4},{a.x,a.y-4}};
  PotPoint riser[]={{a.x,a.y-4},{b.x,b.y-4},{b.x,b.y+2},{a.x,a.y+2}};
  pot_shape(p,gutter,4,HD_STONE);pot_shape(p,riser,4,HD_STONE_DARK);
  hd_line(p,a.x,a.y+2,b.x,b.y+2,HD_PAPER);
 }
 hd_line(p,14,57,61,134,HD_STONE);hd_line(p,15,58,62,134,HD_STONE_LIT);
 hd_line(p,125,65,215,134,HD_STONE);hd_line(p,127,66,216,134,HD_STONE_LIT);
 hd_line(p,0,107,196,134,HD_STONE_LIT);
 hd_line(p,0,34,59,36,HD_STONE);hd_line(p,59,36,78,34,HD_STONE);
 hd_line(p,78,34,102,35,HD_STONE);
 /* Flush iron grate in the gutter, foreshortened to its street plane. */
 PotPoint drain[]={{169,62},{184,65},{190,69},{174,66}};
 pot_shape(p,drain,4u,HD_STONE_DARK);
 for(int i=0;i<4;i++)hd_line(p,172+i*3,63+i/2,175+i*3,65+i/2,HD_MORTAR);
 hd_line(p,125,63,126,67,HD_STONE_DARK);
 hd_line(p,13,52,15,56,HD_MORTAR);
 uint32_t rng=0x3788u;
 for(unsigned i=0;i<270u;i++){
  rng=rng*1664525u+1013904223u;int x=(int)((rng>>16)%240u);
  rng=rng*1664525u+1013904223u;int y=(int)((rng>>16)%135u);
  unsigned base=p[y*240+x];
  if(base==HD_CHALK||base==HD_PLASTER)
   hd_rect(p,x,y,1+(int)((rng>>9)&1u),1,base==HD_CHALK?HD_STONE_LIT:HD_STONE);
 }
 PotPoint shadow[31];
 for(unsigned i=0;i<31u;i++)shadow[i]=(PotPoint){montage_shadow_keys[1][i][0],montage_shadow_keys[1][i][1]};
 montage_trace_poly(p,shadow,31u,MONTAGE_CAST_SHADOW);
 PotPoint pole[]={{150,0},{153,0},{196,135},{191,135}};
 montage_trace_poly(p,pole,4u,MONTAGE_CAST_SHADOW);
}
static void pot_montage_traffic_reference(uint8_t *p,unsigned tick){
 unsigned frame=tick/2u;if(frame>=POT_TRAFFIC_FRAMES)frame=POT_TRAFFIC_FRAMES-1u;
 montage_traffic_back(p);
 /* A second car crosses the far lane in the opposite direction. It uses
    the same perspective as the sedan, with a separately timed wide pass. */
 int x=montage_mix(-91,178,frame,102u);
 TrafficCarKey far={(int)frame,x,x+15,7,x+43,9,x+52,5};
 traffic_vehicle(p,(CarView){far,4,1},0);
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
