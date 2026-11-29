/* Three-quarter character drawing. Cross sections are native pixels, measured
   from the crown. Eye motion stays screen-relative when the body is mirrored. */
typedef struct {uint8_t *pixels;int x,y,side;} PortraitView;
typedef struct {int8_t y,left,right;} PortraitSection;
static void portrait_mass(const PortraitView *v,unsigned ink,
                          const PortraitSection *rows,unsigned count){
 for(unsigned i=1;i<count;i++){
  PortraitSection a=rows[i-1],b=rows[i];
  int left=v->side>0?a.left:-a.right,right=v->side>0?a.right:-a.left;
  int end_left=v->side>0?b.left:-b.right,end_right=v->side>0?b.right:-b.left;
  plane(v->pixels,v->x,v->y+a.y,left,right,end_left,end_right,b.y-a.y+1,ink);
 }
}
#define MASS(color,...) do { \
 static const PortraitSection outline[]={__VA_ARGS__}; \
 portrait_mass(v,(color),outline,sizeof outline/sizeof *outline); \
} while(0)
static void portrait_line(const PortraitView *v,int x,int y,int xx,int yy,unsigned c){
 hd_line(v->pixels,v->x+v->side*x,v->y+y,v->x+v->side*xx,v->y+yy,c);
}
static void portrait_eye(const PortraitView *v,int x,int y,int far,int blink,int gaze){
 int width=far?4:8;
 int center=x+(far?2:4);
 portrait_line(v,x,y+1,x+2,y,HD_BARK);
 portrait_line(v,x+2,y,x+width-1,y-(far?0:1),HD_BARK);
 if(blink==2)return;
 portrait_line(v,x+1,y+1,x+width-1,y+1,far?HD_SKIN:HD_PAPER);
 int shift=(gaze>0)-(gaze<0);
 int pupil=center+v->side*shift;
 portrait_line(v,pupil,y,pupil,y+1,HD_INK);
 if(!blink&&!far){
  portrait_line(v,pupil+1,y,pupil+1,y+1,HD_BARK);
  portrait_line(v,x+2,y+3,x+5,y+3,HD_BRICK_LIT);
 }
}
static void portrait_costume(const PortraitView *v,int role,int emotion){
 unsigned cloth=role==1?HD_RED:role==2?HD_GLASS:role==3?HD_STONE_LIT:
                role==4?HD_LEAF_DARK:HD_PLASTER_LIT;
 unsigned dark=role==1?HD_RED_SHADE:role==2?HD_ROAD:role==3?HD_STONE_DARK:
               role==4?HD_SHADOW:HD_STONE;
 unsigned lit=role==1?HD_BRICK_LIT:role==2?HD_REFLECT:role==3?HD_PLASTER_LIT:
              role==4?HD_LEAF:HD_PAPER;
 /* Near sleeve breaks outward at the elbow as the far shoulder falls away. */
 if(role==5){
  MASS(dark,{62,-12,9},{67,-26,20},{71,-38,28},{76,-42,33},
            {94,-45,34},{109,-43,32},{127,-39,30});
 }else if(role==2){
  MASS(dark,{62,-10,6},{68,-22,17},{74,-34,23},{83,-39,25},
            {101,-41,28},{127,-37,29});
 }else MASS(dark,{60,-11,7},{67,-24,17},{72,-35,24},{79,-40,28},
           {96,-44,29},{111,-42,27},{124,-38,28},{127,-38,28});
 MASS(cloth,{62,-11,5},{69,-23,15},{73,-33,20},{82,-31,23},
            {97,-29,21},{112,-29,20},{127,-29,21});
 MASS(lit,{67,-23,-20},{72,-34,-22},{78,-37,-30},{84,-39,-36});
 MASS(dark,{79,-26,-24},{88,-29,-23},{103,-33,-27},{110,-35,-32});
 MASS(cloth,{74,-32,-29},{81,-39,-27},{96,-43,-29},
            {105,-41,-29},{110,-41,-31});
 MASS(dark,{85,-35,-34},{94,-41,-37},{97,-39,-36});
 MASS(lit,{68,10,12},{73,13,17},{85,15,16});
 MASS(HD_BRICK_LIT,{48,-11,3},{57,-12,9},{65,-11,12},{73,-2,11},{76,4,9});
 MASS(HD_SKIN,{54,-4,2},{59,-8,9},{66,-8,12},{71,-2,10},{74,4,8});
 MASS(HD_BARK,{56,-9,-2},{60,-9,8},{65,-2,10},{68,3,8});
 if(role==1){
  MASS(HD_RED_SHADE,{65,-16,-11},{68,-21,-13},{73,-18,-5},{77,-12,-3},{80,-8,-7});
  MASS(HD_INK,{67,13,14},{71,10,14},{77,3,9},{82,-2,3});
  if(v->side>0){
   MASS(HD_BARK,{68,18,21},{73,14,19},{94,-3,3},{118,-22,-14},{127,-29,-21});
   portrait_line(v,20,70,-23,125,HD_COPPER);
  }else{
   MASS(HD_BARK,{68,-21,-17},{73,-23,-17},{94,-7,-1},{118,12,20},{127,18,24});
   portrait_line(v,-21,71,20,125,HD_COPPER);
  }
  portrait_line(v,-15,67,-18,74,HD_INK);
  portrait_line(v,-18,74,-13,82,HD_INK);
  MASS(HD_INK,{74,-15,-10},{77,-18,-8},{84,-17,-8},{87,-14,-9});
  MASS(HD_ROAD,{76,-15,-12},{78,-16,-10},{83,-14,-10},{85,-12,-11});
  MASS(HD_INK,{72,9,13},{75,7,15},{81,7,13},{83,9,11});
  portrait_line(v,12,74,13,78,HD_ROAD_COOL);
  /* Work sunglasses hook onto the breast pocket, below the headphones. */
  portrait_line(v,14,85,19,91,HD_BARK);
  portrait_line(v,14,91,23,90,HD_INK);
  MASS(HD_SHADOW,{91,14,18},{93,15,19},{95,17,18});
  MASS(HD_SHADOW,{91,20,23},{93,20,24},{94,22,23});
  portrait_line(v,15,92,17,91,HD_ROAD_COOL);
  if(v->side>0){
   MASS(HD_BARK,{110,-20,-7},{113,-25,-4},{126,-24,-6});
   MASS(HD_COPPER,{112,-22,-9},{115,-24,-6},{117,-22,-8});
  }else{
   MASS(HD_BARK,{110,9,20},{113,6,25},{126,7,25});
   MASS(HD_COPPER,{112,10,22},{115,7,23},{117,9,22});
  }
 }else if(role==2){
  MASS(HD_ROAD,{63,-11,-5},{66,-16,10},{71,-19,14},{77,-12,12},{82,-6,7},{91,0,5});
  MASS(HD_REFLECT,{66,-9,3},{69,-15,12},{73,-8,10},{75,-2,6});
  MASS(HD_GLASS,{68,-12,-7},{72,-9,10},{76,-4,8},{81,0,5});
  MASS(HD_ROAD_COOL,{71,-12,-11},{74,-9,0},{76,-5,3},{78,0,3});
  MASS(HD_GLASS,{77,-2,2},{80,-2,2},{87,-8,-3},{92,-11,-6},{93,-9,-7});
  portrait_line(v,-11,70,-4,74,HD_GLASS_LIT);
  portrait_line(v,9,74,4,80,HD_ROAD_COOL);
  portrait_line(v,1,81,4,88,HD_GOLD);
  portrait_line(v,4,88,8,80,HD_COPPER);
 }else if(role==5 || role==3){
  MASS(role==5?HD_GLASS:HD_PAPER,{66,-9,10},{73,-8,14},{86,2,11},{100,7,8});
  if(role==3)MASS(HD_BARK,{72,0,7},{76,3,6},{89,3,8},{98,6,8});
  MASS(HD_PAPER,{65,-14,-10},{70,-21,-8},{78,-10,-4},{80,-14,-5},{95,-1,4});
  MASS(HD_STONE_LIT,{68,12,14},{74,12,20},{79,11,16},{82,11,17},{94,8,9});
  if(role==5){
   portrait_line(v,-12,70,-16,81,HD_BRICK_DARK);
   portrait_line(v,-16,81,-11,88,HD_BRICK_DARK);
   portrait_line(v,-11,88,-4,89,HD_BRICK_DARK);
   portrait_line(v,13,73,11,87,HD_BRICK_DARK);
   portrait_line(v,11,87,-3,91,HD_BRICK_DARK);
   hd_ellipse(v->pixels,v->x-4*v->side,v->y+91,3,3,HD_ROAD);
   hd_ellipse(v->pixels,v->x-4*v->side,v->y+91,2,2,HD_STONE_LIT);
  }
  MASS(HD_PAPER,{89,14,21},{96,14,20});
  portrait_line(v,17,90,17,92,HD_COPPER);
 }else{
  MASS(HD_SHADOW,{65,-15,-9},{70,-22,13},{77,-12,14},{83,-4,8});
  portrait_line(v,-12,75,-14,90,HD_PLASTER);
 }
 if(emotion!=5 && emotion!=7){
  MASS(HD_STONE_LIT,{107,-41,-30},{111,-40,-31});
  MASS(HD_SKIN,{112,-40,-31},{116,-39,-30},{120,-37,-32});
  portrait_line(v,-38,113,-37,117,HD_SKIN_LIT);
  MASS(HD_STONE_LIT,{106,22,29},{110,22,28});
  MASS(HD_SKIN,{111,22,28},{116,22,28},{119,24,27});
 }
}
static void portrait_head(const PortraitView *v,int role,int emotion,
                          int blink,int mouth,int gaze){
 /* Forward contour follows temple, brow, nose, upper lip and chin. */
 if(role==2){
  MASS(HD_BARK,{7,-5,4},{10,-15,12},{18,-22,19},{30,-24,20},
               {42,-24,14},{55,-22,7},{64,-24,0},{72,-22,-9},{78,-18,-15});
  MASS(HD_BRICK_DARK,{13,-12,-5},{20,-20,-10},{31,-23,-13},
                     {46,-22,-14},{59,-20,-14},{69,-22,-16});
 }else if(role==4){
  MASS(HD_SHADOW,{4,-5,6},{12,-17,16},{23,-24,21},{39,-26,20},
                 {54,-25,17},{65,-23,10},{73,-18,-3});
  MASS(HD_LEAF_DARK,{8,-4,4},{14,-15,14},{22,-19,17},{44,-23,12},
                    {61,-21,6},{69,-17,-3});
 }
 if(role==1){
  MASS(HD_BRICK_LIT,{10,-7,7},{16,-17,15},{25,-19,20},{32,-18,20},
                    {37,-17,18},{42,-17,21},{44,-16,22},{46,-16,20},{47,-15,18},
                    {53,-12,18},{59,-7,16},{64,1,12},{65,5,10});
 }else if(role==2){
  MASS(HD_BRICK_LIT,{12,-5,6},{18,-13,15},{26,-15,19},{33,-14,19},
                    {38,-14,17},{42,-14,19},{44,-14,20},{45,-14,19},{46,-13,17},
                    {51,-10,18},{56,-5,14},{60,3,12},{61,7,10});
 }else{
  MASS(HD_BRICK_LIT,{11,-8,6},{16,-16,15},{24,-18,18},{30,-18,20},
                    {36,-17,19},{38,-16,18},{43,-16,22},{45,-14,23},{46,-14,21},
                    {48,-13,18},{53,-11,20},{57,-9,18},{61,-3,16},{63,5,13});
 }
 MASS(HD_SKIN,{15,-5,7},{21,-11,16},{27,-12,18},{32,-10,17},
              {36,-10,14},{43,-11,12},{49,-8,14},{55,-4,13},{58,5,11});
 MASS(HD_SKIN_LIT,{20,-1,9},{23,-6,15},{28,-5,17},{30,-3,15},{32,2,9});
 MASS(HD_BRICK_LIT,{31,-4,2},{33,-8,9},{36,-6,8},{39,-2,6});
 if(role==5){
  MASS(HD_SKIN_LIT,{39,-4,0},{41,-9,6},{43,-10,5},{45,-7,0});
  MASS(HD_BRICK_LIT,{45,-8,-7},{48,-6,1},{50,-1,2});
 }else if(role==2){
  MASS(HD_SKIN_LIT,{40,-2,3},{42,-8,8},{45,-9,6},{48,-5,2},{49,-2,0});
 }else MASS(HD_SKIN_LIT,{40,-2,2},{42,-8,8},{45,-10,8},{48,-7,3},{49,-3,0});
 MASS(HD_SKIN,{32,11,15},{38,11,14},{42,11,17},{45,10,20},{46,13,17});
 if(role==2){
  MASS(HD_SKIN_LIT,{38,12,13},{42,13,15},{44,14,17});
 }else MASS(HD_SKIN_LIT,{35,12,13},{40,13,15},{44,14,19},{45,15,18});
 portrait_line(v,13,47,16,46,HD_BARK);
 portrait_line(v,16,46,19,46,HD_BRICK_LIT);
 MASS(HD_BRICK_LIT,{34,-16,-13},{36,-19,-12},{40,-18,-12},{45,-14,-11},{46,-12,-11});
 portrait_line(v,-17,36,-14,36,HD_SKIN);
 portrait_line(v,-16,38,-13,39,HD_BARK);
 portrait_line(v,-13,39,-14,42,HD_BARK);
 if(role==1){
  MASS(HD_HAIR,{1,-7,1},{3,-14,9},{6,-17,15},{8,-15,18},
               {12,-20,19},{15,-22,17},{18,-23,10},{22,-23,1},
               {26,-22,-7},{31,-20,-10},{35,-17,-12},{39,-15,-12});
  MASS(HD_BRICK_DARK,{4,-7,0},{6,-15,7},{8,-12,10},{9,-7,4});
  MASS(HD_BARK,{10,-5,13},{13,-12,13},{16,-16,5},{18,-18,-2},{20,-17,-8});
  portrait_line(v,-11,8,-4,6,HD_BRICK);
  portrait_line(v,-18,18,-11,14,HD_BRICK);
  MASS(HD_HAIR,{34,-15,-12},{41,-14,-11},{45,-13,-9},{48,-13,-4},
               {52,-12,3},{54,-12,15},{58,-9,17},{62,-4,15},{65,3,12},{66,6,10});
  MASS(HD_BARK,{47,-10,-8},{51,-9,-3},{55,-6,3},{58,-4,14},
               {61,0,13},{63,4,11});
  MASS(HD_BRICK,{56,4,8},{58,2,14},{61,5,12});
  MASS(HD_HAIR,{49,10,13},{50,7,16},{52,4,17},{53,4,13});
 }else if(role==2){
  MASS(HD_HAIR,{9,-7,5},{12,-15,12},{15,-18,14},{18,-19,12},
               {22,-20,6},{26,-20,0},{29,-19,-7},{33,-18,-12});
  MASS(HD_BARK,{12,-6,3},{14,-11,10},{17,-15,8},{20,-16,2},{23,-17,-4});
  portrait_line(v,-14,21,-4,15,HD_BRICK);
  MASS(HD_HAIR,{30,-16,-12},{34,-17,-11},{41,-16,-13},{49,-14,-11},
               {57,-15,-9},{65,-18,-12},{70,-18,-16});
  portrait_line(v,-13,43,-12,45,HD_GOLD);
  MASS(HD_SKIN_LIT,{53,2,5},{56,4,12},{58,7,10});
 }else if(role==5 || role==3){
  unsigned crown=role==3?HD_STONE_DARK:HD_ROAD_COOL;
  MASS(crown,{8,-8,2},{10,-14,9},{14,-19,14},{18,-20,15},
             {21,-20,8},{23,-20,1},{27,-20,-9},{33,-18,-12},{36,-17,-15});
  if(role==5){
   MASS(HD_STONE,{10,-5,1},{12,-12,5},{14,-13,-1},{16,-14,-7});
   MASS(HD_STONE_DARK,{14,3,10},{16,-4,12},{18,-11,6},{21,-14,-4});
   portrait_line(v,-7,29,3,27,HD_BRICK_LIT);
   portrait_line(v,-7,31,0,30,HD_SKIN_LIT);
  }else MASS(HD_STONE_DARK,{11,-9,2},{13,-13,7},{15,-17,2},{18,-18,-6});
  MASS(HD_STONE,{22,-17,-13},{24,-18,-9},{27,-18,-12},{32,-16,-14});
  portrait_line(v,-15,18,-9,15,HD_ROAD_COOL);
  portrait_line(v,-11,43,-4,46,HD_BRICK_LIT);
  portrait_line(v,7,47,4,51,HD_BRICK_LIT);
  MASS(HD_SKIN,{54,1,7},{56,2,16},{60,6,14},{61,8,13});
 }else{
  MASS(HD_SHADOW,{11,-6,5},{13,-11,9},{17,-15,14},{21,-17,12},{25,-18,3},{31,-18,-7},{36,-16,-12});
 }
 int brow=emotion==7?-2:emotion==5?1:0;
 unsigned brow_ink=role==5?HD_STONE_DARK:HD_BARK;
 portrait_line(v,-8,34,0,31+brow,brow_ink);
 portrait_line(v,0,31+brow,5,32+brow,brow_ink);
 if(role==1)portrait_line(v,-5,34,3,32+brow,HD_HAIR);
 portrait_line(v,13,32+brow,17,31,brow_ink);
 if(role==2){
  portrait_eye(v,-7,37,0,blink,gaze);
  portrait_eye(v,12,36,1,blink,gaze);
 }else{
  portrait_eye(v,-6,36,0,blink,gaze);
  portrait_eye(v,13,35,1,blink,gaze);
  if(role==5)portrait_line(v,-7,40,-1,39,HD_BRICK_LIT);
 }
 if(role==3){
  portrait_line(v,-14,33,-8,34,HD_INK);
  portrait_line(v,-8,34,5,33,HD_INK);
  portrait_line(v,-8,34,-6,41,HD_INK);
  portrait_line(v,-6,41,4,40,HD_INK);
  portrait_line(v,4,40,5,33,HD_INK);
  portrait_line(v,5,35,11,34,HD_INK);
  portrait_line(v,11,33,18,32,HD_INK);
  portrait_line(v,11,33,12,39,HD_INK);
  portrait_line(v,12,39,17,38,HD_INK);
  portrait_line(v,17,38,18,32,HD_INK);
 }
 int ly=role==1?54:role==2?51:52;
 int slant=emotion==7?-1:0;
 portrait_line(v,6,ly+1,11,ly+slant,HD_BARK);
 portrait_line(v,11,ly+slant,17,ly,HD_BARK);
 if(mouth){
  portrait_line(v,8,ly+1,16,ly+1,HD_BRICK_DARK);
  if(mouth==2)portrait_line(v,10,ly+2,15,ly+2,HD_INK);
 }
 portrait_line(v,10,ly+3,15,ly+2+(mouth==2),role==1?HD_BRICK_LIT:HD_SKIN_LIT);
}
static void portrait_gesture(const PortraitView *v,int role,int emotion){
 if(emotion!=5 && emotion!=7)return;
 unsigned coat=role==1?HD_RED:role==2?HD_GLASS:role==3?HD_STONE_LIT:
               role==4?HD_LEAF_DARK:HD_PLASTER_LIT;
 unsigned dark=role==1?HD_RED_SHADE:role==2?HD_ROAD_COOL:role==3?HD_STONE_DARK:
               role==4?HD_SHADOW:HD_STONE;
 /* The near elbow supports the hand under the jaw or against the temple. */
 MASS(dark,{70,-9,-6},{77,-15,-4},{90,-26,-12},{98,-39,-20},{104,-40,-27},{105,-36,-31});
 MASS(coat,{73,-10,-6},{81,-16,-9},{90,-25,-14},{99,-36,-23},{102,-36,-30});
 if(emotion==5){
  MASS(HD_STONE_LIT,{67,-9,-6},{70,-12,-2},{74,-11,-4},{76,-10,-7});
  MASS(HD_BRICK_LIT,{55,0,4},{58,-4,5},{63,-9,3},{68,-11,-1},{71,-9,-5});
  MASS(HD_SKIN,{56,0,3},{59,-3,5},{63,-7,2},{68,-8,-3});
  portrait_line(v,-3,60,4,57,HD_SKIN_LIT);
  portrait_line(v,-4,63,1,61,HD_BRICK_LIT);
 }else{
  MASS(dark,{59,-11,-6},{65,-13,-3},{75,-15,-4},{84,-18,-9});
  MASS(coat,{61,-10,-6},{68,-12,-5},{77,-14,-7},{82,-15,-12});
  MASS(HD_STONE_LIT,{59,-10,-7},{62,-12,-4},{65,-11,-4});
  MASS(HD_BRICK_LIT,{39,-10,-9},{43,-12,-8},{49,-13,-6},{54,-14,-4},
                    {58,-12,-4},{62,-10,-6});
  MASS(HD_SKIN,{40,-10,-9},{46,-11,-9},{50,-12,-8},{54,-12,-6},
               {58,-10,-5},{61,-9,-7});
  portrait_line(v,-9,43,-8,48,HD_SKIN_LIT);
  portrait_line(v,-9,50,-5,46,HD_SKIN);
  portrait_line(v,-8,54,-5,51,HD_BRICK_LIT);
 }
 MASS(HD_STONE_LIT,{106,22,29},{110,22,28});
 MASS(HD_SKIN,{111,22,28},{116,22,28},{119,24,27});
}
static void portrait_turned(const PortraitView *v,int role,unsigned frame,
                            int emotion,int speaking,int gaze){
 portrait_costume(v,role,emotion);
 PortraitView head=*v;
 if(emotion==5){head.x+=v->side;head.y+=2;}
 if(emotion==7){head.x-=v->side;head.y++;}
 portrait_head(&head,role,emotion,hd_acting_eye(frame,(unsigned)role),
               hd_acting_mouth(frame,(unsigned)role,speaking!=0),gaze);
 portrait_gesture(v,role,emotion);
}
#undef MASS
