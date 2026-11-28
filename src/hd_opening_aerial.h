#pragma once
/* Actual generated streets and relocated shop; no second framebuffer.
   The final local architectural shot matches the cached descent exactly. */
typedef struct {int x,y,scale,dx,dy,shop_x,shop_y;} PotAerial;
static unsigned pot_aerial_ease(unsigned n,unsigned d){
 if(n>=d)return 256u;
 unsigned t=n*256u/d;
 return (t*t*(768u-2u*t)+32768u)>>16;
}
static PotAerial pot_aerial_camera(unsigned tick){
 int x=21,y=11;story_world_place(&x,&y);
 int dx=story_world_facing(0u)==0u?1:-1;
 int dy=story_world_facing(1u)==1u?1:-1;
 int u=dx>0?x:STORY_CITY_W-1-x,v=dy>0?y:STORY_H-1-y;
 unsigned f=pot_aerial_ease(tick,CINE_OPEN_CITY_TICKS-1u);
 int arc=(int)(f*(256u-f)/512u);
 int cx=28*256+(u-28)*(int)f,cy=18*256+(v-18)*(int)f+arc*12;
 unsigned z=tick<96u?pot_aerial_ease(tick,96u):pot_aerial_ease(tick-96u,83u);
 int scale=tick<96u?5*256+7*(int)z:12*256+38*(int)z;
 return (PotAerial){cx,cy,scale,dx,dy,x,y};
}
static void pot_aerial_rect(uint8_t *p,int x,int y,int w,int h,unsigned ink){
 if(y<0){h+=y;y=0;}if(y+h>135)h=135-y;
 if(w>0&&h>0&&y<135)hd_rect(p,x,y,w,h,ink);
}
static unsigned pot_aerial_ground(char tile){
 return tile=='~'?HD_GLASS:tile=='T'||tile=='g'?HD_LEAF_DARK:
        tile=='#'||tile=='A'?HD_SHADOW:tile==','||tile=='='?HD_STONE:HD_ROAD;
}
static void pot_aerial_draw(uint8_t *p,unsigned tick){
 PotAerial a=pot_aerial_camera(tick);
 int vertical=a.scale*3/4;
 int left=120-((a.x+128)*a.scale>>16);
 int top=64-((a.y+128)*vertical>>16);
 hd_rect(p,0,0,HD_W,135,HD_ROAD_COOL);
 int lo=left<0?(-left*256/a.scale):0;
 int hi=(HD_W-left)*256/a.scale+1;
 if(lo<0)lo=0;
 if(hi>STORY_CITY_W)hi=STORY_CITY_W;
 /* Material runs paint the base ground; roof passes retain actual lots. */
 for(int v=0;v<STORY_H;v++){
  int y=top+(v*vertical>>8),b=top+((v+1)*vertical>>8);
  if(b<=0||y>=135)continue;
  int wy=a.dy>0?v:STORY_H-1-v;
  int run=lo;unsigned ink=0;
  for(int u=lo;u<=hi;u++){
   int wx=a.dx>0?u:STORY_CITY_W-1-u;
   unsigned next=u==hi?255u:pot_aerial_ground(story_tile(wx,wy));
   if(u==lo){ink=next;continue;}
   if(next!=ink){
    int x=left+(run*a.scale>>8),e=left+(u*a.scale>>8);
    pot_aerial_rect(p,x,y,e-x,b-y,ink);run=u;ink=next;
   }
  }
 }
 for(int v=0;v<STORY_H;v++){
  int y=top+(v*vertical>>8),b=top+((v+1)*vertical>>8),h=b-y;
  if(b<=0||y>=135)continue;
  int wy=a.dy>0?v:STORY_H-1-v;
  for(int u=lo;u<hi;u++){
   int x=left+(u*a.scale>>8),e=left+((u+1)*a.scale>>8),w=e-x;
   int wx=a.dx>0?u:STORY_CITY_W-1-u;
   char c=story_tile(wx,wy);
   if(c=='#'||c=='A'){
    unsigned shop=wx==a.shop_x&&wy==a.shop_y;
    unsigned roof=shop?HD_LEAF_DARK:c=='A'?HD_STONE:((wx+wy)&1)?HD_ROAD_COOL:HD_STONE_DARK;
    int edge=w>=10?2:1;
    pot_aerial_rect(p,x,y,w-edge,h-edge,roof);
    pot_aerial_rect(p,x,y,w-edge,1,shop?HD_GOLD:HD_MORTAR);
    if(w>=11&&h>=7){
     pot_aerial_rect(p,x+2,y+h/2,w-edge-3,1,shop?HD_COPPER:HD_ROAD);
     if(shop)pot_aerial_rect(p,x+2,b-3,w-4,2,HD_LEAF_LIT);
     else if(c=='A')pot_aerial_rect(p,x+w/2-1,y+2,3,3,HD_REFLECT);
    }
   }else if(c=='T'){
    pot_aerial_rect(p,x+w/4,y+h/4,w/2,h/2,HD_LEAF);
    if(w>=8&&h>=6)pot_aerial_rect(p,x+w/4,y+h/4,w/3,1,HD_LEAF_LIT);
   }else if(c=='~'&&w>=8&&((wx+wy)&1)==0)
    pot_aerial_rect(p,x+1,y+h/2,w/2,1,HD_REFLECT);
   else if(c=='.'&&w>=12&&((wx+wy)&1)==0)
    pot_aerial_rect(p,x+w/3,y+h/2,w/3,1,HD_MORTAR);
  }
 }
 hd_rect(p,0,135,HD_W,25,HD_INK);
}
static void pot_opening_approach(uint8_t *p,unsigned tick){
 if(tick<CINE_OPEN_CITY_TICKS){pot_aerial_draw(p,tick);return;}
 /* The close match cut preserves the target and gradually tightens the
    existing projection; no camera reset when the descent begins. */
 unsigned f=pot_aerial_ease(tick-CINE_OPEN_CITY_TICKS,
                            CINE_OPEN_FLYOVER_TICKS-CINE_OPEN_CITY_TICKS-1u);
 PotCamera c=pot_camera(0u);
 c.zoom=104+56*(int)f/256;
 pot_scene(p,&c,0u);pot_dancer(p,&c,0u);
 hd_rect(p,0,135,HD_W,25,HD_INK);
}
