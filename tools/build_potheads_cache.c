/* Bake exact native 30-Hz pictures from the authored 60-Hz timeline.
   ROT3 separates sequential deltas from independent cue recovery records. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <lz4hc.h>
#include "hd_potheads_film.h"
static uint32_t base_words[HD_BYTES/4u],frame_words[HD_BYTES/4u],prev_words[HD_BYTES/4u];
static uint32_t guarded[ROTO_WORDS+2u],decoded[ROTO_PACKET_MAX/4u+2u],packet[ROTO_PACKET_MAX/4u];
static char compressed[LZ4_COMPRESSBOUND(ROTO_PACKET_MAX)];
/* Settled dance-local caption and recovery points. Camera pictures
   are independently addressable; they never consume ROT3 seek space. */
static const unsigned anchors[]={38,60,135,166,294,300,405,422,504,POT_CACHE_SAMPLES-1u};
#define SEEK_COUNT (sizeof anchors/sizeof anchors[0])
static uint32_t header[6u+POT_CACHE_SAMPLES+2u*SEEK_COUNT];
static unsigned max_packet,raw_packets;
static unsigned patch(const uint32_t *a,const uint32_t *b,uint32_t *out,unsigned gap){
 unsigned at=0,i=0;
 while(i<ROTO_WORDS){
  if(a[i]==b[i]){i++;continue;}
  unsigned start=i,end=++i;
  while(i<ROTO_WORDS&&i-end<gap){if(a[i]!=b[i])end=i+1u;i++;}
  unsigned n=end-start;
  if(at+1u+n>ROTO_PACKET_MAX/4u)return UINT32_MAX;
  out[at++]=start|(n<<16);memcpy(out+at,b+start,n*4u);at+=n;
 }
 return at*4u;
}
static int put(FILE *out,const void *p,unsigned n){return fwrite(p,1,n,out)==n;}
static int encode(FILE *out,const uint32_t *from,const uint32_t *to,unsigned *at){
 /* Choose the smallest real encoded packet, without lowering resolution,
    dropping pictures or changing the decoder. Host CPU only. */
 static const unsigned gaps[]={1u,2u,3u,4u,5u,6u,8u,10u,12u,16u};
 unsigned best=UINT32_MAX,best_raw=UINT32_MAX,best_gap=0;
 for(unsigned j=0;j<sizeof gaps/sizeof gaps[0];j++){
  unsigned n=patch(from,to,packet,gaps[j]);
  if(n>ROTO_PACKET_MAX)continue;
  int z=n?LZ4_compress_HC((const char *)packet,compressed,(int)n,sizeof compressed,9):0;
  if(n&&z<=0)continue;
  unsigned stored=(z>0&&(unsigned)z<n)?(unsigned)z:n;
  unsigned padded=(stored+3u)&~3u;
  if(padded<best||(padded==best&&n<best_raw)){best=padded;best_raw=n;best_gap=gaps[j];}
 }
 if(!best_gap)return 0;
 unsigned n=patch(from,to,packet,best_gap);
 if(n>max_packet)max_packet=n;
 int z=n?LZ4_compress_HC((const char *)packet,compressed,(int)n,sizeof compressed,9):0;
 if(n&&z<=0)return 0;
 /* Keep the original winning packet unless a deeper offline parse
    actually reduces its padded size. No decoder, frame or RAM change;
    revalidate the chosen stream with the cartridge decoder below. */
 if(z>0){
  static char deeper[LZ4_COMPRESSBOUND(ROTO_PACKET_MAX)];
  int better=LZ4_compress_HC((const char *)packet,deeper,(int)n,sizeof deeper,12);
  unsigned old_size=(unsigned)z<n?(unsigned)z:n;
  if(better>0&&(unsigned)better<n&&(((unsigned)better+3u)&~3u)<((old_size+3u)&~3u)){
   z=better;memcpy(compressed,deeper,(unsigned)z);
  }
 }
 if((unsigned)z>=n)z=0;
 decoded[0]=decoded[ROTO_PACKET_MAX/4u+1u]=0xAFAFAFAFu;
 guarded[0]=guarded[ROTO_WORDS+1u]=0xB7B7B7B7u;
 const uint8_t *payload=(const uint8_t *)packet;
 if(z){
  if(!roto_lz4_decode((const uint8_t *)compressed,(unsigned)z,(uint8_t *)(decoded+1u),n)||
     memcmp(decoded+1u,packet,n))return 0;
  payload=(const uint8_t *)(decoded+1u);
 }else raw_packets++;
 memcpy(guarded+1u,from,ROTO_PIXELS);
 if(!roto_apply_words((uint8_t *)(guarded+1u),payload,n)||
    memcmp(guarded+1u,to,ROTO_PIXELS)||
    decoded[0]!=0xAFAFAFAFu||decoded[ROTO_PACKET_MAX/4u+1u]!=0xAFAFAFAFu||
    guarded[0]!=0xB7B7B7B7u||guarded[ROTO_WORDS+1u]!=0xB7B7B7B7u)return 0;
 uint32_t lengths=n|((unsigned)z<<16);
 unsigned stored=z?(unsigned)z:n,padded=(stored+3u)&~3u;
 if(*at+4u+padded>ROTO_CLIP_LIMIT)return 0;
 static const uint8_t zeros[3]={0,0,0};
 if(!put(out,&lengths,4u)||!put(out,z?(const void *)compressed:(const void *)packet,stored)||
    !put(out,zeros,padded-stored))return 0;
 *at+=4u+padded;return 1;
}
#ifdef DANNY_ROTO_HOST_TEST
static unsigned base_calls,live_calls;
static void counted_base(uint8_t *p){base_calls++;pot_scene_fixed(p);}
static void counted_live(uint8_t *p,unsigned t){live_calls++;pot_film_live(p,t);}
static int compare_runtime(const uint32_t *clip,unsigned t){
 uint8_t *out=(uint8_t *)(void *)hd_shared_frame;
 roto_cache_begin_frame(1);
 if(!roto_cache_render(out,clip,t,counted_base,counted_live))return 0;
 unsigned sample=t>=POT_CACHE_LAST?POT_CACHE_SAMPLES-1u:t/2u;
 pot_film_live((uint8_t *)frame_words,sample==POT_CACHE_SAMPLES-1u?POT_CACHE_LAST:sample*2u);
 memset(out,HD_INK,2u*HD_W);memset(frame_words,HD_INK,2u*HD_W);
 if(memcmp(out,frame_words,ROTO_PIXELS))return 0;
 for(unsigned i=ROTO_PIXELS;i<HD_BYTES;i++)if(out[i]!=HD_INK)return 0;
 /* Emulate live captions writing only the reserved region. */
 memset(out+ROTO_PIXELS,HD_PAPER,HD_BYTES-ROTO_PIXELS);
 return 1;
}
static int verify_runtime(FILE *out,unsigned bytes){
 uint32_t *clip=malloc(bytes);if(!clip)return 0;
 int ok=0;unsigned count=0;
 if(fseek(out,0,SEEK_SET)||fread(clip,1,bytes,out)!=bytes)goto done;
 roto_cache_begin_frame(0);
 for(unsigned t=0;t<=POT_CACHE_LAST+1u;t+=2u){
  if(!compare_runtime(clip,t))goto done;
  count++;
 }
 if(base_calls!=1u||live_calls)goto done;
 unsigned seeks=0;
 for(unsigned i=0;i<SEEK_COUNT;i++)for(unsigned k=0;k<=ROTO_SEEK_WINDOW;k++){
  unsigned sample=anchors[i]+k;if(sample>=POT_CACHE_SAMPLES)continue;
  roto_cache_begin_frame(0);memset(hd_shared_frame,0xA5,HD_BYTES);
  unsigned before=live_calls;
  if(!compare_runtime(clip,sample*2u)||live_calls!=before)goto done;
  count++;seeks++;
 }
 unsigned catches=0;
 for(unsigned start=90u;start+ROTO_ADVANCE_WINDOW<POT_CACHE_SAMPLES;start+=11u){
  roto_cache_begin_frame(0);
  if(!compare_runtime(clip,start*2u))goto done;
  unsigned cost=0,end=start+ROTO_ADVANCE_WINDOW;
  for(unsigned i=start+1u;i<=end;i++){
   unsigned off=clip[5u+i],lengths=*(const uint32_t *)((const uint8_t *)clip+off);
   cost+=(lengths&65535u)+(lengths>>16);
  }
  unsigned before=live_calls;
  if(!compare_runtime(clip,end*2u))goto done;
  if(cost<=ROTO_ADVANCE_BUDGET){
   if(live_calls!=before)goto done;
   catches++;
  }
  count+=2u;
 }
 if(!catches)goto done;
 printf("ROT3 bounded catch-up: %u exact eight-sample replays without live painting\n",catches);
 uint32_t rng=41u;
 for(unsigned i=0;i<128u;i++){
  rng=rng*1664525u+1013904223u;
  if(i%7u==0u){roto_cache_begin_frame(0);memset(hd_shared_frame,0xA5,HD_BYTES);}
  unsigned t=rng%(POT_CACHE_LAST+200u);
  if(!compare_runtime(clip,t)||!compare_runtime(clip,t+2u)||!compare_runtime(clip,t+4u))goto done;
  count+=3u;
 }
 printf("ROT3 production runtime: %u exact presented pictures, %u cue recoveries without live painting; sequential one base, no live draws\n",count,seeks);
 ok=1;
done:
 roto_cache_begin_frame(0);free(clip);return ok;
}
#endif
/* Host-only block interning. All 120 exact native pictures can be
   decoded independently, avoiding catch-up during large camera motion. */
