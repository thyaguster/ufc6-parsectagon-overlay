#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include "menu_state.h"
static void change(MenuState *s,int id,uint32_t button){
 s->page=PAGE_SETTINGS;s->selection=id;s->armed=1;
 assert(menu_button(s,button,1)==MENU_NO_SLOWMO_CHANGED);
}
int main(void){
 MenuState s={.visible=1,.armed=1,.layout_style=LAYOUT_CLASSIC};
 change(&s,SETTING_ASSIST_SPEED_PERCENT,PAD_LEFT);assert(s.no_slowmo_assists==4&&s.assist_speed_percent==95&&s.assist_duration_percent==100);
 change(&s,SETTING_ASSIST_DURATION_PERCENT,PAD_RIGHT);assert(s.assist_duration_percent==105);
 change(&s,SETTING_ASSIST_TEST_PRESET,PAD_RIGHT);assert(s.no_slowmo_assists==0&&s.assist_duration_percent==100);
 change(&s,SETTING_NO_SLOWMO_ASSISTS,PAD_LEFT);assert(s.no_slowmo_assists==4);
 s.assist_speed_percent=25;change(&s,SETTING_ASSIST_SPEED_PERCENT,PAD_LEFT);assert(s.assist_speed_percent==100);
 s.assist_duration_percent=200;change(&s,SETTING_ASSIST_DURATION_PERCENT,PAD_RIGHT);assert(s.assist_duration_percent==50);
 for(int layout=1;layout<LAYOUT_COUNT;layout++){
  s=(MenuState){.page=PAGE_MAIN,.visible=1,.armed=1,.layout_style=layout,.topbar_tab=TOPBAR_SETTINGS,.settings_subtab=2};
  int found=0,count=topbar_settings_count(&s);assert(count==25);
  for(int row=0;row<count;row++){
   int id=menu_setting_id(PAGE_GAME_SETTINGS,row);
   if(id!=SETTING_ASSIST_TEST_PRESET&&id!=SETTING_ASSIST_SPEED_PERCENT&&id!=SETTING_ASSIST_DURATION_PERCENT)continue;
   found++;menu_return_setting(&s,id);s.armed=1;assert(menu_button(&s,PAD_RIGHT,1)==MENU_NO_SLOWMO_CHANGED);
   assert(menu_is_top_edge_layout(&s)?s.page==PAGE_MAIN&&s.topbar_tab==TOPBAR_SETTINGS:s.page==PAGE_GAME_SETTINGS);
  }
  assert(found==3);
 }
 puts("PASS: assist preset/custom controls, Stock reset, wrapped bounds and all modern settings layouts reach the timing action.");return 0;
}
