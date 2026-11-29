#include "interior_save.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(Story)==62,"Story ABI");
_Static_assert(offsetof(Story,relay_state)==27,"relay byte");
_Static_assert(offsetof(Story,day_frame)==46,"day clock ABI");
_Static_assert(offsetof(Story,interior_done)==58,"workshop ABI");

static void packed_fields(void){
 for(unsigned pre=0;pre<8;pre++)for(unsigned post=0;post<8;post++)for(unsigned scene=0;scene<3;scene++){
  Story s={0};s.cult_pre_wins=pre;s.cult_post_wins=post;s.scene=scene;
  assert(s.cult_pre_wins==pre&&s.cult_post_wins==post&&s.scene==scene);
  s.cult_pre_wins^=7;assert(s.cult_post_wins==post&&s.scene==scene);
  s.cult_post_wins^=7;assert(s.cult_pre_wins==(pre^7)&&s.scene==scene);
 }
}
static void reject(Story *s,const uint8_t *p){
 Story before=*s;assert(!interior_save_decode(s,p));assert(!memcmp(s,&before,sizeof before));
}
int main(void){
 packed_fields();
 for(unsigned slot=0;slot<2;slot++){
  Story s={0};s.slot=slot;s.interior_done=0x3a15;
  uint8_t ram[INTERIOR_EXT_OFFSET+2*INTERIOR_EXT_LEN+16],*p=ram+INTERIOR_EXT_OFFSET+slot*INTERIOR_EXT_LEN;
  memset(ram,0xda,sizeof ram);
  for(unsigned raw=0;raw<256;raw++){
   unsigned phase=raw&15;
   int valid=phase<=8 && !(raw&0xc0) && (!(raw&16)||phase>=4) && (!(raw&32)||phase>=5);
   s.relay_state=raw;interior_save_encode(&s,p);
   assert(p[2]==2 && p[3]==slot && p[4]==0x15 && p[5]==0x3a);
   assert(p[6]==(valid?raw:0));
   p[6]=raw;p[7]=interior_save_crc(p);
   Story restored={0};restored.slot=slot;restored.relay_state=0x37;restored.interior_done=3;
   if(!valid){reject(&restored,p);continue;}
   assert(interior_save_decode(&restored,p)&&restored.relay_state==raw&&restored.interior_done==0x3a15);
   restored.slot^=1;reject(&restored,p);restored.slot^=1;
   for(unsigned i=0;i<8;i++){p[i]^=1;reject(&restored,p);p[i]^=1;}
  }
  for(unsigned i=0;i<sizeof ram;i++)if(ram+i<p||ram+i>=p+8)assert(ram[i]==0xda);
  p[2]=1;p[6]=0x67;p[7]=interior_save_crc(p);
  assert(interior_save_decode(&s,p)&&s.interior_done==0x3a15&&!s.relay_state);
  p[6]=0x66;p[7]=interior_save_crc(p);reject(&s,p);
  p[2]=2;p[6]=0;p[5]|=0x40;p[7]=interior_save_crc(p);reject(&s,p);
 }
 puts("Story ABI, packed fields, both slots, v1 migration and all 256 relay bytes OK");
}