static int build_camera(const char *path,unsigned frames,unsigned limit,void (*paint)(uint8_t *,unsigned),const char *label){
 enum { HASH_SIZE=131072 };
 const unsigned indices=frames*POT_CAMERA_BLOCKS;
 uint32_t *dict=malloc(65535u*16u),*hash=calloc(HASH_SIZE,sizeof *hash);
 uint16_t *map=malloc(indices*sizeof *map);
 unsigned count=0,ok=0;
 uint8_t *clip=0;
 if(!dict||!hash||!map)goto done;
 for(unsigned f=0;f<frames;f++){
  paint((uint8_t *)frame_words,f*2u);
  for(unsigned j=0;j<HD_BYTES;j++)if(((uint8_t *)frame_words)[j]>=64u)goto done;
  for(unsigned i=0;i<POT_CAMERA_BLOCKS;i++){
   const uint32_t *v=frame_words+i*4u;
   uint32_t h=2166136261u;
   for(unsigned k=0;k<4u;k++)h=(h^v[k])*16777619u;
   unsigned slot=h&(HASH_SIZE-1u);
   while(hash[slot]&&memcmp(dict+4u*(hash[slot]-1u),v,16u))
    slot=(slot+1u)&(HASH_SIZE-1u);
   if(!hash[slot]){
    if(count>=65535u)goto done;
    memcpy(dict+4u*count,v,16u);hash[slot]=++count;
   }
   map[f*POT_CAMERA_BLOCKS+i]=(uint16_t)(hash[slot]-1u);
  }
 }
 unsigned bytes=16u+count*16u+indices*2u;
 if(bytes>limit)goto done;
 clip=malloc(bytes);if(!clip)goto done;
 uint32_t head[4]={POT_CAMERA_MAGIC,frames,count,bytes};
 memcpy(clip,head,16u);memcpy(clip+16u,dict,count*16u);
 memcpy(clip+16u+count*16u,map,indices*2u);
 /* Exercise the identical production decoder on all pictures in
    reverse order, so no previous picture can mask a decode defect. */
 for(unsigned k=frames;k;k--){
  unsigned f=k-1u;
  paint((uint8_t *)frame_words,f*2u);
  memset(hd_shared_frame,0xa5,HD_BYTES);
  if(!pot_picture_unpack((uint8_t *)hd_shared_frame,clip,bytes,f,frames,limit)||
     memcmp(hd_shared_frame,frame_words,HD_BYTES))goto done;
 }
 FILE *out=fopen(path,"wb");if(!out)goto done;
 int written=put(out,clip,bytes);int closed=fclose(out);
 if(!written||closed){remove(path);goto done;}
 printf("%s: %u exact independent native pictures, %u shared blocks, %u bytes (limit %u); all pictures pixel-equal\n",
        label,frames,count,bytes,limit);
 ok=1;
done:
 free(clip);free(map);free(hash);free(dict);
 if(!ok)fputs("CAM1 generation, exact-pixel verification or camera budget failed\n",stderr);
 return (int)ok;
}
/* Only the encoder owns these search tables. The cartridge restores
   aligned native words without another framebuffer or RAM dictionary. */
