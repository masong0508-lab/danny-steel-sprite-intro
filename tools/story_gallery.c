/*
 * Deterministic picture capture from the exact same C pixel painter
 * as the GBA ROM. These are game-engine frames, not concept mockups.
 * Top-level title/menu frames come from a separate headless mGBA run.
 */
#include "story.h"
#include "story_brawl.h"
#include "story_checks.h"
#include "story_draw.h"
#include "studio.h"
#include "hd_canvas.h"
#include "interior_driver.h"
#include "relay_driver.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static uint8_t canvas[HD_BYTES];
static char outdir[512];
static void write_frame(const char *name,const Story *s,unsigned t){
 char filename[700];
 snprintf(filename,sizeof(filename),"%s/%s.ppm",outdir,name);
 memset(canvas,0,sizeof canvas);
 if(!s->battle)hd_battle_environment_release();
 if(s->paused && (s->choice & STORY_CHECK_PAGE_ACTIVE)){
  story_draw(s,(int)t,canvas);
  hd_upscale_inplace(canvas);
 }else if(s->battle){
  hd_battle_draw(canvas,s,t);
 }else if(s->life_stage==STORY_LIFE_FINALE ||
    (s->ended && (s->ending==STORY_END_GOOD ||
                  s->ending==STORY_END_NEUTRAL ||
                  s->ending==STORY_END_BAD))){
  hd_ending_draw(canvas,s,s->finale_frame);
 }else if(s->activity==STORY_ACT_INTERIOR){
  hd_interior_draw(canvas,s,t);
 }else if(s->activity==STORY_ACT_STUDIO){
  hd_studio_draw(canvas,s,t);
 }else if(story_relay_scene(s)){
  hd_relay_draw(canvas,s,t);
 }else if(!s->ended && !s->battle && s->life_stage!=STORY_LIFE_FINALE &&
          s->cinema==CINE_NONE && s->scene==STORY_SCENE_NONE){
  if(s->view)hd_first_person_draw(canvas,s,t);
  else hd_world_draw(canvas,s,t);
 }else if(!s->ended && !s->battle && s->life_stage!=STORY_LIFE_FINALE &&
          hd_cinema_supports(s->cinema)){
  hd_cinema_draw(canvas,s,t);
 }else{
  Story visual=*s;
  if(visual.dialogue && !visual.ended && visual.life_stage!=STORY_LIFE_FINALE)
    visual.dialogue=0;
  story_draw(&visual,(int)t,canvas);
  hd_upscale_inplace(canvas);
 }
 if(!(s->paused && (s->choice & STORY_CHECK_PAGE_ACTIVE)))
  hd_game_overlay(canvas,s);
 FILE *f=fopen(filename,"wb");if(!f){perror(filename);return;}
 fprintf(f,"P6\n240 160\n255\n");
 for(unsigned i=0;i<HD_BYTES;i++){
  assert(canvas[i]<64u);
  uint16_t p=canvas[i]<32u?story_palette[canvas[i]]:
                            hd_extra_palette[canvas[i]-32u];
  uint8_t rgb[3]={(uint8_t)((p&31u)*255u/31u),
     (uint8_t)(((p>>5)&31u)*255u/31u),
     (uint8_t)(((p>>10)&31u)*255u/31u)};
  assert(fwrite(rgb,1,3,f)==3);
 }
 fclose(f);
 puts(filename);
}
static void press(Story *s,unsigned key){
 story_tick(s,0u);story_tick(s,(uint16_t)key);story_tick(s,0u);
}
static void done(Story *s){
 for(int i=0;i<50 && s->dialogue;i++)press(s,1u);
 assert(!s->dialogue);
}
static void stand(Story *s,int x,int y,int facing){
 assert(!story_solid(x,y));
 s->x=(uint8_t)x;s->y=(uint8_t)y;s->facing=(uint8_t)facing;
 s->prev_x=s->x;s->prev_y=s->y;s->cooldown=0;
}
/* Stage travel beside the public actor tiles. A advances the real scripts.
   The first clinic history and the day-two boundary are the only time skips. */
