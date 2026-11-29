#include "potheads_camera_cache.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BANK_BYTES=16u+16u+2u*POT_CAMERA_BLOCKS };
static struct {uint32_t before;uint8_t pixels[HD_BYTES];uint32_t after;} canvas;

static int decode(const void *bank,unsigned bytes,unsigned frame,unsigned frames){
 int ok=pot_picture_unpack(canvas.pixels,bank,bytes,frame,frames,POT_CAMERA_LIMIT);
 assert(canvas.before==0xa5a5a5a5u&&canvas.after==0xa5a5a5a5u);
 return ok;
}
int main(void){
 uint32_t *bank=calloc(1,BANK_BYTES);
 assert(bank);
 bank[0]=POT_CAMERA_MAGIC;
 bank[1]=1u;
 bank[2]=1u;
 bank[3]=BANK_BYTES;
 memset(bank+4,5,16u);
 memset(&canvas,0xa5,sizeof canvas);
 assert(decode(bank,BANK_BYTES,0u,1u));
 for(unsigned i=0;i<ROTO_PIXELS;i++)assert(canvas.pixels[i]==5u);
 for(unsigned i=ROTO_PIXELS;i<HD_BYTES;i++)assert(canvas.pixels[i]==HD_INK);

 /* A valid bank followed by unrelated ROM must respect its linked end. */
 assert(!decode(bank,BANK_BYTES-1u,0u,1u));
 /* Separately allocated prefixes let address sanitizers guard the reads. */
 const unsigned lengths[]={1u,15u,16u,31u,BANK_BYTES-1u};
 for(unsigned i=0;i<sizeof lengths/sizeof lengths[0];i++){
  void *prefix=malloc(lengths[i]);
  assert(prefix);
  memcpy(prefix,bank,lengths[i]);
  assert(!decode(prefix,lengths[i],0u,1u));
  free(prefix);
 }
 assert(!decode(NULL,0u,0u,1u));
 assert(!decode((uint8_t *)bank+1u,BANK_BYTES-1u,0u,1u));
 assert(!pot_picture_unpack(NULL,bank,BANK_BYTES,0u,1u,POT_CAMERA_LIMIT));
 assert(!pot_picture_unpack(canvas.pixels+1u,bank,BANK_BYTES,0u,1u,POT_CAMERA_LIMIT));
 assert(!pot_picture_unpack(canvas.pixels,bank,BANK_BYTES,0u,1u,BANK_BYTES-1u));
 assert(!decode(bank,BANK_BYTES,1u,1u));

 bank[3]=BANK_BYTES+2u;
 assert(!decode(bank,BANK_BYTES,0u,1u));
 bank[3]=BANK_BYTES-2u;
 assert(!decode(bank,BANK_BYTES,0u,1u));
 bank[3]=BANK_BYTES;
 bank[2]=2u;
 assert(!decode(bank,BANK_BYTES,0u,1u));
 bank[2]=1u;
 bank[1]=0x80000001u; /* This map size wraps to one frame in 32 bits. */
 assert(!decode(bank,BANK_BYTES,0u,bank[1]));
 bank[1]=1u;

 /* An invalid final block must report failure even after valid blocks. */
 uint16_t bad_id=1u;
 memcpy((uint8_t *)bank+BANK_BYTES-sizeof bad_id,&bad_id,sizeof bad_id);
 assert(!decode(bank,BANK_BYTES,0u,1u));
 free(bank);
 puts("CAM1: one-frame decode, linked extents, malformed maps and canvas guards passed");
 return 0;
}
