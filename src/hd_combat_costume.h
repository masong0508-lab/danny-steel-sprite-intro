#pragma once
/* Local model-space panels follow the animated chest and head. The signed
   depths put the fabric on the visible face of the original solids.
   Draw the opponent's forearms after these panels. */
static void hd_combat_costume(uint8_t *p,Hd3Camera c,int x,int z,int chest,
                             int head_y,int bob,unsigned kind,int rear){
 int y=chest+bob;
 if(rear){
  /* Red work jacket: a folded collar and two separately cut shoulders.
     The diagonal bag strap passes over the back seam. */
  hd3_quad(p,c,(Hd3){x-19,y+2,z-13},(Hd3){x-6,y+8,z-11},
           (Hd3){x-2,y+4,z-14},(Hd3){x-11,y-1,z-15},HD_RED_SHADE);
  hd3_quad(p,c,(Hd3){x+2,y+4,z-14},(Hd3){x+6,y+8,z-11},
           (Hd3){x+19,y+2,z-13},(Hd3){x+11,y-1,z-15},HD_BRICK_LIT);
  hd3_line(p,c,(Hd3){x-13,y-8,z-15},(Hd3){x-4,y-12,z-15},HD_BRICK_DARK);
  hd3_quad(p,c,(Hd3){x-8,y-12,z-16},(Hd3){x-4,y-12,z-16},
           (Hd3){x-1,y-16,z-16},(Hd3){x-5,y-17,z-16},HD_PLASTER_LIT);
  hd3_line(p,c,(Hd3){x+6,50,z-18},(Hd3){x+18,48,z-18},HD_COPPER);
  hd3_line(p,c,(Hd3){x-9,head_y-8,z-11},(Hd3){x-3,head_y-10,z-13},HD_BARK);
  return;
 }
 /* Cloth neckline frames the opponent's face even during a wind-up. */
 unsigned stitch=kind==0u?HD_STONE_LIT:kind==1u?HD_GLASS_LIT:HD_LEAF;
 hd3_quad(p,c,(Hd3){x-16,y+3,z-13},(Hd3){x-6,y+9,z-11},
          (Hd3){x,y-1,z-16},(Hd3){x-7,y-5,z-15},stitch);
 hd3_line(p,c,(Hd3){x+6,y+7,z-13},(Hd3){x,y-2,z-16},HD_SHADOW);
 int face=z-15;
 if(kind==0u){
  /* Pale cheek planes and the pointed snout distinguish Ratio Rat. */
  hd3_quad(p,c,(Hd3){x-8,head_y-15,face},(Hd3){x+8,head_y-15,face},
           (Hd3){x+3,head_y-20,face-4},(Hd3){x-3,head_y-20,face-4},HD_PLASTER_LIT);
  hd3_line(p,c,(Hd3){x-2,head_y-16,face-5},(Hd3){x+2,head_y-16,face-5},HD_INK);
 }else if(kind==1u){
  hd3_quad(p,c,(Hd3){x-9,head_y-17,face},(Hd3){x-3,head_y-19,face-1},
           (Hd3){x+8,head_y-16,face},(Hd3){x+3,head_y-22,face},HD_BARK);
  hd3_line(p,c,(Hd3){x+6,y-8,z-15},(Hd3){x+17,y-6,z-12},HD_GLASS_LIT);
 }else{
  hd3_quad(p,c,(Hd3){x-12,head_y-7,face},(Hd3){x+12,head_y-7,face},
           (Hd3){x+9,head_y-10,face-2},(Hd3){x-9,head_y-11,face-2},HD_LEAF_DARK);
  hd3_line(p,c,(Hd3){x-7,y-6,z-16},(Hd3){x+11,y-12,z-13},HD_LEAF);
 }
}
