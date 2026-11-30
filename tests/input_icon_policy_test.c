#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include "menu_state.h"
#include "input_icon_policy.h"

int main(void){
    assert(input_icon_choice(0,1,0,0,0)==OVERLAY_ICONS_KEYBOARD);
    assert(input_icon_choice(2,0,1,0,0)==OVERLAY_ICONS_XBOX);
    assert(input_icon_choice(0,0,0,1,1)==OVERLAY_ICONS_PLAYSTATION);
    assert(input_icon_choice(1,0,1,0,1)==OVERLAY_ICONS_PLAYSTATION); /* duplicate delivery */
    assert(input_icon_choice(1,1,1,1,1)==OVERLAY_ICONS_KEYBOARD);
    assert(input_icon_choice(2,0,0,0,1)==OVERLAY_ICONS_KEYBOARD); /* no idle flip */
    MenuState s={.auto_icons=1,.detected_icons=2,.playstation_icons=1,.page=PAGE_SETTINGS,.visible=1,.armed=1,.selection=SETTING_AUTO_ICONS};
    assert(menu_display_icons(&s)==2);
    assert(menu_button(&s,PAD_A,1)==MENU_AUTO_ICONS_CHANGED);
    assert(!s.auto_icons&&menu_display_icons(&s)==1&&s.page==PAGE_SETTINGS);
    s.detected_icons=0;assert(menu_display_icons(&s)==1);
    assert(menu_button(&s,PAD_A,1)==MENU_AUTO_ICONS_CHANGED);
    assert(s.auto_icons&&menu_display_icons(&s)==0);
    s.selection=SETTING_ICONS;
    assert(menu_button(&s,PAD_RIGHT,1)==MENU_STYLE_CHANGED);
    assert(!s.auto_icons&&s.playstation_icons==2&&menu_display_icons(&s)==2);
    assert(menu_setting_id(PAGE_APPEARANCE,7)==SETTING_ICONS);
    assert(menu_setting_id(PAGE_APPEARANCE,8)==SETTING_AUTO_ICONS);
    assert(settings_grid_move(0,10,7,1,0)==8); /* lock directly below selector */
    assert(settings_grid_move(0,10,8,-1,0)==7);
    puts("PASS: last-device prompt policy, duplicate suppression, stable manual lock and switch action without game-icon confirmation.");
}
