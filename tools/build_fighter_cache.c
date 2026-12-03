/* Bake from the production geometry. All storage below is host-only. */
#include "hd_fighter_cache.h"
#include "hd_arena_view.h"
#include "story_brawl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUCKETS=131072, TRANSPARENT=255 };
typedef struct {unsigned hash,offset,length,next;} Block;
typedef struct {HdFighterKey key;unsigned pose,next;} Entry;
static unsigned block_heads[BUCKETS],entry_heads[BUCKETS];
static unsigned color_slots[BUCKETS],color_count;
static uint32_t colors[65536];
static Block *blocks;
static Entry *entries;
static uint32_t *dictionary;
static unsigned block_count,block_cap,word_count,word_cap,entry_count,entry_cap;
static uint8_t native[HD_BYTES],blank[HD_W];
static uint32_t backdrop[HD_BYTES/4],replay[HD_BYTES/4];

static void fail(const char *message){fprintf(stderr,"Fighter exporter: %s\n",message);exit(1);}
static void *grow(void *data,unsigned *capacity,unsigned need,size_t width){
 if(need<=*capacity)return data;
 unsigned n=*capacity?*capacity*2u:1024u;
 while(n<need)n*=2u;
 void *result=realloc(data,(size_t)n*width);
 if(!result)fail("out of host memory");
 *capacity=n;return result;
}
/* Intern arbitrary word sequences. Exact comparisons resolve hash collisions.
   Blank rows/strips, shared body areas, and identical poses occupy ROM once. */
static unsigned intern(const uint32_t *words,unsigned length){
 unsigned hash=2166136261u;
 for(unsigned i=0;i<length;i++)hash=(hash^words[i])*16777619u;
 unsigned bucket=(hash^(hash>>16))&(BUCKETS-1u);
 for(unsigned link=block_heads[bucket];link;link=blocks[link-1u].next){
  Block b=blocks[link-1u];
  if(b.hash==hash&&b.length==length&&!memcmp(dictionary+b.offset,words,length*4u))return b.offset;
 }
 dictionary=grow(dictionary,&word_cap,word_count+length,sizeof *dictionary);
 blocks=grow(blocks,&block_cap,block_count+1u,sizeof *blocks);
 blocks[block_count]=(Block){hash,word_count,length,block_heads[bucket]};
 block_heads[bucket]=++block_count;
 unsigned offset=word_count;
 memcpy(dictionary+offset,words,length*4u);word_count+=length;
 return offset;
}
/* Full-color four-pixel words recur in sleeves, trunks, shadows, and faces.
   The cartridge reads one 16-bit ID and one aligned 32-bit native word. */
