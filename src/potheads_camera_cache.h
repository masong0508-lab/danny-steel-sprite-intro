#pragma once
#include "hd_canvas.h"
#include "roto_codec.h"
/* CAM1: independently addressable exact 240x135 pictures, shared
   16-byte block dictionary. All storage is immutable cartridge ROM. */
#define POT_CAMERA_MAGIC 0x314d4143u
#define POT_CAMERA_TICKS (CINE_OPEN_DANCE_TICK-CINE_OPEN_CITY_TICKS)
#define POT_CAMERA_FRAMES (POT_CAMERA_TICKS/2u)
#define POT_CAMERA_BLOCKS (ROTO_PIXELS/16u)
#define POT_CAMERA_LIMIT 1048576u
typedef uint16_t PotCameraIndex __attribute__((may_alias));
typedef uint32_t PotCameraWord __attribute__((may_alias));
#if defined(__arm__)
#define POT_CAMERA_CODE __attribute__((target("arm"),long_call,noinline,unused))
#else
#define POT_CAMERA_CODE __attribute__((unused))
#endif
static POT_CAMERA_CODE int pot_camera_unpack(uint8_t *p,const uint32_t *clip,unsigned frame){
 if(!clip||((uintptr_t)p&3u)||frame>=POT_CAMERA_FRAMES)return 0;
 unsigned count=clip[2];
 if(clip[0]!=POT_CAMERA_MAGIC||clip[1]!=POT_CAMERA_FRAMES||!count||count>65535u||
    clip[3]!=16u+16u*count+2u*POT_CAMERA_FRAMES*POT_CAMERA_BLOCKS||
    clip[3]>POT_CAMERA_LIMIT)return 0;
 const PotCameraWord *dict=(const PotCameraWord *)(clip+4u);
 const PotCameraIndex *map=(const PotCameraIndex *)(dict+count*4u)+frame*POT_CAMERA_BLOCKS;
 PotCameraWord *out=(PotCameraWord *)(void *)p;
 for(unsigned i=0;i<POT_CAMERA_BLOCKS;i++){
  unsigned id=map[i];if(id>=count)return 0;
  const PotCameraWord *v=dict+id*4u;
  out[0]=v[0];out[1]=v[1];out[2]=v[2];out[3]=v[3];out+=4u;
 }
 hd_rect(p,0,135,HD_W,25,HD_INK);
 return 1;
}