static void face_station(Story *s,char station){
 static const int dx[]={1,0,-1,0},dy[]={0,1,0,-1};
 for(int y=0;y<STORY_H;y++)for(int x=0;x<STORY_W;x++){
  if(story_tile(x,y)!=station)continue;
  for(int i=0;i<4;i++){
   int f=(i+3)%4,ax=x-dx[f],ay=y-dy[f];
   if(story_solid(ax,ay))continue;
   stand(s,ax,ay,f);
   if(story_neighborhood_at(s)<0)return;
  }
 }
 assert(0 && "station must have a walkable approach");
}
static void finish_one_dialogue(Story *s){
 unsigned initial=s->dialogue;
 assert(initial);
 for(int i=0;i<32 && s->dialogue==initial;i++)press(s,1u);
 assert(s->dialogue!=initial);
}
static void chapter_picture(Story *s,unsigned outside,const char *beat,
                            unsigned page,unsigned target_tick){
 assert(story_chair_scene(s));
 unsigned initial=s->dialogue;
 for(unsigned i=0;i<page && s->page<page && s->dialogue==initial;i++)press(s,1u);
 assert(s->dialogue==initial && s->page==page);
 for(unsigned i=0;i<target_tick && s->cinema_frame<target_tick;i++)story_tick(s,0u);
 assert(s->cinema_frame>=target_tick);
 char name[72];
 snprintf(name,sizeof name,"43%c_%s_%s",outside?'b':'a',
          outside?"outside":"notes",beat);
 write_frame(name,s,s->cinema_frame);
}
static void capture_spare_chair(unsigned outside){
 Story s;
 story_new_seeded(&s,0,0);
 finish_one_dialogue(&s);
 s.flags=STORY_ALL;s.life_stage=STORY_LIFE_CLINIC;s.day_number=2;
 face_station(&s,'K');press(&s,1u);
 assert(s.cinema==CINE_CLINIC);
 finish_one_dialogue(&s);
 face_station(&s,'F');press(&s,1u);
 assert(s.activity==STORY_ACT_CHAIR_CAFE);
 press(&s,1u);
 if(outside)press(&s,16u);
 const char *option=story_chair_menu_option(&s,outside);
 assert(option && !strcmp(option,outside?"WAIT OUTSIDE":"TAKE NOTES"));
 write_frame(outside?"43b_outside_01_choice":"43a_notes_01_choice",&s,s.cinema_frame);
 press(&s,1u);
 chapter_picture(&s,outside,"02_agreement",0,149);
 finish_one_dialogue(&s);

 face_station(&s,'R');press(&s,1u);
 assert(s.activity==STORY_ACT_CHAIR_ROOF);
 press(&s,1u);
 chapter_picture(&s,outside,"03_rooftop",1,155);
 finish_one_dialogue(&s);
 assert(s.flags&STORY_CHAIR_PREPARED);
 s.day_frame=STORY_DAY_FRAMES-1;
 story_tick(&s,0u);
 assert(s.day_number==3 && s.cinema==CINE_NOTICE);
 chapter_picture(&s,outside,"04_notice",1,155);
 finish_one_dialogue(&s);

 face_station(&s,'K');press(&s,1u);
 assert(s.cinema==CINE_FOLLOWUP);
 chapter_picture(&s,outside,"05_threshold",0,83);
 finish_one_dialogue(&s); /* Stop at the chained doctor's first page. */
 assert(s.cinema==CINE_LAST_CLINIC && s.page==0u);
 assert(story_clinic_mara_present(&s)==!outside);
 chapter_picture(&s,outside,"06_consultation",0,55);
 if(!outside)chapter_picture(&s,outside,"07_doctor",1,163);
 chapter_picture(&s,outside,"08_question",2,183);
 if(!outside)chapter_picture(&s,outside,"09_danny",3,212);
 finish_one_dialogue(&s);
 face_station(&s,'F');press(&s,1u);
 assert(s.activity==STORY_ACT_CHAIR_CAFE);
 press(&s,1u);
 chapter_picture(&s,outside,"10_reflection",0,143);
 finish_one_dialogue(&s);
}
static void capture_bore_stamp(void){
 Story s;
 story_new_seeded(&s,0,0);
 finish_one_dialogue(&s);
 face_station(&s,'L');press(&s,1u);
 assert(s.flags&STORY_HOME);
 finish_one_dialogue(&s);
 face_station(&s,'C');press(&s,1u);
 assert(s.cinema==CINE_BORE && story_bore_stamp_elapsed(&s)<0);
 press(&s,1u);press(&s,1u);
 static const struct {int tick;const char *name;} shots[]={
  {8,"44a_bore_stamp_lift"},{44,"44b_bore_stamp_contact"},{80,"44c_bore_stamp_ink"}
 };
 for(unsigned i=0;i<sizeof shots/sizeof *shots;i++){
  assert(story_bore_stamp_elapsed(&s)>=0);
  for(int j=0;j<shots[i].tick && story_bore_stamp_elapsed(&s)<shots[i].tick;j++)
   story_tick(&s,0u);
  assert(story_bore_stamp_elapsed(&s)==shots[i].tick);
  write_frame(shots[i].name,&s,s.cinema_frame);
 }
}

/* The gallery follows the same route, workshops, saved takes and final-A
   handoffs as the cartridge. Only the initial walks to prerequisite actors
   are staged; no relay phase or completion bit is assigned for a picture. */
