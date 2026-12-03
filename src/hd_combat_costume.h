#pragma once
/* Facing, profile and back details are world-space forms. The same model
   reads from both the ring camera and the oblique street camera. */
static void hd_combat_costume(uint8_t *p,Hd3Camera c,Hd3 hip,Hd3 chest,Hd3 head,unsigned kind,int rear){
 int dir=rear?1:-1,x=chest.x,y=chest.y,z=chest.z;
 if(rear){
  /* Short red work jacket, an ochre collar and the well-worn satchel. */
  hd3_quad(p,c,(Hd3){x-19,y+1,z-13},(Hd3){x-6,y+8,z-11},
           (Hd3){x-2,y+4,z-14},(Hd3){x-12,y-3,z-15},HD_RED_SHADE);
  hd3_quad(p,c,(Hd3){x+3,y+4,z-14},(Hd3){x+7,y+9,z-11},
           (Hd3){x+20,y+1,z-13},(Hd3){x+12,y-4,z-15},HD_BRICK_LIT);
  /* Broad strap crosses the visible side of the jacket into the bag. */
  hd3_quad(p,c,(Hd3){x+20,y+2,z+3},(Hd3){x+20,y-1,z+8},
           (Hd3){hip.x+15,hip.y+2,hip.z-10},(Hd3){hip.x+15,hip.y+5,hip.z-15},HD_COPPER);
  hd3_quad(p,c,(Hd3){x+20,y-4,z-7},(Hd3){x+21,y-4,z+7},
           (Hd3){hip.x+17,hip.y+9,hip.z+8},(Hd3){hip.x+17,hip.y+10,hip.z+1},HD_RED);
  hd3_line(p,c,(Hd3){x+21,y-12,z+5},(Hd3){x+21,y-15,z+1},HD_BRICK_LIT);
  hd3_quad(p,c,(Hd3){x-16,y-2,z-15},(Hd3){x-13,y-4,z-16},
           (Hd3){hip.x+13,hip.y+5,hip.z-14},(Hd3){hip.x+10,hip.y+8,hip.z-15},HD_BARK);
  Hd3 bag={hip.x+15,hip.y+1,hip.z-7};
  hd3_solid(p,c,(Hd3){bag.x,bag.y-7,bag.z},(Hd3){bag.x,bag.y+6,bag.z},
            8,10,9,11,HD_BARK,HD_SHADOW,HD_COPPER);
  hd3_line(p,c,(Hd3){bag.x+9,bag.y+3,bag.z-8},(Hd3){bag.x+9,bag.y+3,bag.z+8},HD_LAMP);
 }else if(kind==1u){
  /* A broad cap visor, square shoulders and two brass epaulettes. */
  hd3_solid(p,c,(Hd3){head.x,head.y-6,head.z},(Hd3){head.x,head.y+5,head.z+2},
            16,13,14,12,HD_ROAD_COOL,HD_INK,HD_GLASS_LIT);
  hd3_solid(p,c,(Hd3){head.x,head.y-6,head.z-9},(Hd3){head.x,head.y-3,head.z-10},
            16,12,17,12,HD_INK,HD_INK,HD_ROAD_LIGHT);
  for(int side=-1;side<=1;side+=2){
   hd3_solid(p,c,(Hd3){x+side*23,y-2,z},(Hd3){x+side*22,y+3,z},
             8,11,7,10,HD_GLASS,HD_ROAD_COOL,HD_GOLD);
  }
  hd3_quad(p,c,(Hd3){x-8,y-8,z-15},(Hd3){x,y-8,z-15},
           (Hd3){x-2,y-15,z-16},(Hd3){x-6,y-16,z-16},HD_GOLD);
 }else if(kind==2u){
  /* Cowl sits high around the face. The long coat parts over the knees. */
  hd3_solid(p,c,(Hd3){head.x,head.y-9,head.z+2},(Hd3){head.x,head.y+12,head.z+4},
            15,13,7,7,HD_LEAF_DARK,HD_SHADOW,HD_LEAF);
  hd3_solid(p,c,(Hd3){x,y+4,z+4},(Hd3){x,y+15,z+5},
            17,12,13,10,HD_LEAF_DARK,HD_SHADOW,HD_LEAF);
  hd3_quad(p,c,(Hd3){x+4,y+5,z-12},(Hd3){x+15,y+2,z-10},
           (Hd3){hip.x+7,hip.y-8,hip.z-14},(Hd3){hip.x-1,hip.y-5,hip.z-13},HD_LEAF);
 }else if(kind==0u){
  /* Two slanted ears stand clear of the skull, with warm inner planes. */
  for(int side=-1;side<=1;side+=2){
   Hd3 lo={head.x+side*9,head.y-5,head.z+4},tip={head.x+side*17,head.y+15,head.z+6};
   hd3_solid(p,c,lo,tip,8,6,4,4,HD_STONE,HD_STONE_DARK,HD_STONE_LIT);
   hd3_line(p,c,(Hd3){lo.x+side*2,lo.y+6,lo.z-4},(Hd3){tip.x,tip.y-3,tip.z-4},HD_COPPER);
  }
  hd3_solid(p,c,(Hd3){head.x,head.y-19,head.z-15},(Hd3){head.x,head.y-12,head.z-12},
            5,9,9,10,HD_PLASTER_LIT,HD_STONE,HD_PAPER);
  hd3_line(p,c,(Hd3){head.x-3,head.y-16,head.z-25},(Hd3){head.x+3,head.y-16,head.z-25},HD_INK);
 }else{
  hd3_solid(p,c,(Hd3){head.x,head.y-8,head.z},(Hd3){head.x,head.y-5,head.z},
            14,13,14,13,HD_PLASTER_LIT,HD_STONE,HD_PAPER);
  hd3_quad(p,c,(Hd3){x-15,y+1,z-13},(Hd3){x-9,y+6,z-11},
           (Hd3){x+2,y-9,z-16},(Hd3){x-2,y-14,z-14},HD_LEAF);
 }
 /* The broad face of a bevelled prism is in shade from this side.
    Model the forehead and cheek separately, with a temple, ear and jaw
    break, so both profile and three-quarter cameras keep a visible face. */
 int near_side=hd3_view(c,(Hd3){head.x+10,head.y,head.z}).z<
               hd3_view(c,(Hd3){head.x-10,head.y,head.z}).z?1:-1;
 int wall=head.x+near_side*(rear||kind==0u?13:kind==1u?15:kind==2u?12:14);
 int hy=head.y,hz=head.z;
 hd3_quad(p,c,(Hd3){wall,hy-8,hz-dir*2},(Hd3){wall-near_side*2,hy-8,hz+dir*10},
          (Hd3){wall-near_side*3,hy-20,hz+dir*9},(Hd3){wall-near_side*2,hy-22,hz},HD_SKIN);
 hd3_quad(p,c,(Hd3){wall,hy-15,hz+dir*5},(Hd3){wall-near_side,hy-14,hz+dir*10},
          (Hd3){wall-near_side*3,hy-20,hz+dir*9},(Hd3){wall-near_side*3,hy-20,hz+dir*3},HD_SKIN_LIT);
 hd3_quad(p,c,(Hd3){wall+near_side,hy-11,hz-dir*5},(Hd3){wall+near_side,hy-11,hz-dir},
          (Hd3){wall,hy-17,hz-dir},(Hd3){wall,hy-16,hz-dir*5},HD_COPPER);
 hd3_line(p,c,(Hd3){wall+near_side*2,hy-12,hz-dir*4},(Hd3){wall+near_side*2,hy-14,hz-dir},HD_SKIN_LIT);
 /* The brow stops above the eye, with bare cheek between eye and ear. */
 for(int side=-1;side<=1;side+=2){
  int hx=head.x,hy=head.y,hz=head.z;
  hd3_line(p,c,(Hd3){hx+side*4,hy-11,hz+dir*13},(Hd3){hx+side*10,hy-12,hz+dir*11},HD_INK);
  if(side==near_side){
   hd3_line(p,c,(Hd3){wall,hy-10,hz+dir*4},(Hd3){wall,hy-11,hz+dir*10},HD_HAIR);
   hd3_line(p,c,(Hd3){wall,hy-13,hz+dir*7},(Hd3){wall,hy-13,hz+dir*9},HD_INK);
  }
 }
 if(rear||kind!=0u){
  hd3_solid(p,c,(Hd3){head.x,head.y-18,head.z+dir*12},(Hd3){head.x,head.y-13,head.z+dir*13},
            3,4,3,4,HD_SKIN,HD_COPPER,HD_SKIN_LIT);
 }
 if(rear){
  hd3_solid(p,c,(Hd3){head.x,head.y-14,head.z-5},(Hd3){head.x,head.y-5,head.z-3},
            11,7,13,9,HD_HAIR,HD_INK,HD_BARK);
 }
}
