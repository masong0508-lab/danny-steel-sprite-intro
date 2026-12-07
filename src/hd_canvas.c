#include "hd_canvas.h"
#include "hd_background_cache.h"
#include <string.h>
HdBackgroundCache hd_environment_cache __attribute__((section(".ewram"),aligned(4)));
uint32_t hd_shared_frame[HD_BYTES/4] __attribute__((section(".ewram"), aligned(4)));
#define RGB(r,g,b) ((uint16_t)((r)|((g)<<5)|((b)<<10)))
/* Blue-hour material ramps: quiet slate/brick midtones, warm practical
   lights, and distinct skin planes. These are the same 32 Mode-4 slots;
   original story colors 0..31 and every framebuffer remain unchanged. */
const uint16_t hd_extra_palette[32]={
 RGB(6,8,11),RGB(8,11,14),RGB(10,14,17),RGB(4,7,10),
 RGB(12,15,17),RGB(15,17,18),RGB(22,22,20),RGB(9,11,13),
 RGB(11,8,11),RGB(17,9,11),RGB(25,15,12),RGB(17,16,15),
 RGB(23,21,17),RGB(3,4,7),RGB(31,26,15),RGB(8,15,18),
 RGB(17,24,24),RGB(12,20,24),RGB(23,14,9),RGB(5,11,10),
 RGB(9,17,11),RGB(17,23,15),RGB(11,8,7),RGB(29,27,21),
 RGB(2,3,5),RGB(21,22,20),RGB(25,8,11),RGB(13,6,10),
 RGB(29,19,15),RGB(31,24,18),RGB(12,8,6),RGB(28,21,10)
};
#undef RGB
/* A drawn screen has no relation to 120x80 scaled text: these are true
   5x7 letterforms with a one-pixel stroke and native GBA kerning. */
static const uint8_t alphabet[36][7]={
 {14,17,17,31,17,17,17}, /* A */
 {30,17,17,30,17,17,30}, /* B */
 {15,16,16,16,16,16,15}, /* C */
 {30,17,17,17,17,17,30}, /* D */
 {31,16,16,30,16,16,31}, /* E */
 {31,16,16,30,16,16,16}, /* F */
 {15,16,16,23,17,17,15}, /* G */
 {17,17,17,31,17,17,17}, /* H */
 {31,4,4,4,4,4,31}, /* I */
 {7,2,2,2,18,18,12}, /* J */
 {17,18,20,24,20,18,17}, /* K */
 {16,16,16,16,16,16,31}, /* L */
 {17,27,21,21,17,17,17}, /* M */
 {17,25,21,19,17,17,17}, /* N */
 {14,17,17,17,17,17,14}, /* O */
 {30,17,17,30,16,16,16}, /* P */
 {14,17,17,17,21,18,13}, /* Q */
 {30,17,17,30,20,18,17}, /* R */
 {15,16,16,14,1,1,30}, /* S */
 {31,4,4,4,4,4,4}, /* T */
 {17,17,17,17,17,17,14}, /* U */
 {17,17,17,17,17,10,4}, /* V */
 {17,17,17,21,21,27,17}, /* W */
 {17,17,10,4,10,17,17}, /* X */
 {17,17,10,4,4,4,4}, /* Y */
 {31,1,2,4,8,16,31}, /* Z */
 {14,17,19,21,25,17,14}, /* 0 */
 {4,12,4,4,4,4,14}, /* 1 */
 {14,17,1,2,4,8,31}, /* 2 */
 {30,1,1,14,1,1,30}, /* 3 */
 {2,6,10,18,31,2,2}, /* 4 */
 {31,16,16,30,1,1,30}, /* 5 */
 {15,16,16,30,17,17,14}, /* 6 */
 {31,1,2,4,8,8,8}, /* 7 */
 {14,17,17,14,17,17,14}, /* 8 */
 {14,17,17,15,1,1,30} /* 9 */
};
static inline __attribute__((always_inline))
void canvas_pixel(uint8_t *p,int x,int y,unsigned c){
 if((unsigned)x<HD_W&&(unsigned)y<HD_H)p[y*HD_W+x]=(uint8_t)c;
}
void hd_pixel(uint8_t *p,int x,int y,unsigned c){
 canvas_pixel(p,x,y,c);
}
/* The shared page is EWRAM, not VRAM. Byte heads/tails are legal here.
   may_alias makes the aligned word stores valid over a uint8_t canvas;
   volatile word stores prevent GCC replacing this IWRAM loop with a
   ROM memset call. No DMA channel or interrupt state is touched. */