typedef struct {uint32_t word,count;} TrafficWord;
enum { TRAFFIC_WORD_LIMIT=4096, TRAFFIC_HASH_SIZE=8192 };
static unsigned traffic_word_slot(uint32_t value,const TrafficWord *words,const uint16_t *hash){
 unsigned h=(value^(value>>15))*2654435761u>>(32-13);
 while(hash[h]&&words[hash[h]-1u].word!=value)h=(h+1u)&(TRAFFIC_HASH_SIZE-1u);
 return h;
}
static int traffic_frequency(const void *pa,const void *pb){
 const TrafficWord *a=pa,*b=pb;
 if(a->count!=b->count)return a->count>b->count?-1:1;
 return a->word<b->word?-1:a->word>b->word;
}
static unsigned traffic_encode_picture(uint8_t *packet,unsigned room,
          const uint32_t *frame,const TrafficWord *words,const uint16_t *hash){
 unsigned pos=0,used=0;
 while(pos<ROTO_WORDS){
  uint32_t value=frame[pos];
  unsigned max=ROTO_WORDS-pos;if(max>56u)max=56u;
  unsigned horizontal=0,vertical=0;
  if(pos&&frame[pos-1u]==value){
   while(horizontal<max&&frame[pos+horizontal]==value)horizontal++;
  }
  if(pos>=HD_W/4u){
   while(vertical<max&&frame[pos+vertical]==frame[pos+vertical-HD_W/4u])vertical++;
  }
  unsigned span=horizontal>=vertical?horizontal:vertical;
  unsigned id=hash[traffic_word_slot(value,words,hash)]-1u;
  if(used>=room)return 0;
  if(span>=2u||(span==1u&&id>=128u)){
   packet[used++]=(uint8_t)((horizontal>=vertical?143u:199u)+span);
   pos+=span;
  }else{
   if(id>=128u){
    if(used+1u>=room)return 0;
    packet[used++]=(uint8_t)(128u+(id>>8));
   }
   packet[used++]=(uint8_t)id;pos++;
  }
 }
 return used;
}
static int build_traffic(const char *path){
 uint8_t *bank=malloc(POT_TRAFFIC_BANK_LIMIT),*canvas=(uint8_t *)frame_words;
 TrafficWord *words=calloc(TRAFFIC_WORD_LIMIT,sizeof *words);
 uint16_t *hash=calloc(TRAFFIC_HASH_SIZE,sizeof *hash);
 unsigned count=0;int ok=0;
 if(!bank||!words||!hash)goto done;
 for(unsigned f=0;f<POT_TRAFFIC_FRAMES;f++){
  pot_montage_traffic_reference(canvas,2u*f);
  for(unsigned j=0;j<HD_BYTES;j++)if(canvas[j]>=64u)goto done;
  for(unsigned j=0;j<ROTO_WORDS;j++){
   uint32_t value=frame_words[j];unsigned slot=traffic_word_slot(value,words,hash);
   if(!hash[slot]){
    if(count==TRAFFIC_WORD_LIMIT)goto done;
    words[count].word=value;hash[slot]=(uint16_t)++count;
   }
   words[hash[slot]-1u].count++;
  }
 }
 qsort(words,count,sizeof *words,traffic_frequency);
 memset(hash,0,TRAFFIC_HASH_SIZE*sizeof *hash);
 uint32_t *head=(uint32_t *)(void *)bank;
 head[0]=POT_TRAFFIC_MAGIC;head[1]=POT_TRAFFIC_FRAMES;head[3]=count;
 for(unsigned j=0;j<count;j++){
  head[POT_TRAFFIC_HEADER_BYTES/4u+j]=words[j].word;
  hash[traffic_word_slot(words[j].word,words,hash)]=(uint16_t)(j+1u);
 }
 unsigned at=POT_TRAFFIC_HEADER_BYTES+4u*count;
 for(unsigned f=0;f<POT_TRAFFIC_FRAMES;f++){
  pot_montage_traffic_reference(canvas,2u*f);head[4u+f]=at;
  unsigned n=traffic_encode_picture(bank+at,POT_TRAFFIC_BANK_LIMIT-at,frame_words,words,hash);
  if(!n)goto done;
  at+=n;
 }
 head[4u+POT_TRAFFIC_FRAMES]=at;head[2]=at;
 for(unsigned f=POT_TRAFFIC_FRAMES;f;f--){
  memset(hd_shared_frame,0xa5,HD_BYTES);
  pot_montage_traffic_reference(canvas,2u*f-1u);
  if(!pot_traffic_unpack((uint8_t *)hd_shared_frame,head,at,f-1u)||
     memcmp(hd_shared_frame,canvas,HD_BYTES))goto done;
 }
 FILE *out=fopen(path,"wb");if(!out)goto done;
 int written=put(out,bank,at),closed=fclose(out);
 if(!written||closed){remove(path);goto done;}
 printf("Traffic TRF2: %u exact independent native pictures, %u dictionary words, %u bytes (limit %u)\n",
        POT_TRAFFIC_FRAMES,count,at,POT_TRAFFIC_BANK_LIMIT);
 ok=1;
done:
 free(hash);free(words);free(bank);
 if(!ok)fputs("Traffic source picture, decoder equivalence or cache budget failed\n",stderr);
 return ok;
}
int main(int argc,char **argv){
 const uint16_t endian=1u;
 if(argc!=5||*(const uint8_t *)(const void *)&endian!=1u){
  fputs("Usage: build_potheads_cache DANCE_OUTPUT CAMERA_OUTPUT MONTAGE_OUTPUT TRAFFIC_OUTPUT (little-endian host)\n",stderr);return 1;
 }
 if(!build_camera(argv[2],POT_CAMERA_FRAMES,POT_CAMERA_LIMIT,pot_camera_live,"CAM1")||
    !build_camera(argv[3],POT_MONTAGE_FRAMES,POT_MONTAGE_LIMIT,pot_montage_walk,"Montage CAM1")||
    !build_traffic(argv[4]))return 1;
 FILE *out=fopen(argv[1],"w+b");if(!out){perror(argv[1]);return 1;}
 pot_scene_fixed((uint8_t *)base_words);
 hd_rect((uint8_t *)base_words,0,135,HD_W,25,HD_INK);
 memcpy(prev_words,base_words,HD_BYTES);
 header[0]=ROTO_CLIP_MAGIC;header[1]=POT_CACHE_SAMPLES;
 header[2]=POT_CACHE_LAST;header[3]=SEEK_COUNT;
 unsigned at=sizeof header;
 if(SEEK_COUNT>ROTO_SEEK_MAX||!put(out,header,sizeof header))goto fail;
 for(unsigned i=0;i<POT_CACHE_SAMPLES;i++){
  unsigned t=i==POT_CACHE_SAMPLES-1u?POT_CACHE_LAST:i*2u;
  pot_film_live((uint8_t *)frame_words,t);
  for(unsigned j=0;j<HD_BYTES;j++)if(((const uint8_t *)frame_words)[j]>=64u)goto fail;
  header[5u+i]=at;
  if(!encode(out,prev_words,frame_words,&at))goto fail;
  memcpy(prev_words,frame_words,HD_BYTES);
 }
 header[5u+POT_CACHE_SAMPLES]=at;
 pot_film_live((uint8_t *)frame_words,POT_CACHE_TICKS+600u);
 if(memcmp(prev_words,frame_words,HD_BYTES))goto fail;
 for(unsigned i=0;i<SEEK_COUNT;i++){
  unsigned sample=anchors[i];
  if(!sample||sample>=POT_CACHE_SAMPLES||(i&&sample<=anchors[i-1u]))goto fail;
  pot_film_live((uint8_t *)frame_words,sample==POT_CACHE_SAMPLES-1u?POT_CACHE_LAST:sample*2u);
  header[6u+POT_CACHE_SAMPLES+2u*i]=sample;
  header[7u+POT_CACHE_SAMPLES+2u*i]=at;
  if(!encode(out,base_words,frame_words,&at))goto fail;
 }
 header[4]=at;
 if(fseek(out,0,SEEK_SET)||!put(out,header,sizeof header)||fflush(out))goto fail;
#ifdef DANNY_ROTO_HOST_TEST
 if(!verify_runtime(out,at))goto fail;
#endif
 if(fclose(out)){remove(argv[1]);return 1;}
 printf("ROT3: %u exact pictures, %zu seek records, %u bytes (limit %u), max packet %u, %u raw packets; raster and guard checks passed\n",
        POT_CACHE_SAMPLES,SEEK_COUNT,at,ROTO_CLIP_LIMIT,max_packet,raw_packets);
 return 0;
fail:
 fputs("ROT3 generation, raster/seek verification or 1.2 MiB scene budget failed\n",stderr);
 fclose(out);remove(argv[1]);return 1;
}