static void capture_lending_shelf(unsigned street,unsigned park){
 Story s;
 story_new_seeded(&s,0,0);
 in_press(&s,IN_B);
 static const char actors[]={'L','C','F'};
 for(unsigned i=0;i<sizeof actors;i++){
  face_station(&s,actors[i]);in_press(&s,IN_A);relay_finish_pages(&s);
 }
 assert(s.flags==STORY_ALL&&story_relay_available(&s));
 in_press(&s,IN_START);in_press(&s,IN_A);
 for(unsigned i=0;i<STORY_TRACK_RELAY_INDEX;i++)in_press(&s,IN_DOWN);
 assert(story_track_selected(&s)==STORY_TRACK_RELAY_INDEX);
 if(!street&&!park)write_frame("46_lending_field_guide",&s,90u);
 in_press(&s,IN_A);
 assert(story_relay_tracking(&s));
 static const char *const beats[]={
  "agreement","repaired_set","copy_master","credit","venue",
  "place_shelf","listeners","receipt","replay"
 };
 unsigned walked=0;
 for(unsigned phase=0;phase<=8u;phase++){
  char name[96];
  walked+=relay_walk(&s);
  if(phase==1u||phase==3u||phase==4u||phase==5u){
   unsigned id=phase==1u?3u:phase==3u?7u:phase==4u?4u:park?10u:0u;
   in_press(&s,IN_A);relay_workshop(&s,id);
  }
  if(phase==2u){
   for(unsigned take=0;take<4u;take++){
    in_press(&s,IN_A);assert(s.activity==STORY_ACT_STUDIO);
    if(!take){in_press(&s,IN_R);in_press(&s,IN_RIGHT);}
    in_press(&s,IN_START);relay_finish_pages(&s);
    assert(s.song_steps==take+1u);
   }
  }
  in_press(&s,IN_A);
  assert(s.activity==STORY_ACT_RELAY&&story_relay_scene(&s)==phase+1u);
  if((phase==3u&&street)||(phase==4u&&park))in_press(&s,IN_RIGHT);
  if(phase==0u||phase==3u||phase==4u){
   snprintf(name,sizeof name,"46%c_lending_%02u_%s_menu",
            park?'b':'a',phase+1u,beats[phase]);
   write_frame(name,&s,90u);
  }
  in_press(&s,IN_A);
  assert(s.dialogue&&story_relay_scene(&s)==phase+1u);
  /* Let the actual caption clock animate each hand-off. Listening and
     receipt captures use the neighbor's last line and the filed card. */
  unsigned picture_page=(phase==6u||phase==7u)?2u:1u;
  for(unsigned page=0;page<picture_page;page++)in_press(&s,IN_A);
  assert(s.page==picture_page);
  for(unsigned tick=0;tick<40u;tick++)story_tick(&s,0u);
  snprintf(name,sizeof name,"46%c_lending_%02u_%s",
           park?'b':'a',phase+1u,beats[phase]);
  write_frame(name,&s,40u);
  relay_finish_pages(&s);
  assert(story_relay_phase(&s)==(phase<8u?phase+1u:8u));
 }
 assert(walked>=35u&&story_relay_on_shelf(&s,park?10u:0u));
 in_open(&s,park?10u:0u);
 write_frame(park?"46b_lending_10_park_shelf":"46a_lending_10_laundry_shelf",&s,90u);
 in_press(&s,IN_B);
}