typedef uint32_t CanvasWord __attribute__((may_alias));
void hd_rect(uint8_t *p,int x,int y,int w,int h,unsigned c){
 int x2=x+w,y2=y+h;
 if(x<0)x=0;
 if(y<0)y=0;
 if(x2>HD_W)x2=HD_W;
 if(y2>HD_H)y2=HD_H;
 if(x>=x2||y>=y2)return;
 unsigned width=(unsigned)(x2-x),rows=(unsigned)(y2-y);
 uint8_t ink=(uint8_t)c,*row=p+y*HD_W+x;
 /* One-pixel strokes are common and need no alignment setup. */
 if(width<4u){
  for(unsigned yy=0;yy<rows;yy++,row+=HD_W){
   row[0]=ink;
   if(width>1u)row[1]=ink;
   if(width>2u)row[2]=ink;
  }
  return;
 }
 /* Consecutive full-width rows form one contiguous span. */
 if(width==HD_W){width*=rows;rows=1u;}
 unsigned head=(unsigned)(-(uintptr_t)row)&3u;
 unsigned words=(width-head)>>2,tail=(width-head)&3u;
 uint32_t fill=(uint32_t)ink*0x01010101u;
 for(unsigned yy=0;yy<rows;yy++,row+=HD_W){
  if(head){
   row[0]=ink;
   if(head>1u)row[1]=ink;
   if(head>2u)row[2]=ink;
  }
  volatile CanvasWord *out=(volatile CanvasWord *)(void *)(row+head);
  unsigned count=words;
  while(count>=4u){
   out[0]=fill;out[1]=fill;out[2]=fill;out[3]=fill;
   out+=4;count-=4u;
  }
  while(count--)*out++=fill;
  uint8_t *end=(uint8_t *)(void *)out;
  if(tail){
   end[0]=ink;
   if(tail>1u)end[1]=ink;
   if(tail>2u)end[2]=ink;
  }
 }
}
static int abs_i(int n){return n<0?-n:n;}
/* Exact long, shallow Bresenham runs. The tie bias matches the original
   strict comparison in either endpoint order. Two divisions per line,
   then add/subtract only for each row (or column). */
