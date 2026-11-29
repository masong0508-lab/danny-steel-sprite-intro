#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "hd_canvas.h"
#include "hd_actor_acting.h"

typedef struct {
 uint8_t before[32],pixels[HD_BYTES],after[32];
} Picture;
static Picture first,second;
static void draw(Picture *f,int role,unsigned frame,int gaze,int facing,
                 int speaking,int x,int y){
 memset(f,0xa5,sizeof *f);
 memset(f->pixels,0,HD_BYTES);
 hd_actor_closeup_facing(f->pixels,x,y,role,frame,0,speaking,gaze,facing);
 for(unsigned i=0;i<32;i++)assert(f->before[i]==0xa5 && f->after[i]==0xa5);
 for(unsigned i=0;i<HD_BYTES;i++)assert(f->pixels[i]<64);
}
static unsigned shape_difference(int top,int bottom){
 unsigned changes=0;
 for(int y=top;y<bottom;y++)for(int x=0;x<HD_W;x++){
  unsigned i=(unsigned)(y*HD_W+x);
  changes+=(!first.pixels[i])!=(!second.pixels[i]);
 }
 return changes;
}
/* Follow an eight-connected skin path from cheek to cuff. */
static void check_hand(int facing,int emotion){
 const int origin=143-111;
 hd_actor_closeup_facing(first.pixels,120,143,1,0,emotion,0,0,facing);
 int tip=emotion==7?40:56,wrist=emotion==7?61:70;
 uint8_t above[35]={0};
 for(int y=tip;y<=wrist;y++){
  uint8_t row[35]={0};
  int reachable=0;
  for(int j=1;j<34;j++){
   int local_x=j-22;
   uint8_t ink=first.pixels[(origin+y)*HD_W+120+facing*local_x];
   int skin=ink==HD_SKIN||ink==HD_SKIN_LIT||ink==HD_BRICK_LIT;
   if(skin && (y==tip || above[j-1]||above[j]||above[j+1])){
    row[j]=1;
    reachable=1;
   }
  }
  assert(reachable);
  memcpy(above,row,sizeof row);
 }
 int connected=0;
 for(int j=1;j<34;j++)if(above[j]){
  int local_x=j-22;
  for(int dx=-1;dx<=1;dx++)
   connected|=first.pixels[(origin+wrist+1)*HD_W+120+facing*(local_x+dx)]==HD_STONE_LIT;
 }
 assert(connected);
}
int main(void){
 for(int role=1;role<=5;role++){
  unsigned frame=0;
  while(hd_acting_eye(frame,(unsigned)role)!=0 ||
        hd_acting_mouth(frame,(unsigned)role,1)!=2)frame++;
  draw(&first,role,frame,0,1,0,120,143);
  draw(&second,role,frame,0,-1,0,120,143);
  assert(shape_difference(40,85)>40);
  assert(shape_difference(99,125)>30);
  for(int facing=-1;facing<=1;facing+=2){
   draw(&first,role,frame,-2,facing,0,120,143);
   draw(&second,role,frame,2,facing,0,120,143);
   unsigned eyes=0;
   for(int i=0;i<HD_BYTES;i++)if(first.pixels[i]!=second.pixels[i]){
    assert(i/HD_W>=60 && i/HD_W<=81);
    assert(i%HD_W>=93 && i%HD_W<=147);
    eyes++;
   }
   assert(eyes>0);
   draw(&first,role,frame,2,facing,1,120,143);
   unsigned lips=0;
   for(int i=0;i<HD_BYTES;i++)if(first.pixels[i]!=second.pixels[i]){
    assert(i/HD_W>=80 && i/HD_W<=99);
    lips++;
   }
   assert(lips>0);
   draw(&first,role,frame,0,facing,0,0,62);
   draw(&second,role,frame,0,facing,0,239,207);
  }
  draw(&first,role,frame,-2,0,1,120,143);
  memset(second.pixels,0,HD_BYTES);
  hd_actor_closeup_directed(second.pixels,120,143,role,frame,0,1,-2);
  assert(!memcmp(first.pixels,second.pixels,HD_BYTES));
 }
 for(int facing=-1;facing<=1;facing+=2){
  memset(first.pixels,0,HD_BYTES);
  check_hand(facing,5);
  memset(first.pixels,0,HD_BYTES);
  check_hand(facing,7);
 }
 puts("five portrait silhouettes turn at head and shoulders; independent eyes, lips, hand contact, clipping and neutral API verified");
}