int main(int argc,char **argv){
 if(argc!=2)return fprintf(stderr,"usage: gallery OUTDIR\n"),2;
 snprintf(outdir,sizeof(outdir),"%s",argv[1]);
 Story s;
 story_draw_init();
 story_new(&s,0);
 /* Beginning of the real title-to-story transition. */
 assert(s.cinema==CINE_OPEN);
 s.cinema_frame=0;
 write_frame("05a_potheads_aerial",&s,0);
 s.cinema_frame=90;
 write_frame("05aa_potheads_seeded_city_pan",&s,90);
 s.cinema_frame=179;
 write_frame("05ab_potheads_near_aerial",&s,179);
 s.cinema_frame=220;
 write_frame("05ac_potheads_shop_approach",&s,220);
 s.cinema_frame=330;
 write_frame("05b_potheads_descent",&s,330);
 s.cinema_frame=420;
 write_frame("05c_potheads_closeup",&s,420);
 write_frame("05_story_arrival",&s,420);
 s.cinema_frame=660;s.page=1;
 write_frame("05d_potheads_dance",&s,660);
 s.page=2;
 static const struct {unsigned tick;const char *name;} opening_inserts[]={
  {80u,"05e_potheads_gratitude"},
  {156u,"05ea_potheads_sun_reveal"},
  {CINE_OPEN_SUN_TICKS-2u,"05eb_potheads_sun_flash"},
  {CINE_OPEN_SUN_TICKS+40u,"05ec_potheads_shadow_traffic"},
  {CINE_OPEN_SUN_TICKS+170u,"05ed_potheads_traffic_rear"},
  {CINE_OPEN_SUN_TICKS+270u,"05ela_potheads_pearl_rear_135"},
  {CINE_OPEN_SUN_TICKS+282u,"05elb_potheads_pearl_rear_141"},
  {CINE_OPEN_SUN_TICKS+294u,"05elc_potheads_pearl_rear_147"},
  {0u,"05ee_potheads_sign_first"},
  {16u,"05ef_potheads_face_enters"},
  {40u,"05eg_potheads_face_reveal"},
  {140u,"05eh_potheads_before_sun"},
  {176u,"05ei_potheads_readable_flare"},
  {CINE_OPEN_SUN_TICKS+10u,"05ej_potheads_sedan_enters"},
  {CINE_OPEN_INSERT_TICKS-2u,"05ek_potheads_last_traffic"}
 };
 for(unsigned i=0;i<sizeof opening_inserts/sizeof opening_inserts[0];i++){
  story_opening_insert_set_elapsed(&s,opening_inserts[i].tick);
  s.cinema_frame=(uint16_t)(540u+opening_inserts[i].tick);
  write_frame(opening_inserts[i].name,&s,s.cinema_frame);
 }
 s.studio_tab=s.studio_cursor=0u;
 s.cinema_frame=960;s.page=3;
 write_frame("05f_potheads_after_hours",&s,960);
 s.cinema_frame=1020;
 write_frame("05fa_potheads_inverted",&s,1020);
 s.cinema_frame=CINE_OPEN_DANCE_TICK+640u;
 write_frame("05fi_potheads_shoulder_cuff",&s,s.cinema_frame);
 s.cinema_frame=CINE_OPEN_DANCE_TICK+650u;
 write_frame("05fj_potheads_inverted_waist",&s,s.cinema_frame);
 s.cinema_frame=1100;s.page=4;
 write_frame("05fb_potheads_bridge",&s,1100);
 s.cinema_frame=1230;
 write_frame("05fc_potheads_support_change",&s,1230);
 s.cinema_frame=1350;s.page=5;
 write_frame("05fd_potheads_leg_sweep",&s,1350);
 s.cinema_frame=1470;s.page=6;
 write_frame("05fe_potheads_right_exit",&s,1470);
 s.cinema_frame=CINE_OPEN_DANCE_TICK+1060u;
 write_frame("05fk_potheads_cropped_hip",&s,s.cinema_frame);
 s.cinema_frame=CINE_OPEN_DANCE_TICK+1080u;
 write_frame("05fl_potheads_raised_sleeve",&s,s.cinema_frame);
 s.cinema_frame=CINE_OPEN_SOURCE_END;
 write_frame("05ff_potheads_final",&s,CINE_OPEN_SOURCE_END);
 s.cinema_frame=CINE_OPEN_SOURCE_END+12u;
 write_frame("05fg_potheads_authored_roll",&s,CINE_OPEN_SOURCE_END+12u);
 s.cinema_frame=CINE_OPEN_END;
 write_frame("05fh_potheads_after_roll",&s,CINE_OPEN_END);
 done(&s);
 /* Engine-produced performance frames; these are not Photoshop mockups.
    Additional story scenes share camera rigs and all their world props. */
 s.cinema=CINE_LETTER;s.dialogue=0;s.page=2;
 write_frame("05g_letter_reach",&s,140);
 write_frame("05ga_letter_hand_approach",&s,94);
 write_frame("05gb_letter_hand_contact",&s,110);
 s.cinema=CINE_BORE;s.page=2;
 write_frame("05h_bore_stamp",&s,140);
 s.cinema=CINE_MARA;s.page=2;
 write_frame("05i_mara_table",&s,140);
 s.cinema=CINE_BUS;s.page=2;
 write_frame("05j_bus_boarding",&s,160);
 write_frame("05ja_bus_approach",&s,92);
 write_frame("05jb_bus_parked_closed",&s,116);
 write_frame("05jc_bus_doors_opening",&s,134);
 write_frame("05jd_bus_doors_open",&s,152);
 s.cinema=CINE_ART;s.page=2;
 write_frame("05k_rooftop_brush",&s,215);
 s.cinema=CINE_LAST_CLINIC;s.page=2;
 s.rescue_stage=STORY_RESCUE_NONE;
 write_frame("05l_clinic_last_visit",&s,170);
 s.rescue_stage=STORY_RESCUE_MISSING;
 write_frame("05m_clinic_mara_missing",&s,170);
 s.rescue_stage=STORY_RESCUE_SAVED;
 s.cinema=CINE_RESCUE_SAVED;
 write_frame("05n_rescue_reunion",&s,225);
 write_frame("05t_rescue_contact",&s,265);
 s.rescue_stage=STORY_RESCUE_NONE;
 /* Story-conditioned photographic cuts at full native GBA resolution. */
 s.cinema=CINE_LETTER;s.page=3;
 write_frame("05o_letter_reaction",&s,174);
 s.cinema=CINE_MARA;s.page=3;
 write_frame("05p_mara_reaction",&s,177);
 s.cinema=CINE_BUS;s.page=2;
 write_frame("05q_bus_reaction",&s,195);
 s.cinema=CINE_ART;s.page=1;
 write_frame("05r_rooftop_reaction",&s,227);
 s.cinema=CINE_LAST_CLINIC;s.page=1;
 write_frame("05s_doctor_reaction",&s,160);
 s.page=2;
 write_frame("05u_clinic_mara_reaction",&s,178);
 s.page=3;
 write_frame("05v_clinic_danny_reaction",&s,215);
 s.cinema=CINE_MARA;s.page=3;
 write_frame("05w_vivid_mara_portrait",&s,177);
 s.cinema=CINE_ART;s.page=1;
 write_frame("05x_vivid_rooftop",&s,227);
 s.cinema=CINE_CLINIC;s.page=2;
 write_frame("05y_vivid_clinic",&s,178);
 s.cinema=CINE_NOTICE;s.page=1;
 write_frame("05ya_notice_phone_low",&s,84);
 write_frame("05yb_notice_phone_raise",&s,99);
 write_frame("05yc_notice_phone_read",&s,120);
 s.cinema=CINE_FOLLOWUP;s.page=0;
 write_frame("05z_followup_establishing",&s,0);
 s.page=1;
 write_frame("05za_followup_mara",&s,113);
 s.page=2;
 write_frame("05zb_followup_danny",&s,202);
 s.rescue_stage=STORY_RESCUE_LOST;s.page=1;
 write_frame("05zc_followup_alone",&s,113);
 s.rescue_stage=STORY_RESCUE_NONE;
 /* Explicit native art samples: same production camera and no changes
    to actual progression. The four session stages remain player-driven. */
 {
  Story art=s;
  art.cinema=CINE_ART;art.dialogue=0;art.page=0;
  art.art_steps=0;write_frame("05zd_canvas_underdrawing",&art,80);
  write_frame("05zda_brush_first_contact",&art,103);
  write_frame("05zdb_brush_working",&art,147);
  write_frame("05zdc_brush_last_stroke",&art,184);
  write_frame("05zdd_brush_settled",&art,215);
  art.art_steps=2;write_frame("05ze_canvas_silhouette",&art,80);
  art.art_steps=4;art.project_style=STORY_STYLE_ART_WARM;
  write_frame("05zf_canvas_finished",&art,80);
  art.cinema=CINE_MUSIC;art.song_steps=4;
  art.project_style=STORY_STYLE_SONG_SOFT;
  write_frame("05zg_recording_finished",&art,80);
  write_frame("05zga_vinyl_phase",&art,104);
 }
 s.cinema=CINE_NONE;s.scene=STORY_SCENE_NONE;s.view=0;
 /* The first controllable view is now the same storefront as the film. */
 stand(&s,20,11,0);
 write_frame("06_gameplay_overhead",&s,90);
 s.paused=1;s.choice=(uint8_t)(STORY_CHECK_PAGE_ACTIVE|(3u<<1));
 write_frame("06a_new_field_guide",&s,90);
 s.choice=STORY_FIELD_GUIDE_ACTIVE;
 write_frame("06b_direct_field_guide_next",&s,90);
 s.choice=(uint8_t)(STORY_FIELD_GUIDE_ACTIVE|STORY_FIELD_GUIDE_DETAIL);
 write_frame("06c_direct_field_guide_help",&s,90);
 s.paused=0;s.choice=0;
 /* The same real map in four directions, captured from valid walkable
    tiles. Material, silhouette, footprint and foliage differ by location. */
 stand(&s,11,8,1);
 write_frame("33_quarter_archive_plaza",&s,145);
 stand(&s,8,12,3);
 write_frame("34_quarter_mara_street",&s,155);
 {
  Story missing=s;missing.rescue_stage=STORY_RESCUE_MISSING;
  write_frame("34a_quarter_empty_cafe",&missing,155);
  missing.view=1;
  write_frame("34b_first_person_empty_cafe",&missing,155);
 }
 {
  Story creative=s;
  stand(&creative,14,7,3);
  creative.art_steps=0;
  write_frame("34c_quarter_easel_start",&creative,155);
  creative.art_steps=4;creative.project_style=STORY_STYLE_ART_WARM;
  write_frame("34d_quarter_easel_complete",&creative,155);
  stand(&creative,19,8,3);
  creative.song_steps=4;
  write_frame("34e_quarter_recording_master",&creative,155);
 }
 stand(&s,19,4,1);
 write_frame("35_quarter_bus_and_facades",&s,162);
 stand(&s,3,8,3);
 write_frame("36_quarter_riverside_residents",&s,177);
 /* The storefront is also a real walkable town facade, not just opening art. */
 stand(&s,20,11,1);
 write_frame("37_potheads_storefront",&s,184);
 stand(&s,10,7,0);
 write_frame("38_civic_facades",&s,191);
 /* Actual four movement phases at one real walkable step. */
 {
  Story walk=s;stand(&walk,12,13,0);walk.prev_x=11;walk.prev_y=13;
  walk.anim=4;write_frame("38a_walk_contact",&walk,191);
  walk.anim=3;write_frame("38b_walk_passing",&walk,191);
  walk.anim=2;write_frame("38c_walk_contact_other",&walk,191);
  walk.anim=1;write_frame("38d_walk_passing_other",&walk,191);
 }
 s.view=1;
 stand(&s,20,11,0);
 write_frame("39_potheads_first_person",&s,205);
 s.view=0;
 stand(&s,12,13,3);
 s.view=1;
 write_frame("07_gameplay_first_person",&s,90);
 /* Same navigable grid, additional cardinal views of the native renderer. */
 stand(&s,10,7,0);
 write_frame("13_3d_from_archive",&s,107);
 stand(&s,18,13,2);
 write_frame("14_3d_waterfront",&s,121);
 /* Native mesh furniture in real, walkable first-person positions.
    Resolve each canonical viewing tile into the current seeded world. */
 {
  Story mesh=s;mesh.flags=STORY_ALL;mesh.view=1;mesh.anim=0;
  mesh.dialogue=0;mesh.activity=0;mesh.cinema=CINE_NONE;
  mesh.life_stage=STORY_LIFE_NONE;mesh.scene=STORY_SCENE_NONE;
  static const struct {int x,y;unsigned facing;const char *name;} shots[]={
   {25,6,0,"14a_3d_mesh_information"},
   {30,7,0,"14b_3d_mesh_lamp"},
   {35,6,0,"14c_3d_mesh_bench_front"},
   {36,5,1,"14d_3d_mesh_bench_side"}
  };
  for(unsigned i=0;i<sizeof shots/sizeof shots[0];i++){
   int x=shots[i].x,y=shots[i].y;story_world_place(&x,&y);
   stand(&mesh,x,y,(int)shots[i].facing);
   write_frame(shots[i].name,&mesh,160);
  }
 }
 s.view=0;
 stand(&s,11,8,3);
 press(&s,1u);
 assert(s.cinema==CINE_BORE);
 s.cinema_frame=95;
 write_frame("08_story_bore_office",&s,95);
 done(&s);
 stand(&s,8,12,0);
 press(&s,1u);
 assert(s.cinema==CINE_MARA);
 s.cinema_frame=85;
 write_frame("09_story_mara_cafe",&s,85);
 done(&s);
 stand(&s,19,4,1);
 press(&s,1u);
 assert(s.cinema==CINE_BUS);
 s.cinema_frame=105;
 write_frame("10_story_last_bus",&s,105);
 /* A separate completed save state, via the same production editor. */
 story_new(&s,1);done(&s);
 s.flags=STORY_FULL;s.life_stage=STORY_LIFE_WAIT;
 s.song_steps=STORY_PROJECT_DONE;
 stand(&s,19,8,3);
 press(&s,1u);
 assert(s.activity=='E');
 press(&s,16u);press(&s,1u);
 assert(s.activity==STORY_ACT_STUDIO);
 s.studio_tab=STUDIO_NOTES;s.studio_cursor=3;
 write_frame("11_advanced_studio_notes",&s,110);
 s.studio_tab=STUDIO_PERFORM;s.activity_choice=1;
 studio_motif_step(18u,&(MotifBeat){0});
 write_frame("12_advanced_studio_perform",&s,110);
 studio_motif_step(17u,&(MotifBeat){0});
 write_frame("12a_advanced_studio_rest",&s,110);
 studio_motif_step(18u,&(MotifBeat){0});
 s.studio_tab=STUDIO_SONG;s.studio_cursor=0;
 write_frame("15_advanced_studio_song",&s,125);
 s.studio_tab=STUDIO_ORDER;s.studio_cursor=2;
 write_frame("16_advanced_studio_order",&s,135);
 s.studio_tab=STUDIO_LYRICS;
 write_frame("17_advanced_studio_lyrics",&s,148);
 s.studio_tab=STUDIO_MIX;s.studio_cursor=1;
 write_frame("17a_advanced_studio_mixer",&s,148);
 {Story basic=s;basic.song_steps=1u;basic.activity_choice=0;
  write_frame("17b_basic_studio_mixer",&basic,148);}
 /* Native gallery snapshots of the actual new activity painters. */
 {Story art=s;art.activity=STORY_ACT_PAINT;art.cinema=CINE_ART;art.art_steps=2u;
  art.activity_choice=STORY_PAINT_WARM|1u;art.studio_tab=2u;
  write_frame("17c_rooftop_workshop",&art,100);
  art.activity=0;art.cinema=CINE_NONE;art.paused=1;art.choice=STORY_FIELD_GUIDE_ACTIVE;
  write_frame("17d_field_guide_map",&art,100);
 }
 /* Additional actual in-game plot states exercise the expanded native
    cinematics; no art is fabricated for the screenshot pipeline. */
 s.activity=0;s.activity_choice=0;s.dialogue=0;s.ended=0;
 s.life_stage=STORY_LIFE_NONE;s.scene=STORY_SCENE_NONE;
 s.cinema=CINE_WITNESS;s.page=1;
 write_frame("18_story_witness_handoff",&s,110);
 s.cinema=CINE_SERVER;s.page=1;
 write_frame("19_story_archive_terminal",&s,119);
 s.cinema=CINE_SAFE;s.page=1;
 write_frame("20_story_safehouse",&s,124);
 s.cinema=CINE_MARA_EMPTY;s.page=1;
 write_frame("21_story_mara_missing_cafe",&s,131);
 write_frame("21a_mara_cafe_rain_and_empty_chair",&s,270);
 s.cinema=CINE_RESCUE_DOOR;s.page=1;
 write_frame("22_story_closed_rescue_door",&s,133);
 s.cinema=CINE_RESCUE_SAVED;s.page=1;
 write_frame("23_story_rescue_saved",&s,150);
 write_frame("23a_rescue_hands_meet",&s,270);
 write_frame("23b_rescue_step_out",&s,170);
 write_frame("23c_rescue_cross_threshold",&s,195);
 s.cinema=CINE_NONE;s.ended=1;s.dialogue=0;
 s.ending=STORY_END_NEUTRAL;s.rescue_stage=STORY_RESCUE_NONE;
 s.finale_frame=3790u;
 write_frame("24_neutral_rooftop_memories",&s,3790);
 s.ending=STORY_END_GOOD;s.finale_frame=2900u;
 write_frame("25_good_ending_recordshop",&s,2900);
 s.finale_frame=4750u;
 write_frame("26_good_ending_concert",&s,4750);
 /* Direct native renderer frames of the same real finale locations.
    These expose prop staging before the timecoded subtitle overlay. */
 s.ended=0;s.cinema=CINE_GOOD;s.page=3;
 write_frame("25a_recordstore_cinematic",&s,2910);
 s.page=6;
 write_frame("26a_memorial_concert_cinematic",&s,4760);
 s.ended=1;s.cinema=CINE_NONE;
 s.ending=STORY_END_BAD;s.rescue_stage=STORY_RESCUE_LOST;
 s.finale_frame=990u;
 write_frame("27_bad_unanswered_cafe",&s,990);
 s.rescue_stage=STORY_RESCUE_AFTERSHOCK;
 s.finale_frame=1930u;
 write_frame("28_bad_saved_rescue_door",&s,1930);
 /* All three rival identities, with a playable menu and a genuine
    dodge beat. These captures derive from transient story battle state,
    never from a separate concept-art mockup. */
 s.battle=BATTLE_MENU;s.ended=0;s.dialogue=0;s.life_stage=STORY_LIFE_NONE;
 s.battle_depth_ticks=s.battle_impact=s.anim=0;
 s.cinema=CINE_NONE;s.activity=0;s.battle_focus=4;
 s.cult_stage=0;s.cult_enemy=0;s.battle_choice=0;
 s.battle_lane=1;s.battle_timer=0;s.battle_progress=0;
 s.battle_parry=0;s.battle_guard=0;
 write_frame("29_orchard_rat_menu",&s,194);
 s.cult_enemy=1;s.battle_choice=1;
 write_frame("30_orchard_badge_care",&s,227);
 s.cult_enemy=2;s.battle=BATTLE_DODGE;
 s.battle_lane=2;s.battle_timer=11;s.battle_progress=1;
 write_frame("31_orchard_warden_dodge",&s,251);
 s.cult_enemy=0;s.cult_stage=CULT_RESOLVED;s.battle_timer=8;
 s.battle_lane=0;s.battle_focus=2;s.battle_parry=5;
 write_frame("32_orchard_rebrand_parry",&s,291);
 s.battle_range=0;s.battle_lane=1;s.battle_parry=0;s.battle_damage=0;
 s.battle_timer=5;s.battle_punch=8;
 write_frame("32a_orchard_projected_punch",&s,305);
 s.battle_punch=0;s.battle_timer=29;s.battle_lane=(uint8_t)story_attack_lane(&s,0);
 write_frame("32b_orchard_projected_jab",&s,329);
 s.battle_range=1;
 write_frame("32c_orchard_projected_retreat",&s,329);
 s.battle_depth_ticks=3;s.battle_impact=0;s.battle_range=1;
 write_frame("32d_orchard_retreat_midstep",&s,330);
 s.battle_range=0;s.battle_depth_ticks=0;s.battle_lane=1;s.anim=(2u<<4)|4u;
 write_frame("32e_orchard_lateral_midstep",&s,331);
 s.anim=0;s.battle_damage=1;s.battle_timer=6;s.battle_impact=(uint8_t)brawl_impact(BRAWL_HIT);
 write_frame("32f_orchard_rival_recoil",&s,332);
 s.battle_punch=8;
 write_frame("32fa_orchard_punch_contact",&s,332);
 s.battle_punch=4;
 write_frame("32fb_orchard_punch_recover",&s,336);
 s.battle_punch=0;
 s.battle_impact=(uint8_t)brawl_impact(BRAWL_COUNTER);
 write_frame("32g_orchard_counter_contact",&s,333);
 s.battle_impact=(uint8_t)brawl_impact(BRAWL_HURT);s.battle_focus=2;
 write_frame("32h_orchard_player_recoil",&s,334);
 s.battle=0;s.battle_range=s.battle_damage=s.battle_punch=0;
 s.battle_depth_ticks=s.battle_impact=s.anim=0;
 /* Actual map-adjacent encounters, not fabricated ring backgrounds. */
 story_new(&s,0);s.dialogue=0;s.cinema=CINE_NONE;
 stand(&s,2,7,0);press(&s,1u);assert(s.battle==BATTLE_DODGE);
 write_frame("33_street_ratio_rat",&s,100);
 press(&s,512u);for(unsigned i=0;i<7u;i++)story_tick(&s,0);
 assert(story_brawl_is_kick(&s));
 write_frame("33a_street_kick",&s,108);
 story_new(&s,0);s.dialogue=0;s.cinema=CINE_NONE;
 stand(&s,16,7,0);press(&s,1u);assert(s.battle==BATTLE_DODGE);
 write_frame("34_street_badge",&s,100);
 story_new(&s,0);s.dialogue=0;s.cinema=CINE_NONE;
 stand(&s,17,12,0);press(&s,1u);assert(s.battle==BATTLE_DODGE);
 write_frame("35_street_warden",&s,100);
 s.battle=0;hd_battle_environment_release();
 /* A real, optional environmental remark from the actual game script. */
 story_new(&s,0);s.dialogue=0;s.cinema=CINE_NONE;
 stand(&s,20,11,1);press(&s,1u);
 write_frame("40_potheads_street_observation",&s,210);
 done(&s);
 /* Drive every new episode through the actual interaction and choice flow.
    The three distinct captures per episode are not gallery-only states. */
 story_new(&s,0);s.dialogue=0;s.cinema=CINE_NONE;s.flags=STORY_ALL;
 for(unsigned i=0;i<STORY_NEIGHBORHOOD_COUNT;i++){
  int x,y;char name[64];
  assert(story_neighborhood_position(i,&x,&y));
  for(unsigned b=0;b<2;b++){
   stand(&s,x,y,0);press(&s,1u);
   assert(story_neighborhood_panel(&s)==(int)i*3);
   if(!b){snprintf(name,sizeof name,"41_%02u_side_intro",i+1u);write_frame(name,&s,90);}
   done(&s);assert(s.activity==STORY_ACT_NEIGHBORHOOD);
   if(b)press(&s,16u);
   press(&s,1u);assert(story_neighborhood_panel(&s)==(int)(i*3u+1u+b));
   snprintf(name,sizeof name,"41_%02u_side_%s",i+1u,b?"right":"left");
   write_frame(name,&s,90);done(&s);
  }
 }
 s.paused=1;s.choice=STORY_NEIGHBORHOOD_JOURNAL;
 write_frame("42_neighborhood_journal",&s,90);
 /* Actual entrances, physical room movement, and puzzle screens. */
 story_new(&s,0);s.dialogue=0;s.cinema=CINE_NONE;s.flags=STORY_ALL;
 for(unsigned id=0;id<14u;id++){
  char name[64];in_open(&s,id);
  snprintf(name,sizeof name,"45_workshop_%02u_entry",id+1u);write_frame(name,&s,90);
  in_seek(&s,'>');in_press(&s,IN_A);
  snprintf(name,sizeof name,"45_workshop_%02u_workroom",id+1u);write_frame(name,&s,90);
  for(unsigned step=0;step<3u;step++){
   in_seek(&s,(char)('1'+step));in_press(&s,IN_A);
   snprintf(name,sizeof name,"45_workshop_%02u_game_%u",id+1u,step+1u);write_frame(name,&s,90);
   in_solve(&s,id,step);in_press(&s,IN_A);
  }
  in_press(&s,IN_B);assert(!s.activity);
 }
 capture_spare_chair(0);
 capture_spare_chair(1);
 capture_bore_stamp();
 capture_lending_shelf(0u,0u);
 capture_lending_shelf(1u,1u);
 puts("Actual Danny Steel story renderer gallery generated");
 return 0;
}