static HD_CANVAS_CODE __attribute__((noinline)) void hd_line_runs(
 uint8_t *p,int x,int y,int sx,int sy,int major,int minor,int vertical,unsigned ink){
 int threshold=major-((major-1)>>1);
 int q=major/minor,r=major-q*minor;
 int end=(threshold+minor-1)/minor,carry=end*minor-threshold,start=0;
 for(int row=0;row<=minor;row++){
  if(row==minor)end=major+1;
  int length=end-start;
  if(vertical)hd_rect(p,x+row*sx,y+(sy>0?start:1-end),1,length,ink);
  else hd_rect(p,x+(sx>0?start:1-end),y+row*sy,length,1,ink);
  start=end;
  if(row==minor)break;
  end+=q;carry-=r;
  if(carry<0){end++;carry+=minor;}
 }
}
void hd_line(uint8_t *p,int x,int y,int xx,int yy,unsigned c){
 /* City mortar, train rails and menu rules draw thousands of axis-aligned
    pixels. One clipped span preserves every Bresenham pixel but avoids
    repeatedly stepping and bounds-checking the same horizontal/vertical
    line. Arbitrary diagonals still use the original painter. */
 if((x<0&&xx<0)||(x>=HD_W&&xx>=HD_W)||
    (y<0&&yy<0)||(y>=HD_H&&yy>=HD_H))return;
 if(y==yy){
  hd_rect(p,x<xx?x:xx,y,abs_i(xx-x)+1,1,c);
  return;
 }
 if(x==xx){
  hd_rect(p,x,y<yy?y:yy,1,abs_i(yy-y)+1,c);
  return;
 }
 int dx=abs_i(xx-x),dy=abs_i(yy-y),sx=x<xx?1:-1,sy=y<yy?1:-1,err=dx-dy;
 if(dx>=16&&dy<=dx/4){hd_line_runs(p,x,y,sx,sy,dx,dy,0,c);return;}
 if(dy>=16&&dx<=dy/4){hd_line_runs(p,x,y,sx,sy,dy,dx,1,c);return;}
 for(;;){
  canvas_pixel(p,x,y,c);
  if(x==xx&&y==yy)break;
  int twice=2*err;
  if(twice>-dy){err-=dy;x+=sx;}
  if(twice<dx){err+=dx;y+=sy;}
 }
}
void hd_ellipse(uint8_t *p,int cx,int cy,int rx,int ry,unsigned c){
 if(rx<1||ry<1)return;
 if(cx+rx<0||cx-rx>=HD_W||cy+ry<0||cy-ry>=HD_H)return;
 /* Exactly the same integer ellipse as the original pixel painter.
    Its scanline radius grows monotonically toward the center, then
    shrinks. Carry it between rows: O(rx + ry) comparisons rather than
    searching from zero for each of the (2*ry+1) scanlines. */
 int rx2=rx*rx,ry2=ry*ry,width=0;
 int run_y=-ry,run_w=-1;
 for(int y=-ry;y<=ry;y++){
  int numerator=rx2*(ry2-y*y);
  if(y<=0){
   while((width+1)*(width+1)*ry2<=numerator)width++;
  }else{
   while(width*width*ry2>numerator)width--;
  }
  if(width==run_w)continue;
  if(run_w>=0)hd_rect(p,cx-run_w,cy+run_y,run_w*2+1,y-run_y,c);
  run_y=y;run_w=width;
 }
 hd_rect(p,cx-run_w,cy+run_y,run_w*2+1,ry-run_y+1,c);
}
int hd_text_width(const char *s,int scale,int track){
 int n=0;for(;s[n];n++){}
 return n?(n*(5*scale+track)-track):0;
}
void hd_text(uint8_t *p,int x,int y,const char *s,unsigned ink,int scale,int track){
 if(scale<1)scale=1;
 if(scale>2)scale=2;
 for(int ch=0;s[ch]&&ch<55;ch++){
  char c=s[ch];if(c>='a'&&c<='z')c=(char)(c-32);
  unsigned n=c>='A'&&c<='Z'?(unsigned)(c-'A'):c>='0'&&c<='9'?(unsigned)(26+c-'0'):36u;
  if(n<36u&&scale==1&&(unsigned)x<=HD_W-5u&&(unsigned)y<=HD_H-7u){
   /* Most combat HUD glyphs are fully on screen. Clip the whole glyph
      once, then write just its five native columns. */
   uint8_t *dst=p+y*HD_W+x;
   for(unsigned j=0;j<7u;j++){
    unsigned bits=alphabet[n][j];
    if(bits&16u)dst[0]=(uint8_t)ink;
    if(bits&8u)dst[1]=(uint8_t)ink;
    if(bits&4u)dst[2]=(uint8_t)ink;
    if(bits&2u)dst[3]=(uint8_t)ink;
    if(bits&1u)dst[4]=(uint8_t)ink;
    if(j<6u)dst+=HD_W;
   }
  }else if(n<36u){
   for(int j=0;j<7;j++)for(int i=0;i<5;i++)
    if(alphabet[n][j]&(16u>>i)){
     if(scale==1)canvas_pixel(p,x+i,y+j,ink);
     else hd_rect(p,x+i*scale,y+j*scale,scale,scale,ink);
    }
  }else if(c=='.')hd_rect(p,x+2*scale,y+6*scale,scale,scale,ink);
  else if(c==':'){hd_rect(p,x+2*scale,y+2*scale,scale,scale,ink);hd_rect(p,x+2*scale,y+5*scale,scale,scale,ink);}
  else if(c=='/'){for(int j=0;j<7;j++)hd_rect(p,x+(4-j*2/3)*scale,y+j*scale,scale,scale,ink);}
  else if(c=='-')hd_rect(p,x,y+3*scale,5*scale,scale,ink);
  else if(c=='!'){hd_rect(p,x+2*scale,y,scale,4*scale,ink);hd_pixel(p,x+2*scale,y+6*scale,ink);}
  else if(c=='?'){
   hd_rect(p,x+scale,y,3*scale,scale,ink);hd_rect(p,x+4*scale,y+scale,scale,2*scale,ink);
   hd_rect(p,x+2*scale,y+3*scale,2*scale,scale,ink);hd_rect(p,x+2*scale,y+6*scale,scale,scale,ink);
  }
  x+=5*scale+track;
 }
}
void hd_copy_120_to_240(uint8_t *out,const uint8_t *in){
 for(int y=0;y<80;y++){
  uint8_t *a=out+y*2*HD_W,*b=a+HD_W;
  const uint8_t *src=in+y*120;
  for(int x=0;x<120;x++){
   uint8_t c=src[x];a[x*2]=a[x*2+1]=b[x*2]=b[x*2+1]=c;
  }
 }
}

/* Backward traversal makes this safe with source and destination using the
   same 38,400-byte EWRAM allocation. The source 9,600 pixels occupy its
   beginning; already-read pixels are overwritten, never pending pixels. */
void hd_upscale_inplace(uint8_t *p){
 for(int y=79;y>=0;y--)for(int x=119;x>=0;x--){
  uint8_t ink=p[y*120+x];
  int i=(y*2)*HD_W+x*2;
  p[i]=ink;p[i+1]=ink;p[i+HD_W]=ink;p[i+HD_W+1]=ink;
 }
}

