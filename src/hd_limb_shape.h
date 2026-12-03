#pragma once
#include <stdint.h>
/* An exact dictionary of local transverse rings for recurring joint axes.
   Key fields cover signed (-127..127) differences and radii 1..31. */
typedef struct { int8_t x,y,z; } HdLimbOffset;
typedef struct { uint32_t key; HdLimbOffset offsets[16]; } HdLimbShape;
static inline uint32_t hd_limb_shape_key(int x,int y,int z,unsigned width){
 return (uint32_t)(x+128)|((uint32_t)(y+128)<<8)|((uint32_t)(z+128)<<16)|(width<<24);
}
enum { HD_LIMB_SLOTS=512 };
static inline unsigned hd_limb_slot(uint32_t key){
 return ((key^(key>>15))*0x9e3779b1u)>>(32-9);
}