static unsigned color_id(uint32_t ink){
 unsigned slot=((ink*2654435761u)^(ink>>13))&(BUCKETS-1u);
 while(color_slots[slot]){
  unsigned id=color_slots[slot]-1u;
  if(colors[id]==ink)return id;
  slot=(slot+1u)&(BUCKETS-1u);
 }
 if(color_count>=65536u)fail("native color dictionary overflow");
 colors[color_count]=ink;color_slots[slot]=color_count+1u;
 return color_count++;
}
static unsigned encode_row(const uint8_t *src){
 uint16_t tokens[HD_W+2];
 uint32_t packed[HD_W/2+1];
 unsigned used=0,base=0,x=0;
 while(x<HD_W){
  while(x<HD_W&&src[x]==TRANSPARENT)x++;
  if(x==HD_W)break;
  unsigned start=x,first_word=start/4u;
  while(x<HD_W&&src[x]!=TRANSPARENT)x++;
  unsigned end_word=(x+3u)/4u,words=end_word-first_word;
  if(!used)base=first_word;
  tokens[used++]=(first_word-base)|(words<<6)|((start&3u)<<12)|(((4u-x)&3u)<<14);
  for(unsigned word=first_word;word<end_word;word++){
   uint32_t native_word=0;
   for(unsigned byte=0;byte<4u;byte++){
    unsigned pos=word*4u+byte;
    if(pos<start||pos>=x)continue;
    unsigned ink=src[pos];
    if(ink<HD_ROAD||ink>HD_GOLD)fail("mesh wrote outside its native material palette");
    native_word|=ink<<(byte*8u);
   }
   tokens[used++]=(uint16_t)color_id(native_word);
  }
 }
 tokens[used++]=0;
 if(used&1u)tokens[used++]=0;
 for(unsigned i=0;i<used;i+=2u)packed[i/2]=tokens[i]|((uint32_t)tokens[i+1u]<<16);
 unsigned offset=intern(packed,used/2u);
 if(offset>=0x1000000u)fail("scanline dictionary offset overflow");
 return (base<<24)|offset;
}
static unsigned encode_pose(void){
 uint32_t strips[HD_H/HD_FIGHTER_STRIP_ROWS],rows[HD_FIGHTER_STRIP_ROWS],image[2+HD_H/HD_FIGHTER_STRIP_ROWS];
 unsigned first=HD_H/HD_FIGHTER_STRIP_ROWS,last=0;
 for(unsigned strip=0;strip<HD_H/HD_FIGHTER_STRIP_ROWS;strip++){
  for(unsigned i=0;i<HD_FIGHTER_STRIP_ROWS;i++){
   uint8_t *src=native+(strip*HD_FIGHTER_STRIP_ROWS+i)*HD_W;
   if(!memcmp(src,blank,HD_W)){rows[i]=0;continue;}
   rows[i]=encode_row(src);
   if(strip<first)first=strip;
   last=strip+1u;
  }
  strips[strip]=intern(rows,HD_FIGHTER_STRIP_ROWS);
 }
 if(first>=last)fail("empty pose");
 image[0]=first;image[1]=last;
 memcpy(image+2,strips+first,(last-first)*4u);
 return intern(image,last-first+2u);
}
static void verify(unsigned pose){
 memcpy(replay,backdrop,sizeof replay);
 hd_fighter_replay((uint8_t *)replay,dictionary,colors,pose);
 for(unsigned i=0;i<HD_BYTES;i++){
  uint8_t expected=native[i]==TRANSPARENT?((uint8_t *)backdrop)[i]:native[i];
  if(((uint8_t *)replay)[i]!=expected)fail("native pose replay mismatch");
 }
}
static void add(Hd3Camera camera,int x,int z,unsigned kind,int rear,unsigned strike,int side,
 int target_x,unsigned bob,int guard,int recoil,int gx,int gz,unsigned windup,unsigned kick){
 HdFighterKey key;
 if(!hd_fighter_key(&key,camera,x,z,kind,rear,strike,side,target_x,bob*12,guard,recoil,gx,gz,windup,kick))
  fail("enumerated pose cannot be represented");
 unsigned hash=key.body*2654435761u^key.action*2246822519u;
 unsigned bucket=(hash^(hash>>16))&(BUCKETS-1u);
 for(unsigned link=entry_heads[bucket];link;link=entries[link-1u].next)
  if(!hd_fighter_key_order(entries[link-1u].key,key))return;
 memset(native,TRANSPARENT,sizeof native);
 hd_arena_fighter_model(native,camera,x,z,kind,rear,strike,side,target_x,bob*12,guard,recoil,gx,gz,windup,kick);
 unsigned pose=encode_pose();
 verify(pose);
 entries=grow(entries,&entry_cap,entry_count+1u,sizeof *entries);
 entries[entry_count]=(Entry){key,pose,entry_heads[bucket]};
 entry_heads[bucket]=++entry_count;
}
static Hd3Camera street_camera(int x){
 Hd3Camera c=hd3_street_camera();c.x=x;return c;
}
static Hd3Camera ring_camera(int player_x){
 return hd3_camera(arena_camera_x(player_x),arena_camera_yaw(player_x));
}
static void opponent(Hd3Camera camera,unsigned kind){
 /* A confirmed hit interrupts the rival and recenters their balance. */
 for(int recoil=0;recoil<=BRAWL_IMPACT_TICKS;recoil+=2)
  for(unsigned bob=0;bob<2;bob++)add(camera,0,275,kind,0,0,1,0,bob,0,recoil,0,0,0,0);
 for(unsigned lane=0;lane<3;lane++)for(unsigned phase=0;phase<STORY_BATTLE_BEAT;phase++){
  unsigned windup=arena_windup(phase),strike=arena_extension(phase);
  int x=((int)lane-1)*(int)windup*8/10;
  int guard=(int)story_brawl_rival_guard(kind,phase,lane);
  for(unsigned bob=0;bob<2;bob++){
   add(camera,x,275,kind,0,strike,lane==0?-1:1,brawl_lane_x(lane),bob,guard,0,0,0,windup,0);
   if(guard)add(camera,x,275,kind,0,strike,lane==0?-1:1,brawl_lane_x(lane),bob,guard,9,0,0,windup,0);
  }
 }
}
static void opponents(void){
 for(int camera=HD_BATTLE_SIDE-16;camera<=HD_BATTLE_SIDE+16;camera+=8)
  for(unsigned kind=0;kind<3;kind++)
   opponent(street_camera(camera),kind);
}
static void player_actions(int x,int z,int gx,int gz,unsigned bob,int ring){
 Hd3Camera camera=ring?ring_camera(x):street_camera(hd_battle_camera_side(x));
 int planted=(x==0||x==BRAWL_SIDE||x==-BRAWL_SIDE)&&!gx;
 int settled=(z==BRAWL_CLOSE||z==BRAWL_FAR)&&!gz;
 for(int guard=0;guard<2;guard++)add(camera,x,z,0,1,0,1,0,bob,guard,0,gx,gz,0,0);
 if(ring&&!settled&&!planted)return;
 for(int recoil=2;recoil<=BRAWL_IMPACT_TICKS;recoil+=2)
  add(camera,x,z,0,1,0,1,0,bob,0,recoil,gx,gz,0,0);
 if((!planted&&!settled)||(ring&&!settled))return;
 for(int side=-1;side<=1;side+=2){
  for(unsigned ticks=1;ticks<=STORY_BRAWL_PUNCH_TICKS;ticks++){
   unsigned reach=arena_player_jab_pose(ticks);
   add(camera,x,z,0,1,reach,side,0,bob,0,0,gx,gz,0,0);
  }
  if(planted&&settled)for(unsigned ticks=1;ticks<=BRAWL_IMPACT_TICKS;ticks++){
   unsigned counter=arena_player_counter_pose(ticks);
   for(int guard=0;guard<2;guard++)
    add(camera,x,z,0,1,counter,side,0,bob,guard,0,gx,gz,0,0);
  }
  for(unsigned ticks=1;ticks<=STORY_BRAWL_KICK_TICKS;ticks++){
   unsigned kick=arena_player_kick_pose(ticks);
   add(camera,x,z,0,1,0,side,0,bob,0,0,gx,gz,0,kick);
  }
 }
}
static void players(int ring){
 for(unsigned lane=0;lane<3;lane++)for(unsigned from=0;from<3;from++){
  if(lane+1u<from||from+1u<lane)continue;
  unsigned transitions=from==lane?0u:BRAWL_SIDE_TICKS;
  for(unsigned lat=0;lat<=transitions;lat++){
   int x=brawl_lateral(lane,(from<<4)|lat),gx=lat<4u?(int)lat:8-(int)lat;
   if(ring)opponent(ring_camera(x),3);
   for(unsigned range=0;range<2;range++)for(unsigned dep=0;dep<=BRAWL_DEPTH_TICKS;dep++){
    int z=brawl_depth(range,dep),gz=(dep<3u?(int)dep:6-(int)dep)*2;
    for(unsigned bob=0;bob<2;bob++)player_actions(x,z,gx,range?-gz:gz,bob,ring);
   }
  }
 }
}
static int compare(const void *aa,const void *bb){
 const Entry *a=aa,*b=bb;return hd_fighter_key_order(a->key,b->key);
}
static void write_word(FILE *out,uint32_t n){
 uint8_t bytes[4]={(uint8_t)n,(uint8_t)(n>>8),(uint8_t)(n>>16),(uint8_t)(n>>24)};
 if(fwrite(bytes,1,4,out)!=4)fail("ROM bank write failed");
}
int main(int argc,char **argv){
 if(argc!=2)return 2;
 memset(blank,TRANSPARENT,sizeof blank);
 for(unsigned i=0;i<HD_BYTES;i++)((uint8_t *)backdrop)[i]=(uint8_t)((i*13u+i/HD_W)&31u);
 uint32_t zero=0;intern(&zero,1);
 opponents();unsigned rival_count=entry_count;
 printf("All rival poses occupy %u bytes\n",(word_count+color_count+entry_count*3u)*4u);
 players(0);unsigned danny_count=entry_count-rival_count;
 unsigned street_bytes=(2u+entry_count*3u+color_count+word_count)*4u;
 players(1);
 printf("Optional ring: %u additional native poses, %u additional bytes\n",entry_count-rival_count-danny_count,
  (2u+entry_count*3u+color_count+word_count)*4u-street_bytes);
 unsigned bytes=(2u+entry_count*3u+color_count+word_count)*4u;
 printf("Fighter bank: %u street rival poses, %u street Danny poses, %u shared records, %u bytes; every pose matched the native mesh\n",
  rival_count,danny_count,block_count,bytes);
 if(bytes>HD_FIGHTER_ROM_LIMIT)fail("independent ROM bank budget exceeded");
 qsort(entries,entry_count,sizeof *entries,compare);
 FILE *out=fopen(argv[1],"wb");if(!out)fail("cannot open output");
 write_word(out,entry_count);write_word(out,color_count);
 for(unsigned i=0;i<entry_count;i++){
  write_word(out,entries[i].key.body);write_word(out,entries[i].key.action);write_word(out,entries[i].pose);
 }
 for(unsigned i=0;i<color_count;i++)write_word(out,colors[i]);
 for(unsigned i=0;i<word_count;i++)write_word(out,dictionary[i]);
 if(fclose(out))fail("ROM bank close failed");
 free(dictionary);free(blocks);free(entries);
 return 0;
}
