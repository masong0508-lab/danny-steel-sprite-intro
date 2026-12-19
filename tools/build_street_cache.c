/* Bake the actual seeded city painter, preserving its sky, water phase and
   saved project/character variants as independent layers. Host tool only. */
#define HD_BUILD_STREET_BANK
#include "../src/hd_perspective.c"
#include <stdio.h>
#include <stdlib.h>

typedef struct Chunk {
 struct Chunk *next;
 uint32_t hash,offset;
 unsigned bytes;
 uint8_t data[];
} Chunk;
static Chunk *chunks[65536];
static uint32_t roots[HD_STREET_MAP_WORDS],bank_size=sizeof roots;
static FILE *file;
static uint8_t canvas[HD_BYTES];
static uint32_t buffer[HD_BYTES+1],water_items[HD_BYTES+1];

static unsigned intern(const void *raw,unsigned bytes){
 const uint8_t *data=raw;
 uint32_t hash=2166136261u;
 for(unsigned i=0;i<bytes;i++)hash=(hash^data[i])*16777619u;
 unsigned bucket=hash&65535u;
 for(Chunk *c=chunks[bucket];c;c=c->next)
  if(hash==c->hash&&c->bytes==bytes&&!memcmp(data,c->data,bytes))return c->offset;
 Chunk *c=malloc(sizeof *c+bytes);
 if(!c||bytes%4u||fwrite(data,1,bytes,file)!=bytes){fprintf(stderr,"street bank write failed\n");exit(1);}
 c->hash=hash;c->offset=bank_size;c->bytes=bytes;c->next=chunks[bucket];chunks[bucket]=c;
 memcpy(c->data,data,bytes);bank_size+=bytes;
 return c->offset;
}
static unsigned spans(void){
 unsigned words=0;
 for(unsigned i=0;i<HD_BYTES;){
  if(canvas[i]==255u){i++;continue;}
  unsigned start=i++;
  while(i<HD_BYTES&&canvas[i]!=255u)i++;
  unsigned len=i-start,pad=start&3u,used=(pad+len+3u)/4u;
  buffer[words++]=start|(len<<16);
  memset(buffer+words,0,4u*used);
  memcpy((uint8_t *)(buffer+words)+pad,canvas+start,len);
  words+=used;
 }
 buffer[words++]=0;
 return intern(buffer,4u*words);
}
static unsigned billboard(const SceneBillboard *item,const HdBattleLocation *at,Story *s){
 unsigned kind=item->kind,n=kind=='R'||kind=='M'?10u:kind=='F'?2u:1u;
 uint32_t record[11]={kind};
 for(unsigned k=0;k<n;k++){
  s->art_steps=s->song_steps=(uint8_t)(k%5u);
  s->project_style=k<5u?0:(STORY_STYLE_ART_WARM|STORY_STYLE_SONG_SOFT);
  s->rescue_stage=kind=='F'&&k?STORY_RESCUE_MISSING:STORY_RESCUE_NONE;
  memset(canvas,255,sizeof canvas);
  draw_billboard(canvas,item,0,s,hd_battle_heading(at));
  for(unsigned x=0;x<HD_W;x++){
   if(!wall_type[x]||wall_depth[x]>=item->depth)continue;
   unsigned bottom=79u+wall_half_height[wall_depth[x]>>5];
   if(bottom>140u)bottom=140u;
   for(unsigned y=wall_top_at(x)<0?0u:(unsigned)wall_top_at(x);y<bottom;y++)canvas[y*HD_W+x]=255u;
  }
  record[1+k]=spans();
 }
 return intern(record,4u*(n+1u));
}
static unsigned scene(Story *s,const HdBattleLocation *at,unsigned pose){
 uint32_t record[5+MAX_VISIBLE_BILLBOARDS];
 HdBattleLocation camera=hd_battle_pose(*at,pose);
 int cx=camera.x,cy=camera.y;
 memset(canvas,255,sizeof canvas);wall_cache_valid=0;
 cast_walls(canvas,cx,cy,at->fx,at->fy,at->rx,at->ry);
 floor_render(canvas,s,cx,cy,at->fx,at->fy,at->rx,at->ry,0);
 unsigned water=0;
 for(unsigned i=0;i<HD_BYTES;i++)if(canvas[i]>=64u&&canvas[i]!=255u){
  unsigned tag=canvas[i]-64u;
  water_items[++water]=i|((tag&63u)<<16);
  canvas[i]=tag&64u?HD_REFLECT:HD_GLASS;
 }
 water_items[0]=water;
 record[0]=spans();record[1]=intern(water_items,(water+1u)*4u);
 HdBattleWall walls[WALL_RAYS];unsigned nearest=UINT16_MAX;
 for(unsigned ray=0;ray<WALL_RAYS;ray++){
  walls[ray]=hd_debug_city_wall(ray?ray_end[ray-1u]:0u);
  if(walls[ray].depth<nearest)nearest=walls[ray].depth;
 }
 record[2]=intern(walls,sizeof walls);record[3]=nearest;
 s->rescue_stage=STORY_RESCUE_NONE;s->flags=STORY_ALL;
 unsigned count=render_billboards(canvas,cx,cy,at->fx,at->fy,at->rx,at->ry,0,s,at->rival);
 record[4]=count;
 for(unsigned i=0;i<count;i++){
  /* A future parcel with a foreground billboard uses the live renderer,
     which can restore a prop between fighters. */
  if(visible[i].depth<HD_BATTLE_MAX_FIGHTER_DEPTH)return 0;
  record[5+i]=billboard(visible+i,at,s);
 }
 return intern(record,(5u+count)*4u);
}
int main(int argc,char **argv){
 uint32_t endian=1;
 if(argc!=2||*(const uint8_t *)&endian!=1u)return 2;
 file=fopen(argv[1],"wb");
 if(!file||fwrite(roots,1,sizeof roots,file)!=sizeof roots)return 1;
 static const int ax[]={3,17,18},ay[]={7,7,12},dx[]={1,0,-1,0},dy[]={0,1,0,-1};
 unsigned built=0;
 for(unsigned seed=0;seed<STORY_WORLD_LAYOUTS;seed++){
  story_world_set(seed);
  for(unsigned enemy=0;enemy<3u;enemy++)for(unsigned d=0;d<4u;d++){
   int x=ax[enemy],y=ay[enemy];story_world_place(&x,&y);
   Story s={0};s.x=(uint8_t)(x-dx[d]);s.y=(uint8_t)(y-dy[d]);
   s.cult_enemy=(uint8_t)enemy;s.facing=(uint8_t)d;
   HdBattleLocation at;
   if(!hd_battle_location(&s,&at))continue;
   for(unsigned pose=0;pose<HD_BATTLE_VIEWS;pose++){
    unsigned view=scene(&s,&at,pose);
    roots[hd_street_index(seed,enemy,d,pose)]=view;
    if(view)built++;
   }
  }
 }
 if(fseek(file,0,SEEK_SET)||fwrite(roots,1,sizeof roots,file)!=sizeof roots||fclose(file))return 1;
 printf("Street bank: %u exact views, %u ROM bytes\n",built,bank_size);
 return 0;
}
