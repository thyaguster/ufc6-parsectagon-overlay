#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include "menu_state.h"

int main(void){
    for(int layout=1;layout<LAYOUT_COUNT;++layout){
        MenuState s={.page=PAGE_MAIN,.visible=1,.armed=1,.layout_style=layout,.topbar_tab=TOPBAR_PHOTO};
        assert(menu_rows(&s)==6);
        /* Freecam must remain a Photo action; FPV's first row must not enter it. */
        assert(menu_button(&s,PAD_A,1)==MENU_CHANGED&&s.page==PAGE_PHOTO);
        s.armed=1;assert(menu_button(&s,PAD_B,1)==MENU_CHANGED);
        assert(s.page==PAGE_MAIN&&s.topbar_tab==TOPBAR_PHOTO);
        s.armed=1;assert(menu_button(&s,PAD_RT,1)==MENU_CHANGED);
        assert(s.photo_subtab==1&&s.selection==0&&menu_rows(&s)==12);
        s.armed=1;assert(menu_button(&s,PAD_A,1)==MENU_FPV_CAMERA_CHANGED);
        assert(s.page==PAGE_MAIN&&s.fpv_mode==1&&!s.photo_active);
        s.selection=2;s.armed=1;
        assert(menu_button(&s,PAD_A,1)==MENU_FPV_TUNE_CHANGED&&s.fpv_hide_head);
        s.selection=7;s.armed=1;
        assert(menu_button(&s,PAD_RIGHT,1)==MENU_FPV_TUNE_CHANGED);
        assert(s.fpv_grapple_cm==70);
        s.selection=8;s.armed=1;
        assert(menu_button(&s,PAD_RIGHT,1)==MENU_FPV_TUNE_CHANGED&&s.fpv_head_feel==1);
        s.selection=9;s.armed=1;
        assert(menu_button(&s,PAD_A,1)==MENU_FPV_TUNE_CHANGED&&s.fpv_show_cage==1);
        s.selection=10;s.armed=1;
        assert(menu_button(&s,PAD_RIGHT,1)==MENU_FPV_TUNE_CHANGED&&s.fpv_hud_style==1&&s.hud_preview_mode==2&&s.fpv_hud_tab==2&&s.fpv_hud_sel==0);
        s.armed=1;assert(menu_button(&s,PAD_RIGHT,1)==MENU_FPV_TUNE_CHANGED&&s.fpv_hud_style==2&&s.hud_preview_mode==2);
        s.armed=1;assert(menu_button(&s,PAD_DOWN,1)==MENU_CHANGED&&s.fpv_hud_sel==1);
        s.armed=1;assert(menu_button(&s,PAD_RIGHT,1)==MENU_FPV_TUNE_CHANGED&&s.hud_opacity==50&&s.hud_preview_mode==2);
        s.armed=1;assert(menu_button(&s,PAD_RB,1)==MENU_CHANGED&&s.fpv_hud_tab==0&&s.fpv_hud_sel==0);
        s.armed=1;assert(menu_button(&s,PAD_B,1)==MENU_RESUME&&!s.visible&&s.hud_preview_mode==0);
        menu_show(&s);assert(s.topbar_tab==TOPBAR_PHOTO&&s.photo_subtab==1&&s.selection==10);
        s.fpv_hud_style=0;s.armed=1;
        assert(menu_button(&s,PAD_X,1)==MENU_FPV_TUNE_CHANGED&&s.hud_preview_mode==2&&s.fpv_hud_style==0&&s.fpv_hud_tab==0);
        s.armed=1;assert(menu_button(&s,PAD_X,1)==MENU_CHANGED&&s.hud_preview_mode==0&&s.visible);
        s.selection=11;s.armed=1;
        assert(menu_button(&s,PAD_RIGHT,1)==MENU_FPV_TUNE_CHANGED&&s.hud_opacity==55);
        s.armed=1;assert(menu_button(&s,PAD_LT,1)==MENU_CHANGED);
        assert(s.photo_subtab==0&&s.selection==0&&menu_rows(&s)==6);
        s.selection=4;s.armed=1;
        assert(menu_button(&s,PAD_RIGHT,1)==MENU_FPV_TUNE_CHANGED&&s.photo_hud_style==1&&s.hud_preview_mode==1);
        s.armed=1;assert(menu_button(&s,PAD_B,1)==MENU_CHANGED&&s.hud_preview_mode==0&&s.selection==4);
        /* Switching tabs preserves camera preferences and works with FPV Off. */
        assert(s.fpv_mode==1&&s.fpv_hide_head&&s.fpv_grapple_cm==70&&s.fpv_head_feel==1&&s.fpv_show_cage==1);
        s.fpv_mode=0;s.armed=1;menu_button(&s,PAD_LT,1);
        assert(s.photo_subtab==1&&menu_rows(&s)==12);
        for(int i=0;i<24;++i){s.armed=1;menu_button(&s,PAD_DOWN,1);assert(s.selection>=0&&s.selection<12);}
    }
    puts("PASS: Photo/FPV subtab navigation, action isolation, preference retention and FPV-Off controls across modern layouts.");
    return 0;
}
