#pragma once
/* Original fighter proportions in model space. Positive forward always
   points at the other fighter; world orientation is applied at the joints. */
typedef struct {
 uint8_t hip,chest,head,waist,shoulder,head_w,stance,stride;
 int8_t lead;
 uint8_t coat,dark,light,pants,boot,wrap;
} FighterBuild;
static const FighterBuild fighter_builds[]={
 /* Ratio: bent knees, narrow springy shoulders, long muzzle and ears. */
 {40,78,110,13,19,12,20,14,-1,HD_STONE,HD_STONE_DARK,HD_STONE_LIT,HD_ROAD_COOL,HD_SHADOW,HD_PLASTER_LIT},
 /* Badge: heavyweight, broad uniform and peaked service cap. */
 {48,96,131,21,29,14,19,10,1,HD_GLASS,HD_ROAD_COOL,HD_GLASS_LIT,HD_ROAD_COOL,HD_INK,HD_GOLD},
 /* Warden: tall, narrow shoulders, long split coat and high collar. */
 {55,101,141,15,20,11,15,14,-1,HD_LEAF_DARK,HD_SHADOW,HD_LEAF,HD_ROAD,HD_BARK,HD_LEAF_LIT},
 /* Coach: relaxed open stance, bare forearms and taped wrists. */
 {44,88,121,16,22,13,19,15,1,HD_LEAF_DARK,HD_SHADOW,HD_LEAF,HD_ROAD_COOL,HD_INK,HD_CHALK},
 /* Danny: red short jacket, satchel, light wrist tape and dark boots. */
 {44,84,113,16,21,12,17,13,1,HD_RED,HD_RED_SHADE,HD_BRICK_LIT,HD_ROAD_COOL,HD_INK,HD_PLASTER_LIT}
};
typedef struct {
 int8_t hip_forward,hip_y,chest_forward,chest_side,turn;
 int8_t elbow_forward,wrist_forward,elbow_y,wrist_y,elbow_side;
} FighterJab;
static const FighterJab fighter_jabs[]={
 {0,0,0,0,0,0,0,0,0,0},
 {-6,-6,-12,-5,-7,-15,10,-17,11,9}, /* draw the elbow behind the ribs */
 {-1,-4,-3,-2,-3,0,27,-15,10,10},
 {6,-1,12,4,7,32,64,-4,12,5},
 {10,2,21,7,13,61,94,8,15,1},       /* shoulder, elbow and knuckles align */
 {11,0,20,6,11,58,90,7,14,1},
 {6,-2,10,2,6,24,51,-7,10,5},
 {1,-1,3,0,2,3,27,-14,10,6}
};
typedef struct {
 int8_t hip_forward,hip_y,side_shift,lean,turn,knee_forward,knee_y;
 int8_t foot_forward,foot_y,foot_side,pivot,reach;
} FighterKick;
static const FighterKick fighter_kicks[]={
 {0,0,0,0,0,0,0,0,0,0,0,0},
 {-3,-5,4,-3,2,18,29,5,13,17,2,0},
 {-1,-2,9,-10,6,29,50,0,32,20,6,0},   /* heel tucks under raised thigh */
 {3,1,12,-16,11,43,69,11,48,19,11,0},
 {9,3,12,-15,16,54,76,52,65,14,16,4},
 {13,4,11,-13,20,55,76,87,79,5,19,8},  /* sole meets opponent's ribs */
 {15,3,9,-11,22,59,73,92,75,2,21,8},
 {7,1,10,-14,13,42,64,22,45,16,13,1},
 {2,-2,6,-8,6,24,43,9,27,18,6,0},
 {0,-3,2,-2,2,16,29,5,12,17,2,0}
};
/* The pelvis follows a beat after the initial shoulder snap. A foot catches
   the weight and holds while the head settles. Index is remaining ticks. */
static const uint8_t fighter_recoil[9]={0,3,8,15,22,28,32,28,17};
