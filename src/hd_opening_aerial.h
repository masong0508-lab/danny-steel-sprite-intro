#pragma once
/* Actual generated land, parks and buildings. Batched roof/ground runs
   remove the old per-tile grid; close shots add eaves only on real edges. */
typedef struct {int x,y,scale,dx,dy,shop_x,shop_y;} PotAerial;
static unsigned pot_aerial_ease(unsigned n,unsigned d){
 if(n>=d)return 256u;
 unsigned t=n*256u/d;
 return (t*t*(768u-2u*t)+32768u)>>16;
}
static PotAerial pot_aerial_camera(unsigned tick){
 int x=21,y=11;story_world_place(&x,&y);
 int dx=story_world_facing(0u)==0u?1:-1,dy=story_world_facing(1u)==1u?1:-1;
 int u=dx>0?x:STORY_CITY_W-1-x,v=dy>0?y:STORY_H-1-y;
 unsigned f=pot_aerial_ease(tick,CINE_OPEN_CITY_TICKS-1u);
 int arc=(int)(f*(256u-f)/512u);
 int cx=28*256+(u-28)*(int)f,cy=18*256+(v-18)*(int)f+arc*12;
 unsigned z=tick<96u?pot_aerial_ease(tick,96u):pot_aerial_ease(tick-96u,83u);
 int scale=tick<96u?6*256+6*(int)z:12*256+68*(int)z;
 return (PotAerial){cx,cy,scale,dx,dy,x,y};
}
static void pot_aerial_rect(uint8_t *p,int x,int y,int w,int h,unsigned ink){
 if(y<0){h+=y;y=0;}if(y+h>135)h=135-y;
 if(w>0&&h>0&&y<135)hd_rect(p,x,y,w,h,ink);
}
static int pot_aerial_roof(char c,int x,int y){
 return (c=='#'||c=='A')&&x>0&&x<STORY_CITY_W-1&&y>0&&y<STORY_H-1;
}
static unsigned pot_aerial_ground(char c,int x,int y){
 if(pot_aerial_roof(c,x,y))return c=='A'?HD_STONE:HD_ROAD_COOL;
 if(c=='~')return HD_GLASS;
 if(c=='T'||c=='g'||c=='#'||x>=STORY_CITY_W)return HD_LEAF_DARK;
 return c==','||c=='='?HD_STONE:HD_ROAD;
}
static void pot_aerial_draw(uint8_t *p,unsigned tick){
 PotAerial a=pot_aerial_camera(tick);
 int vertical=a.scale*7/8;
 unsigned near=pot_aerial_ease(tick>96u?tick-96u:0u,83u);
 int left=120-12*(int)near/256-((a.x+128)*a.scale>>16);
 int top=64-26*(int)near/256-((a.y+128)*vertical>>16);
 hd_rect(p,0,0,HD_W,135,HD_LEAF_DARK);
 int first=a.dx>0?0:STORY_CITY_W-STORY_W;
 int last=a.dx>0?STORY_W:STORY_CITY_W;
 int lo=left<0?(-left*256/a.scale):(-left*256/a.scale-1);
 int hi=(HD_W-left)*256/a.scale+1;
 if(lo<first)lo=first;
 if(hi>last)hi=last;
 /* Draw actual contiguous areas in one rectangle per material run.
    Distant buildings are silhouettes, not individually outlined tiles. */
 for(int v=0;v<STORY_H;v++){
  int y=top+(v*vertical>>8),b=top+((v+1)*vertical>>8);
  if(b<=0||y>=135||lo>=hi)continue;
  int wy=a.dy>0?v:STORY_H-1-v;
  int run=lo;unsigned ink=0;
  for(int u=lo;u<=hi;u++){
   int wx=a.dx>0?u:STORY_CITY_W-1-u;
   unsigned next=u==hi?255u:pot_aerial_ground(story_tile(wx,wy),wx,wy);
   if(u==lo){ink=next;continue;}
   if(next!=ink){
    int x=left+(run*a.scale>>8),e=left+(u*a.scale>>8);
    pot_aerial_rect(p,x,y,e-x,b-y,ink);run=u;ink=next;
   }
  }
 }
 /* Medium/near view: continuous roof ridge and real exposed edges,
    streetlights, tree crowns, water and the matching storefront fascia. */
 for(int v=0;v<STORY_H;v++){
  int y=top+(v*vertical>>8),b=top+((v+1)*vertical>>8),h=b-y;
  if(b<=0||y>=135)continue;
  int wy=a.dy>0?v:STORY_H-1-v;
  for(int u=lo;u<hi;u++){
   int x=left+(u*a.scale>>8),e=left+((u+1)*a.scale>>8),w=e-x;
   int wx=a.dx>0?u:STORY_CITY_W-1-u;
   char c=story_tile(wx,wy);
   if(pot_aerial_roof(c,wx,wy)){
    unsigned shop=wx==a.shop_x&&wy==a.shop_y;
    if(w>=9){
     if(!pot_aerial_roof(story_tile(wx,wy-a.dy),wx,wy-a.dy))
      pot_aerial_rect(p,x,y,w,1,HD_MORTAR);
     if(!pot_aerial_roof(story_tile(wx,wy+a.dy),wx,wy+a.dy))
      pot_aerial_rect(p,x,b-2,w,2,HD_SHADOW);
     if(!pot_aerial_roof(story_tile(wx+a.dx,wy),wx+a.dx,wy))
      pot_aerial_rect(p,e-1,y,1,h,HD_SHADOW);
     if(!pot_aerial_roof(story_tile(wx-a.dx,wy),wx-a.dx,wy))
      pot_aerial_rect(p,x,y,1,h,HD_STONE_DARK);
     if(shop){
      pot_aerial_rect(p,x+1,y+h/2,w-2,1,HD_MORTAR);
      pot_aerial_rect(p,x+1,b-3,w-2,2,HD_LEAF);
      pot_aerial_rect(p,x+w/3,y+h/4,w/5,h/6,HD_GLASS);
      pot_aerial_rect(p,x+w*3/4,y+h/4,w/10,h/7,HD_BRICK);
     }else if(c=='A'&&w>=15)pot_aerial_rect(p,x+w/3,y+h/4,w/4,h/3,HD_GLASS);
    }else if(shop)pot_aerial_rect(p,x,y,w,1,HD_LEAF_LIT);
   }else if(c=='T'){
    pot_aerial_rect(p,x+w/4,y+h/4,w/2,h/2,HD_LEAF);
    if(w>=8&&h>=6)pot_aerial_rect(p,x+w/4,y+h/4,w/3,1,HD_LEAF_LIT);
   }else if(c=='~'&&w>=8&&((wx+wy)&1)==0)
    pot_aerial_rect(p,x+1,y+h/2,w/2,1,HD_REFLECT);
   else if(c=='.'&&w>=15&&((wx+wy)&3)==0)
    pot_aerial_rect(p,x+w/3,y+h/2,w/3,1,HD_MORTAR);
  }
 }
 hd_rect(p,0,135,HD_W,25,HD_INK);
}
