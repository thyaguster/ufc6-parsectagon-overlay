#ifndef UFC6_MENU_STATE_H
#define UFC6_MENU_STATE_H
#include "assist_timing.h"
#ifndef UFC6_ENABLE_LOBBY
#define UFC6_ENABLE_LOBBY 1
#endif
#ifndef UFC6_ENABLE_PHOTO
#define UFC6_ENABLE_PHOTO 1
#endif
#include <stdint.h>
#include "overlay_preferences.h"
#include "overlay_layout.h"
#include "photo_effects.h"
#include "photo_presets.h"
#include "performance_settings.h"
#include "menu_favorites.h"

enum {
    PAD_MENU=0x8, PAD_UP=0x10, PAD_RIGHT=0x20, PAD_DOWN=0x40, PAD_LEFT=0x80,
    PAD_STICK_LEFT=0x100000u, PAD_STICK_RIGHT=0x200000u, PAD_STICK_UP=0x400000u, PAD_STICK_DOWN=0x800000u,
    PAD_LT=0x1000000u, PAD_RT=0x2000000u,
    PAD_LB=0x400, PAD_RB=0x800, PAD_Y=0x1000, PAD_B=0x2000, PAD_A=0x4000, PAD_X=0x8000,
    OPEN_CHORD=PAD_LB|PAD_RB|PAD_MENU,
    SHORTCUT_BUTTONS=0x0000fcfe
};
enum { OVERLAY_ICONS_XBOX, OVERLAY_ICONS_PLAYSTATION, OVERLAY_ICONS_KEYBOARD };
enum { PAGE_MAIN, PAGE_SETTINGS, PAGE_RESTART, PAGE_SHUTDOWN, PAGE_REBOOT, PAGE_SCREENSHOT, PAGE_RESET, PAGE_CHEATS, PAGE_CAREER_ADD, PAGE_FIGHTER_STATS, PAGE_GAME_ICONS, PAGE_GAME_ICONS_CONFIRM, PAGE_BACKUPS, PAGE_KEYBINDS, PAGE_BINDING, PAGE_THEME, PAGE_QUIT, PAGE_SETTINGS_HOME, PAGE_APPEARANCE, PAGE_CONTROLS, PAGE_GAME_SETTINGS, PAGE_TOOLS, PAGE_PHOTO, PAGE_PHOTO_CONTROLS, PAGE_PHOTO_EFFECTS, PAGE_PHOTO_WATERMARK, PAGE_PERFORMANCE, PAGE_PERFORMANCE_RESTART, PAGE_PERFORMANCE_DISCARD, PAGE_STARTUP, PAGE_STARTUP_CONFIRM, PAGE_EXPERIMENTAL, PAGE_WELCOME, PAGE_AVATAR_REPAIR, PAGE_AVATAR_ALWAYS, PAGE_LOBBY, PAGE_LOBBY_ACCOUNT, PAGE_LOBBY_HOME, PAGE_STREAM_PRESETS, PAGE_HOST_FIGHT, PAGE_FIGHT_REPORT, PAGE_FAVORITE_SEARCH };
enum { MAIN_RESUME, MAIN_SCREENSHOT, MAIN_RESTART, MAIN_CHEATS, MAIN_PHOTO, MAIN_LOBBY, MAIN_SETTINGS, MAIN_QUIT, MAIN_REBOOT, MAIN_SHUTDOWN, MAIN_COUNT };
enum { SETTING_ICONS, SETTING_SHORTCUT, SETTING_SCALE, SETTING_AUTO_LAUNCH, SETTING_GUIDE, SETTING_GAMEBAR, SETTING_LAUNCHER, SETTING_ACCESS, SETTING_SCREENSHOTS, SETTING_RESET, SETTING_GAME_ICONS, SETTING_UPDATE, SETTING_DIAGNOSTICS, SETTING_KEYBINDS, SETTING_THEME, SETTING_BACK, SETTING_FONT, SETTING_BOX_STYLE, SETTING_WINDOW_SIZE, SETTING_STARTUP_POPUPS, SETTING_SKIP_SPLASHES, SETTING_SUPPRESS_ONLINE_NOTICES, SETTING_SCREENSHOT_UI, SETTING_STARTUP_PATCH, SETTING_AUDIO_FOCUS, SETTING_DECISION_REPLAY, SETTING_EXPERIMENTAL, SETTING_INSTANT_REPLAY, SETTING_AVATAR_REPAIR, SETTING_AVATAR_ALWAYS, SETTING_MASTER_PRESET, SETTING_LAYOUT_STYLE, SETTING_BACKDROP_STYLE, SETTING_REPLACE_ONLINE, SETTING_FAVORITES_FIRST, SETTING_LINK_PARSECTAGON, SETTING_LINK_DISCORD, SETTING_LINK_GITHUB, SETTING_UNLOCK_DLC, SETTING_UI_STYLE, SETTING_SCRIM_MODE, SETTING_SCRIM_OPACITY, SETTING_SCRIM_PRESET, SETTING_AUTO_ICONS, SETTING_NO_SLOWMO_ASSISTS, SETTING_BLOOD_GORE, SETTING_NO_DOCTOR_STOPPAGE, SETTING_HIDE_GAME_HUD, SETTING_FIGHT_SPEED, SETTING_REF_STOPPAGE, SETTING_FIGHT_RULESET, SETTING_AI_STYLE, SETTING_BROADCAST_FOV, SETTING_HIDE_REFEREE, SETTING_ASSIST_TEST_PRESET, SETTING_ASSIST_SPEED_PERCENT, SETTING_ASSIST_DURATION_PERCENT, SETTING_REMOVE_GLOVES, SETTING_COUNT };
enum { MENU_NONE, MENU_OPEN, MENU_RESUME, MENU_QUIT, MENU_CHANGED,
       MENU_STYLE_CHANGED, MENU_SHORTCUT_CHANGED, MENU_SCREENSHOT, MENU_RESTART, MENU_SHUTDOWN, MENU_SCALE_CHANGED, MENU_REBOOT, MENU_AUTO_LAUNCH_CHANGED, MENU_GUIDE_CHANGED, MENU_GAMEBAR_CHANGED, MENU_LAUNCHER_SETTINGS, MENU_ACCESS_CHANGED, MENU_OPEN_SCREENSHOTS, MENU_RESET_SETTINGS, MENU_CHEAT_STAMINA, MENU_CHEAT_HEALTH, MENU_CAREER_ADD, MENU_GAME_ICONS_OPEN, MENU_GAME_ICONS_APPLY, MENU_BACKUP_CREATE, MENU_BACKUP_FOLDER, MENU_BACKUP_OPEN, MENU_CHECK_UPDATES, MENU_EXPORT_DIAGNOSTICS, MENU_CAREER_LONGEVITY, MENU_TRAINING_MULTIPLIER, MENU_BIND_KEY_CAPTURE, MENU_BIND_CLEAR_KEY, MENU_BIND_CLEAR_PAD, MENU_BIND_PAD_CHANGED, MENU_THEME_CHANGED, MENU_FONT_CHANGED, MENU_BOX_STYLE_CHANGED, MENU_WINDOW_SIZE_CHANGED, MENU_LAYOUT_STYLE_CHANGED, MENU_BACKDROP_STYLE_CHANGED, MENU_MASTER_PRESET_CHANGED, MENU_STARTUP_CHANGED, MENU_ONLINE_NOTICES_CHANGED, MENU_PHOTO_ENTER, MENU_PHOTO_FREEZE, MENU_PHOTO_RESET, MENU_PHOTO_EXIT, MENU_PHOTO_HUD, MENU_PHOTO_CAGE, MENU_PHOTO_HELP, MENU_SCREENSHOT_OVERLAY, MENU_PHOTO_EFFECTS_CHANGED, MENU_SCREENSHOT_UI_CHANGED, MENU_PERFORMANCE_OPEN, MENU_PERFORMANCE_SAVE, MENU_PERFORMANCE_RESTART, MENU_STARTUP_PATCH_OPEN, MENU_STARTUP_PATCH_APPLY, MENU_AUDIO_FOCUS_CHANGED, MENU_NEXT_HIT_KO, MENU_DECISION_REPLAY_CHANGED, MENU_INSTANT_REPLAY_CHANGED, MENU_NO_SLOWMO_CHANGED, MENU_BLOOD_GORE_CHANGED, MENU_NO_DOCTOR_STOPPAGE_CHANGED, MENU_HIDE_GAME_HUD_CHANGED, MENU_FIGHT_SPEED_CHANGED, MENU_REF_STOPPAGE_CHANGED, MENU_FIGHT_RULESET_CHANGED, MENU_AI_STYLE_CHANGED, MENU_BROADCAST_FOV_CHANGED, MENU_HIDE_REFEREE_CHANGED, MENU_WELCOME_DONE, MENU_AVATAR_REPAIR_START, MENU_AVATAR_REPAIR_FINISH, MENU_AVATAR_ALWAYS_CHANGED, MENU_LOBBY_OPEN_ROOM, MENU_LOBBY_REFRESH, MENU_REMOVE_GLOVES_CHANGED };

enum { TOPBAR_QUICK, TOPBAR_LOBBY, TOPBAR_CHEATS, TOPBAR_PHOTO, TOPBAR_SETTINGS, TOPBAR_COUNT };

enum { MENU_LOBBY_FILTER_CHANGED=MENU_LOBBY_REFRESH+1, MENU_FIGHT_EXPORT, MENU_GAME_ICONS_EDIT, MENU_LOBBY_LINK, MENU_LOBBY_UNLINK, MENU_STREAM_PRESET_APPLY, MENU_HOST_ROOM_PUBLISH };
enum { MENU_REPLACE_ONLINE_CHANGED=MENU_HOST_ROOM_PUBLISH+1, MENU_FIGHT_REPORT_OPEN, MENU_FIGHT_REPORT_RETRY, MENU_FIGHT_REPORT_REFRESH, MENU_FAVORITES_CHANGED, MENU_FAVORITES_FIRST_CHANGED, MENU_OPEN_PARSECTAGON, MENU_OPEN_DISCORD, MENU_OPEN_GITHUB, MENU_FPV_CAMERA_CHANGED, MENU_FPV_TUNE_CHANGED, MENU_SPARRING_CLOCK, MENU_MOVE_XP_MULTIPLIER, MENU_UNLOCK_DLC_CHANGED, MENU_PHOTO_SPEED_CHANGED, MENU_CAREER_STAT_ADJUST, MENU_CAREER_STATS_MAX, MENU_CAREER_STATS_BOOST, MENU_AUTO_ICONS_CHANGED };

typedef struct {
    int visible,selection,armed,chord_latched,draining;
    int lobby_room_count,lobby_region,lobby_rank,lobby_mode,online_takeover,lobby_columns,lobby_from_main,account_from_lobby;
    int host_mode,host_region,host_preset,host_rounds,host_note_index;
    int playstation_icons,page;
    int auto_icons,detected_icons;
    int remove_gloves;
    int startup_popups,skip_splashes,suppress_online_notices,mute_background,decision_replays,instant_replay,no_slowmo_assists,assist_speed_percent,assist_duration_percent,blood_gore_level,no_doctor_stoppage,hide_game_hud,fight_speed,ref_stoppage_mode,fight_ruleset,ai_fight_style,broadcast_fov,hide_referee,avatar_mode,replace_online_tab,unlock_dlc;
    PerformanceSettings performance,performance_original;
    int performance_available,performance_dirty,performance_feedback;
    PhotoEffects effects;
    PhotoPreset photo_presets[PHOTO_PRESET_COUNT];
    int photo_panel_page,photo_effect_row,photo_mark_row,photo_replay_row,photo_preset_row,photo_preset_slot,replay_step_index,replay_speed_index;
    int replay_ready,replay_paused,replay_position_ms,replay_duration_ms,replay_extended,replay_range_failed,replay_coverage_known,replay_coverage_ms,replay_coverage_pending;
    int photo_active,photo_frozen,photo_fov,photo_hud,photo_cage,photo_help_hidden,photo_speed,screenshot_overlay,screenshot_include_ui;
    uint32_t open_chord,capture_mask;
    int capturing,capture_ready,capture_error;
    uint64_t chord_since,capture_since;
    int shutdown_holding,shutdown_countdown,shutdown_progress,shutdown_seconds;
    uint64_t shutdown_hold_since,shutdown_countdown_since;
    int ui_scale_percent;
    int disable_auto_launch;
    int disable_guide;
    int gamebar_shortcut;
    int first_player_only;
    int career_amount_index[2],career_kind,move_group_index,stat_category,stat_edit_index,stat_edit_delta,game_icons_style,game_icons_from_overlay_change,game_icons_return_page,game_icons_return_selection,training_multiplier_index,move_xp_multiplier_index,startup_patch_enable;
    int binding_action,key_capturing,capture_target,theme_selection,font_index,box_style,window_size,settings_legacy,layout_style,backdrop_style,master_preset,topbar_tab,cheats_subtab,settings_subtab,photo_subtab,scrim_mode,scrim_opacity,scrim_preset;uint32_t assigned_chord;
    int favorites[MENU_MAX_FAVORITES],favorite_count,open_favorites_first,fav_search_category,fav_search_mode,fav_carousel_index,fpv_mode,fpv_pitch_deg,fpv_height_offset_cm,fpv_fwd_offset_cm,fpv_fov_deg,fpv_grapple_cm,fpv_hide_head,fpv_auto_trigger;
    int photo_hud_style,fpv_hud_style,hud_opacity,fpv_hud_ghost,fpv_head_feel,hud_preview_mode,fpv_hud_sel,fpv_hud_tab,fpv_hud_pin,fpv_show_cage;
    char fav_search_query[32];
} MenuState;

#ifdef UFC4_OVERLAY
#define PHOTO_SPEED_DEFAULT 4
#else
#define PHOTO_SPEED_DEFAULT 1
#endif
static inline float menu_photo_speed_mult(const MenuState *s){static const float m[]={0.5f,1.0f,2.0f,3.0f,5.0f,10.0f};return m[s->photo_speed>=0&&s->photo_speed<6?s->photo_speed:PHOTO_SPEED_DEFAULT];}
static inline const wchar_t *menu_photo_speed_label(int v){static const wchar_t *l[]={L"0.5x",L"1x",L"2x",L"3x",L"5x",L"10x"};return l[v>=0&&v<6?v:PHOTO_SPEED_DEFAULT];}
static inline int menu_replay_step_ms(const MenuState *s){static const int steps[]={10,25,50,100,250,500,1000};return steps[s->replay_step_index>=0&&s->replay_step_index<7?s->replay_step_index:0];}
static int menu_power_page(const MenuState *s){return s->page==PAGE_SHUTDOWN||s->page==PAGE_REBOOT;}
static int menu_power_selection(const MenuState *s){return s->page==PAGE_REBOOT?MAIN_REBOOT:MAIN_SHUTDOWN;}
static inline int menu_display_icons(const MenuState *s){return s->auto_icons?s->detected_icons:s->playstation_icons;}
static int menu_auto_launch(const MenuState *s){return !s->disable_auto_launch;}
static int menu_guide_enabled(const MenuState *s){return !s->disable_guide;}
static int menu_controller_allowed(const MenuState *s,int player){return !s->first_player_only||player==1;}
static int menu_hotkey_pressed(const MenuState *s,int guide,int was_guide,int f10,int was_f10){
    return (menu_guide_enabled(s)&&guide&&!was_guide)||(f10&&!was_f10);
}

static unsigned menu_button_count(uint32_t mask) {
    unsigned count=0;for(;mask;mask&=mask-1)++count;return count;
}
static int menu_valid_shortcut(uint32_t mask) {
    unsigned count=menu_button_count(mask);
    return !(mask&~SHORTCUT_BUTTONS)&&count>=2&&count<=4;
}
static uint32_t menu_shortcut(const MenuState *s) {return s->open_chord?s->open_chord:OPEN_CHORD;}
static int menu_scale(const MenuState *s) {return overlay_valid_scale(s->ui_scale_percent)?s->ui_scale_percent:MENU_SCALE_DEFAULT;}
static uint32_t menu_career_amount(const MenuState *s,int kind){
    static const uint32_t money[]={1000,10000,100000,1000000,10000000};
    static const uint32_t points[]={1,5,10,25,50,100,250,500,1000};
    int i=s->career_amount_index[kind];return kind==0?money[i>=0&&i<5?i:0]:points[i>=0&&i<9?i:0];
}
static int menu_training_multiplier(const MenuState *s){static const int values[]={1,2,5,10};return values[s->training_multiplier_index>=0&&s->training_multiplier_index<4?s->training_multiplier_index:0];}
static int menu_move_xp_multiplier(const MenuState *s){static const int values[]={1,2,5,10};return values[s->move_xp_multiplier_index>=0&&s->move_xp_multiplier_index<4?s->move_xp_multiplier_index:0];}
static int menu_career_row(int kind){return kind==6?10:kind==5?9:3+kind;}
static int menu_setting_page(int page){return page==PAGE_SETTINGS||page==PAGE_APPEARANCE||page==PAGE_CONTROLS||page==PAGE_GAME_SETTINGS||page==PAGE_TOOLS||page==PAGE_EXPERIMENTAL;}
static int menu_modern_settings_page(const MenuState *s){return s->layout_style!=LAYOUT_CLASSIC&&(s->page==PAGE_SETTINGS||s->page==PAGE_SETTINGS_HOME||s->page==PAGE_APPEARANCE||s->page==PAGE_CONTROLS||s->page==PAGE_GAME_SETTINGS||s->page==PAGE_TOOLS||s->page==PAGE_EXPERIMENTAL||s->page==PAGE_THEME||s->page==PAGE_KEYBINDS||s->page==PAGE_BINDING||s->page==PAGE_GAME_ICONS||s->page==PAGE_STARTUP||s->page==PAGE_PERFORMANCE||s->page==PAGE_CHEATS||s->page==PAGE_FIGHTER_STATS||s->page==PAGE_BACKUPS||s->page==PAGE_PHOTO||s->page==PAGE_PHOTO_CONTROLS||s->page==PAGE_PHOTO_EFFECTS||s->page==PAGE_PHOTO_WATERMARK||s->page==PAGE_FAVORITE_SEARCH);}
static int menu_modern_dialog_page(const MenuState *s){return s->layout_style!=LAYOUT_CLASSIC&&(s->page==PAGE_RESTART||s->page==PAGE_SHUTDOWN||s->page==PAGE_REBOOT||s->page==PAGE_SCREENSHOT||s->page==PAGE_RESET||s->page==PAGE_CAREER_ADD||s->page==PAGE_GAME_ICONS_CONFIRM||s->page==PAGE_PERFORMANCE_RESTART||s->page==PAGE_PERFORMANCE_DISCARD||s->page==PAGE_STARTUP_CONFIRM||s->page==PAGE_QUIT||s->page==PAGE_AVATAR_REPAIR||s->page==PAGE_AVATAR_ALWAYS||s->page==PAGE_LOBBY_ACCOUNT);}
static int menu_modern_welcome_page(const MenuState *s){return s->layout_style!=LAYOUT_CLASSIC&&s->page==PAGE_WELCOME;}
static int menu_setting_id(int page,int row){
    static const int appearance[]={SETTING_UI_STYLE,SETTING_LAYOUT_STYLE,SETTING_THEME,SETTING_SCALE,SETTING_SCRIM_MODE,SETTING_SCRIM_PRESET,SETTING_SCRIM_OPACITY,SETTING_ICONS,SETTING_AUTO_ICONS,SETTING_FAVORITES_FIRST,SETTING_BACK};
    static const int controls[]={SETTING_KEYBINDS,SETTING_GUIDE,SETTING_GAMEBAR,SETTING_ACCESS,SETTING_BACK};
#ifdef UFC4_OVERLAY
    static const int game[]={SETTING_UNLOCK_DLC,SETTING_AUTO_LAUNCH,SETTING_GAME_ICONS,SETTING_SKIP_SPLASHES,SETTING_SUPPRESS_ONLINE_NOTICES,SETTING_AUDIO_FOCUS,SETTING_REPLACE_ONLINE,SETTING_BACK};
    static const int tools[]={SETTING_SCREENSHOTS,SETTING_SCREENSHOT_UI,SETTING_LINK_PARSECTAGON,SETTING_LINK_DISCORD,SETTING_LINK_GITHUB,SETTING_RESET,SETTING_BACK};
    static const int experimental[]={SETTING_STARTUP_POPUPS,SETTING_BACK};
#else
    static const int game[]={SETTING_LAUNCHER,SETTING_AUTO_LAUNCH,SETTING_GAME_ICONS,SETTING_SKIP_SPLASHES,SETTING_SUPPRESS_ONLINE_NOTICES,SETTING_STARTUP_PATCH,SETTING_AVATAR_REPAIR,SETTING_EXPERIMENTAL,SETTING_AUDIO_FOCUS,SETTING_DECISION_REPLAY,SETTING_INSTANT_REPLAY,SETTING_ASSIST_TEST_PRESET,SETTING_NO_SLOWMO_ASSISTS,SETTING_ASSIST_SPEED_PERCENT,SETTING_ASSIST_DURATION_PERCENT,SETTING_BLOOD_GORE,SETTING_NO_DOCTOR_STOPPAGE,SETTING_HIDE_GAME_HUD,SETTING_FIGHT_SPEED,SETTING_REF_STOPPAGE,SETTING_FIGHT_RULESET,SETTING_REMOVE_GLOVES,SETTING_AI_STYLE,SETTING_BROADCAST_FOV,SETTING_HIDE_REFEREE,SETTING_REPLACE_ONLINE,SETTING_BACK};
    static const int tools[]={SETTING_SCREENSHOTS,SETTING_SCREENSHOT_UI,SETTING_UPDATE,SETTING_DIAGNOSTICS,SETTING_LINK_PARSECTAGON,SETTING_LINK_DISCORD,SETTING_LINK_GITHUB,SETTING_RESET,SETTING_BACK};
    static const int experimental[]={SETTING_STARTUP_POPUPS,SETTING_AVATAR_ALWAYS,SETTING_BACK};
#endif
    return page==PAGE_APPEARANCE?appearance[row]:page==PAGE_CONTROLS?controls[row]:page==PAGE_GAME_SETTINGS?game[row]:page==PAGE_TOOLS?tools[row]:page==PAGE_EXPERIMENTAL?experimental[row]:row;
}
static inline int menu_is_top_banner_layout(const MenuState *s){
    return s->layout_style==LAYOUT_APEX_DROP||s->layout_style==LAYOUT_TOP_BENTO||s->layout_style==LAYOUT_DYNAMIC_PILL;
}
static inline int menu_is_top_edge_layout(const MenuState *s){
    return menu_is_top_banner_layout(s)||s->layout_style==LAYOUT_CORNER_FLYOUT;
}
static void settings_grid_pos(int stab,int idx,int *row,int *col){
    if(stab==0&&idx>=7){*row=4+((idx==8||idx==10)?1:0);*col=idx>=9;return;}
    *row=idx/2;*col=idx&1;
}
static int settings_grid_move(int stab,int count,int sel,int drow,int dcol){
    int r,c;settings_grid_pos(stab,sel,&r,&c);
    if(dcol){
        int tc=c+dcol;if(tc<0||tc>1)return sel;
        for(int i=0;i<count;++i){int ir,ic;settings_grid_pos(stab,i,&ir,&ic);if(ir==r&&ic==tc)return i;}
        return sel;
    }
    int max_r=0;
    for(int i=0;i<count;++i){int ir,ic;settings_grid_pos(stab,i,&ir,&ic);if(ir>max_r)max_r=ir;}
    int tr=r;
    for(int step=0;step<=max_r;++step){
        tr=(tr+max_r+1+drow)%(max_r+1);
        for(int i=0;i<count;++i){int ir,ic;settings_grid_pos(stab,i,&ir,&ic);if(ir==tr&&ic==c)return i;}
    }
    tr=(r+max_r+1+drow)%(max_r+1);
    for(int i=0;i<count;++i){int ir,ic;settings_grid_pos(stab,i,&ir,&ic);if(ir==tr)return i;}
    return sel;
}
static inline int topbar_settings_page(const MenuState *s){
    static const int pages[4]={PAGE_APPEARANCE,PAGE_CONTROLS,PAGE_GAME_SETTINGS,PAGE_TOOLS};
    return pages[(s->settings_subtab>=0&&s->settings_subtab<4)?s->settings_subtab:0];
}
static inline int topbar_settings_count(const MenuState *s){
#ifdef UFC4_OVERLAY
    static const int counts[4]={10,4,7,6};
#else
    static const int counts[4]={10,4,26,8};
#endif
    return counts[(s->settings_subtab>=0&&s->settings_subtab<4)?s->settings_subtab:0];
}
static inline int menu_stat_cat_start(int cat){return cat==2?9:cat==3?19:0;}
static inline int menu_stat_cat_count(int cat){return cat==0?9:cat==2?10:cat==3?6:9;}
static inline int topbar_cheats_count(const MenuState *s){
#ifdef UFC4_OVERLAY
    (void)s;return 5;
#else
    int sub=(s->cheats_subtab>=0&&s->cheats_subtab<5)?s->cheats_subtab:0;
    if(sub==0)return 4;
    if(sub==1)return 9;
    return 2+menu_stat_cat_count(sub-1);
#endif
}
static void menu_return_setting(MenuState *s,int id){
    s->page=PAGE_SETTINGS;s->selection=id;s->armed=0;if(s->settings_legacy)return;
#ifdef UFC4_OVERLAY
    if(id==SETTING_STARTUP_POPUPS){s->page=PAGE_EXPERIMENTAL;s->selection=0;return;}
    const int pages[]={PAGE_APPEARANCE,PAGE_CONTROLS,PAGE_GAME_SETTINGS,PAGE_TOOLS},counts[]={10,4,7,6};
#else
    if(id==SETTING_STARTUP_POPUPS||id==SETTING_AVATAR_ALWAYS){s->page=PAGE_EXPERIMENTAL;s->selection=id==SETTING_STARTUP_POPUPS?0:1;return;}
    const int pages[]={PAGE_APPEARANCE,PAGE_CONTROLS,PAGE_GAME_SETTINGS,PAGE_TOOLS},counts[]={10,4,26,8};
#endif
    for(int p=0;p<4;++p)for(int i=0;i<counts[p];++i)if(menu_setting_id(pages[p],i)==id){
        if(menu_is_top_edge_layout(s)){s->page=PAGE_MAIN;s->topbar_tab=TOPBAR_SETTINGS;s->settings_subtab=p;s->selection=i;return;}
        s->page=pages[p];s->selection=i;return;
    }
    if(menu_is_top_edge_layout(s)){s->page=PAGE_MAIN;s->topbar_tab=TOPBAR_SETTINGS;s->selection=0;return;}
    s->page=PAGE_SETTINGS_HOME;s->selection=0;
}
static int topbar_next_tab(int current,int dir){
    int next=(current+TOPBAR_COUNT+dir)%TOPBAR_COUNT;
    for(int k=0;k<TOPBAR_COUNT;++k){
        if((!UFC6_ENABLE_LOBBY&&next==TOPBAR_LOBBY)||(!UFC6_ENABLE_PHOTO&&next==TOPBAR_PHOTO))
            next=(next+TOPBAR_COUNT+dir)%TOPBAR_COUNT;
        else break;
    }
    return next;
}
static int topbar_tab_rows(int tab){
    switch(tab){
        case TOPBAR_QUICK: return 6;
        case TOPBAR_LOBBY: return 4;
        case TOPBAR_CHEATS: return 5;
        case TOPBAR_PHOTO: return 7;
        case TOPBAR_SETTINGS: return 4;
        default: return 4;
    }
}
static inline int menu_hud_opacity(const MenuState *s){return (s->hud_opacity>=20&&s->hud_opacity<=85)?s->hud_opacity:45;}
static inline int topbar_photo_item(const MenuState *s,int row){
    if(s->photo_subtab==1)return row<8?(row+4):(row==8?15:(row==9?16:(row==10?13:14)));
    return row<4?row:(row==4?12:14);
}
static int topbar_tab_rows_for(const MenuState *s){
    if(s->topbar_tab==TOPBAR_QUICK)return 6+s->favorite_count;
    if(s->topbar_tab==TOPBAR_PHOTO)return s->photo_subtab==1?12:6;
    if(s->topbar_tab==TOPBAR_CHEATS&&menu_is_top_edge_layout(s))return topbar_cheats_count(s);
    if(s->topbar_tab==TOPBAR_SETTINGS&&menu_is_top_edge_layout(s))return topbar_settings_count(s);
    return topbar_tab_rows(s->topbar_tab);
}
static void apply_master_preset(MenuState *s,int preset){
    s->master_preset=preset;
    switch(preset){
        case PRESET_APEX:
            s->layout_style=LAYOUT_TOPBAR;
            s->box_style=4;
            s->backdrop_style=BACKDROP_GLASS;
            s->theme_selection=6;
            break;
        case PRESET_PILL:
            s->layout_style=LAYOUT_ISLAND;
            s->box_style=3;
            s->backdrop_style=BACKDROP_GLASS;
            s->theme_selection=6;
            break;
        case PRESET_OCTAGON:
            s->layout_style=LAYOUT_TOPBAR;
            s->box_style=4;
            s->backdrop_style=BACKDROP_OPAQUE;
            s->theme_selection=6;
            break;
        case PRESET_GLASS:
            s->layout_style=LAYOUT_ISLAND;
            s->box_style=0;
            s->backdrop_style=BACKDROP_GLASS;
            s->theme_selection=6;
            break;
        case PRESET_CLASSIC:
            s->layout_style=LAYOUT_CLASSIC;
            s->box_style=0;
            s->backdrop_style=BACKDROP_OPAQUE;
            s->theme_selection=1;
            break;
        case PRESET_SIDEBLADE:
            s->layout_style=LAYOUT_SIDEBLADE;
            s->box_style=0;
            s->backdrop_style=BACKDROP_GLASS;
            s->theme_selection=6;
            break;
        case PRESET_BOTTOMDOCK:
            s->layout_style=LAYOUT_BOTTOMDOCK;
            s->box_style=3;
            s->backdrop_style=BACKDROP_GLASS;
            s->theme_selection=6;
            break;
        case PRESET_BENTO:
            s->layout_style=LAYOUT_BENTO;
            s->box_style=0;
            s->backdrop_style=BACKDROP_GLASS;
            s->theme_selection=6;
            break;
        case PRESET_BROADCAST:
            s->layout_style=LAYOUT_BROADCAST;
            s->box_style=1;
            s->backdrop_style=BACKDROP_OPAQUE;
            s->theme_selection=6;
            break;
        case PRESET_OCTAGON_HUB:
            s->layout_style=LAYOUT_OCTAGON;
            s->box_style=4;
            s->backdrop_style=BACKDROP_GLASS;
            s->theme_selection=6;
            break;
        case PRESET_APEX_DROP:
            s->layout_style=LAYOUT_APEX_DROP;
            s->box_style=0;
            s->backdrop_style=BACKDROP_GLASS;
            s->theme_selection=6;
            break;
        case PRESET_CORNER_FLYOUT:
            s->layout_style=LAYOUT_CORNER_FLYOUT;
            s->box_style=0;
            s->backdrop_style=BACKDROP_GLASS;
            s->theme_selection=6;
            break;
        case PRESET_TOP_BENTO:
            s->layout_style=LAYOUT_TOP_BENTO;
            s->box_style=0;
            s->backdrop_style=BACKDROP_GLASS;
            s->theme_selection=6;
            break;
        case PRESET_DYNAMIC_PILL:
            s->layout_style=LAYOUT_DYNAMIC_PILL;
            s->box_style=3;
            s->backdrop_style=BACKDROP_GLASS;
            s->theme_selection=6;
            break;
        default:break;
    }
}
static inline int menu_is_modern_ui(int layout_style){
    return layout_style==LAYOUT_APEX_DROP||layout_style==LAYOUT_CORNER_FLYOUT||layout_style==LAYOUT_TOP_BENTO||layout_style==LAYOUT_DYNAMIC_PILL;
}
static int next_layout_for_style(int current,int backwards){
    static const int modern_order[]={LAYOUT_DYNAMIC_PILL,LAYOUT_APEX_DROP,LAYOUT_TOP_BENTO,LAYOUT_CORNER_FLYOUT};
    static const int classic_order[]={LAYOUT_CLASSIC,LAYOUT_TOPBAR,LAYOUT_ISLAND,LAYOUT_SIDEBLADE,LAYOUT_BOTTOMDOCK,LAYOUT_BENTO,LAYOUT_BROADCAST,LAYOUT_OCTAGON};
    const int *order=menu_is_modern_ui(current)?modern_order:classic_order;
    int count=menu_is_modern_ui(current)?(int)(sizeof(modern_order)/sizeof(modern_order[0])):(int)(sizeof(classic_order)/sizeof(classic_order[0]));
    for(int i=0;i<count;++i)if(order[i]==current)return order[(i+(backwards?count-1:1))%count];
    return backwards?order[count-1]:order[0];
}
static int next_visible_preset_for_style(int current,int layout_style,int backwards){
    static const int modern_order[]={PRESET_DYNAMIC_PILL,PRESET_APEX_DROP,PRESET_TOP_BENTO,PRESET_CORNER_FLYOUT};
    static const int classic_order[]={PRESET_CLASSIC,PRESET_APEX,PRESET_PILL,PRESET_OCTAGON,PRESET_GLASS,PRESET_SIDEBLADE,PRESET_BOTTOMDOCK,PRESET_BENTO,PRESET_BROADCAST,PRESET_OCTAGON_HUB};
    const int *order=menu_is_modern_ui(layout_style)?modern_order:classic_order;
    int count=menu_is_modern_ui(layout_style)?(int)(sizeof(modern_order)/sizeof(modern_order[0])):(int)(sizeof(classic_order)/sizeof(classic_order[0]));
    for(int i=0;i<count;++i)if(order[i]==current)return order[(i+(backwards?count-1:1))%count];
    return backwards?order[count-1]:order[0];
}
static int menu_scroll_page(int page){return page==PAGE_LOBBY||page==PAGE_STARTUP||menu_setting_page(page)||page==PAGE_CHEATS||page==PAGE_FIGHTER_STATS||page==PAGE_KEYBINDS||page==PAGE_THEME||page==PAGE_PHOTO||page==PAGE_PHOTO_CONTROLS||page==PAGE_PHOTO_EFFECTS||page==PAGE_PHOTO_WATERMARK||page==PAGE_PERFORMANCE||page==PAGE_FAVORITE_SEARCH;}
static int menu_rows(const MenuState *s) {
    if(s->page==PAGE_MAIN&&s->layout_style!=LAYOUT_CLASSIC)return topbar_tab_rows_for(s);
    if(s->page==PAGE_FAVORITE_SEARCH){int ids[FAV_CATALOG_COUNT];return 3+fav_filter_items(s->fav_search_category,s->fav_search_query,ids,FAV_CATALOG_COUNT);}
    return s->page==PAGE_FIGHT_REPORT?4:s->page==PAGE_LOBBY_HOME?8:s->page==PAGE_STREAM_PRESETS?5:s->page==PAGE_HOST_FIGHT?7:s->page==PAGE_LOBBY?8+s->lobby_room_count:s->page==PAGE_LOBBY_ACCOUNT?3:s->page==PAGE_WELCOME?1:s->page==PAGE_STARTUP?3:s->page==PAGE_STARTUP_CONFIRM||s->page==PAGE_AVATAR_REPAIR||s->page==PAGE_AVATAR_ALWAYS?2:s->page==PAGE_PERFORMANCE?PERF_ROWS:s->page==PAGE_PERFORMANCE_RESTART||s->page==PAGE_PERFORMANCE_DISCARD?2:s->page==PAGE_PHOTO_EFFECTS?FX_ROWS:s->page==PAGE_PHOTO_WATERMARK?MARK_ROWS:s->page==PAGE_PHOTO?13:s->page==PAGE_PHOTO_CONTROLS?12:s->page==PAGE_SETTINGS_HOME?7:s->page==PAGE_APPEARANCE?11:s->page==PAGE_CONTROLS?5:s->page==PAGE_GAME_SETTINGS?(
#ifdef UFC4_OVERLAY
8
#else
27
#endif
):s->page==PAGE_TOOLS?(
#ifdef UFC4_OVERLAY
7
#else
9
#endif
):s->page==PAGE_EXPERIMENTAL?(
#ifdef UFC4_OVERLAY
2
#else
3
#endif
):s->page==PAGE_KEYBINDS?(BIND_COUNT+1):s->page==PAGE_BINDING?5:s->page==PAGE_THEME?7:s->page==PAGE_MAIN?MAIN_COUNT:s->page==PAGE_SETTINGS?SETTING_COUNT:s->page==PAGE_FIGHTER_STATS?(s->stat_category==0?10:(3+menu_stat_cat_count(s->stat_category))):s->page==PAGE_CHEATS?(
#ifdef UFC4_OVERLAY
5
#else
15
#endif
):s->page==PAGE_BACKUPS?3:s->page==PAGE_GAME_ICONS?5:s->shutdown_countdown?1:2;
}
static int lobby_grid_columns(const MenuState *s){return s->online_takeover&&s->lobby_columns>=3?s->lobby_columns:2;}
static int lobby_columns_for_viewport(uint32_t width){return width>=2200?4:width>=1700?3:2;}
static int lobby_visible_rooms(const MenuState *s){int limit=s->online_takeover&&lobby_grid_columns(s)==2?2:lobby_grid_columns(s)*2;return s->lobby_room_count<limit?s->lobby_room_count:limit;}
static int lobby_cards_bottom(const MenuState *s){int rooms=lobby_visible_rooms(s),columns=lobby_grid_columns(s);if(s->online_takeover)return 328+226+214;if(!rooms)return 488;return 328+((rooms+columns-1)/columns-1)*226+214;}
static int menu_visible_rows(const MenuState *s){int count=menu_rows(s);if(menu_modern_settings_page(s)&&menu_is_top_edge_layout(s))return count<7?count:7;if(s->page==PAGE_FIGHT_REPORT||menu_modern_settings_page(s))return count<9?count:9;if(menu_modern_dialog_page(s))return count;int capacity=s->page==PAGE_LOBBY?8+lobby_visible_rooms(s):s->window_size==2?12:s->window_size==1?9:6;return count<capacity?count:capacity;}
static inline uint32_t menu_canvas_width(const MenuState *s){
    if(s->page==PAGE_LOBBY_HOME||s->page==PAGE_STREAM_PRESETS||s->page==PAGE_HOST_FIGHT)return 1760u;
    if(s->page==PAGE_LOBBY)return (lobby_grid_columns(s)==4?1760u:lobby_grid_columns(s)==3?1200u:840u);
    if(s->page==PAGE_MAIN&&menu_is_top_edge_layout(s)){
        if(s->topbar_tab==TOPBAR_SETTINGS)return 1060u;
        if(s->layout_style==LAYOUT_APEX_DROP)return 1120u;
        if(s->layout_style==LAYOUT_CORNER_FLYOUT)return (s->topbar_tab==TOPBAR_CHEATS&&s->cheats_subtab>0)?960u:480u;
        if(s->layout_style==LAYOUT_TOP_BENTO)return 980u;
        return 960u;
    }
    if(menu_modern_settings_page(s)&&menu_is_top_edge_layout(s)){
        if(s->page==PAGE_APPEARANCE||s->page==PAGE_CONTROLS||s->page==PAGE_GAME_SETTINGS||s->page==PAGE_TOOLS)return 1060u;
        if(s->layout_style==LAYOUT_APEX_DROP)return 1120u;
        if(s->layout_style==LAYOUT_CORNER_FLYOUT)return s->page==PAGE_FIGHTER_STATS?960u:480u;
        if(s->layout_style==LAYOUT_TOP_BENTO)return 980u;
        return 960u;
    }
    if(s->page==PAGE_FIGHT_REPORT||menu_modern_settings_page(s)||menu_modern_dialog_page(s)||menu_modern_welcome_page(s))return 900u;
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_TOPBAR)return 1280u;
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_ISLAND)return 880u;
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_SIDEBLADE)return 620u;
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_BOTTOMDOCK)return 900u;
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_BENTO)return 940u;
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_BROADCAST)return 580u;
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_OCTAGON)return 840u;
    return MENU_BASE_WIDTH;
}
static uint32_t menu_canvas_height(const MenuState *s){
    if(s->page==PAGE_LOBBY_HOME||s->page==PAGE_STREAM_PRESETS||s->page==PAGE_HOST_FIGHT)return 918u;
    if(s->page==PAGE_LOBBY){uint32_t height=(uint32_t)lobby_cards_bottom(s)+150u;return height<555u?555u:height;}
    if(s->page==PAGE_FIGHT_REPORT)return 610u;
    if(s->page==PAGE_MAIN&&menu_is_top_edge_layout(s)&&s->topbar_tab==TOPBAR_SETTINGS){
        int cnt=topbar_settings_count(s);
        uint32_t rows=(uint32_t)((cnt+1)/2);
        uint32_t h=cnt>14?(256u+rows*39u):(298u+((uint32_t)((cnt+2)/2))*52u);
        return h>740u?740u:h;
    }
    if(s->page==PAGE_MAIN&&menu_is_top_edge_layout(s)&&s->topbar_tab==TOPBAR_CHEATS){
#ifndef UFC4_OVERLAY
        if(s->cheats_subtab==0)return 276u;
        if(s->cheats_subtab==1)return 192u+3u*72u;
        int rows=(menu_stat_cat_count(s->cheats_subtab-1)+2)/3;
        return 238u+(uint32_t)rows*72u;
#endif
    }
    if(s->page==PAGE_FIGHTER_STATS&&menu_is_top_edge_layout(s)){
        int rows=(menu_stat_cat_count(s->stat_category)+2)/3;
        return 196u+(uint32_t)rows*72u;
    }
    if(menu_modern_settings_page(s)&&menu_is_top_edge_layout(s)){
        if(s->page==PAGE_APPEARANCE||s->page==PAGE_CONTROLS||s->page==PAGE_GAME_SETTINGS||s->page==PAGE_TOOLS){
            int cnt=menu_rows(s),rows=(cnt+1)/2;
            uint32_t h=cnt>14?(220u+(uint32_t)rows*39u):(280u+(uint32_t)rows*58u);
            return h>740u?740u:h;
        }
        uint32_t vis=(uint32_t)(menu_visible_rows(s)<7?menu_visible_rows(s):7);return 154u+vis*42u;
    }
    if(menu_modern_settings_page(s))return 196u+(uint32_t)menu_visible_rows(s)*48u;
    if(menu_modern_dialog_page(s))return 510u;
    if(menu_modern_welcome_page(s))return 660u;
    if(s->page==PAGE_MAIN&&s->layout_style!=LAYOUT_CLASSIC&&s->topbar_tab==TOPBAR_PHOTO){
        uint32_t count=(uint32_t)topbar_tab_rows_for(s);
        if(s->layout_style==LAYOUT_DYNAMIC_PILL)return 168u+((count+1)/2)*47u;
        if(s->layout_style==LAYOUT_APEX_DROP)return 192u+((count+1)/2)*50u;
        if(s->layout_style==LAYOUT_CORNER_FLYOUT)return 240u+count*46u;
        if(s->layout_style==LAYOUT_TOP_BENTO)return 200u+count*46u;
        return 250u+count*50u;
    }
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_TOPBAR)return 480u;
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_ISLAND)return 450u;
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_SIDEBLADE)return 470u;
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_BOTTOMDOCK)return 460u;
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_BENTO)return 480u;
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_BROADCAST)return 420u;
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_OCTAGON)return 440u;
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_APEX_DROP){uint32_t r=(uint32_t)((topbar_tab_rows_for(s)+1)/2);return 132u+r*50u;}
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_CORNER_FLYOUT)return 470u;
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_TOP_BENTO)return 390u;
    if(s->page==PAGE_MAIN&&s->layout_style==LAYOUT_DYNAMIC_PILL){uint32_t r=(uint32_t)((topbar_tab_rows_for(s)+1)/2);return 156u+r*47u;}
    int rows=menu_visible_rows(s);
    return MENU_BASE_HEIGHT+(s->page==PAGE_WELCOME?150:s->page==PAGE_LOBBY_ACCOUNT?100:s->page==PAGE_MAIN?54:s->page==PAGE_SETTINGS_HOME?42:0)+(menu_scroll_page(s->page)&&rows>6?(uint32_t)(rows-6)*32:0);
}
static int menu_first_row(const MenuState *s){
    if(s->page==PAGE_LOBBY){
        if(s->selection<4||s->selection>=4+s->lobby_room_count)return 4;
        if(lobby_grid_columns(s)>=3){int page_size=lobby_grid_columns(s)*2,first=4+((s->selection-4)/page_size)*page_size,tail=4+s->lobby_room_count;if(first+page_size>tail&&tail>4+page_size)first=tail-page_size;return first;}
        int first=4+((s->selection-4)/4)*4;
        int remaining=4+s->lobby_room_count-first;
        if(remaining==2&&first>=6)first-=2;
        return first;
    }
    int visible=menu_visible_rows(s);return menu_scroll_page(s->page)&&s->selection>=visible?s->selection-visible+1:0;
}
static void menu_cancel_shutdown(MenuState *s) {
    s->shutdown_holding=0;s->shutdown_countdown=0;s->shutdown_progress=0;
    s->shutdown_hold_since=0;s->shutdown_countdown_since=0;s->shutdown_seconds=0;
}
static void menu_show(MenuState *s) {
    s->visible=1;s->page=PAGE_MAIN;s->armed=0;s->online_takeover=0;s->lobby_columns=0;s->lobby_from_main=0;s->hud_preview_mode=0;
    if(s->layout_style!=LAYOUT_CLASSIC){
        if(s->topbar_tab<0||s->topbar_tab>=TOPBAR_COUNT)s->topbar_tab=TOPBAR_QUICK;
        int rows=topbar_tab_rows_for(s);
        if(s->selection<0||s->selection>=rows)s->selection=0;
        /* Pinned favorites follow the five quick actions on the Quick tab. */
        if(s->open_favorites_first){s->topbar_tab=TOPBAR_QUICK;s->selection=s->favorite_count?5:0;}
    }else{
        s->selection=MAIN_RESUME;
    }
    s->capturing=0;s->key_capturing=0;s->capture_error=0;
    menu_cancel_shutdown(s);
}
static int menu_close(MenuState *s,int action) {
    s->visible=0;s->draining=1;s->armed=0;s->capturing=0;s->key_capturing=0;s->online_takeover=0;s->lobby_columns=0;s->lobby_from_main=0;s->hud_preview_mode=0;menu_cancel_shutdown(s);return action;
}
static void menu_open_lobby(MenuState *s,int from_main,uint32_t viewport_width){
#if !UFC6_ENABLE_LOBBY
    (void)s;(void)from_main;(void)viewport_width;return;
#else
    s->page=PAGE_LOBBY_HOME;s->selection=0;s->armed=0;
    s->online_takeover=1;s->lobby_from_main=from_main;s->lobby_columns=lobby_columns_for_viewport(viewport_width);
#endif
}
static int menu_tick(MenuState *s,uint32_t buttons,uint64_t now,int foreground) {
    int chord=(buttons&menu_shortcut(s))==menu_shortcut(s);
    if(!foreground) {
        s->chord_since=0;s->chord_latched=chord;
        if(s->capturing){s->capture_ready=0;s->capture_mask=0;s->capture_since=0;}
        if(s->shutdown_holding||s->shutdown_countdown){menu_cancel_shutdown(s);s->selection=0;s->armed=0;return MENU_CHANGED;}
        return MENU_NONE;
    }
    if(menu_power_page(s)&&(s->shutdown_holding||s->shutdown_countdown)) {
        if(buttons&PAD_B){menu_cancel_shutdown(s);s->selection=menu_power_selection(s);s->page=PAGE_MAIN;s->armed=0;return MENU_CHANGED;}
        if(s->shutdown_countdown) {
            uint64_t elapsed=now-s->shutdown_countdown_since;
            if(elapsed>=10000)return menu_close(s,s->page==PAGE_REBOOT?MENU_REBOOT:MENU_SHUTDOWN);
            s->shutdown_seconds=10-(int)(elapsed/1000);
            if(!buttons)s->armed=1;
            return MENU_CHANGED;
        }
        if(!(buttons&PAD_A)){menu_cancel_shutdown(s);return MENU_CHANGED;}
        if(!s->shutdown_hold_since)s->shutdown_hold_since=now;
        uint64_t elapsed=now-s->shutdown_hold_since;
        s->shutdown_progress=elapsed>=3000?3000:(int)elapsed;
        if(elapsed>=3000){
            s->shutdown_holding=0;s->shutdown_countdown=1;s->shutdown_countdown_since=now;
            s->shutdown_seconds=10;s->selection=0;s->armed=0;
        }
        return MENU_CHANGED;
    }
    if(s->key_capturing)return MENU_NONE;
    if(s->capturing) {
        if(!s->capture_ready){if(!buttons)s->capture_ready=1;return MENU_NONE;}
        if(buttons) {
            if(!s->capture_mask)s->capture_since=now;
            s->capture_mask|=buttons&SHORTCUT_BUTTONS;
            return MENU_NONE;
        }
        if(s->capture_mask) {
            uint32_t mask=s->capture_mask;s->capture_mask=0;
            if(mask==PAD_B){s->capturing=0;s->armed=0;return MENU_CHANGED;}
            if(menu_valid_shortcut(mask)&&now-s->capture_since>=300) {
                if(!s->capture_target)s->open_chord=mask;s->assigned_chord=mask;s->capturing=0;s->armed=0;s->chord_since=0;s->chord_latched=0;
                return s->capture_target?MENU_BIND_PAD_CHANGED:MENU_SHORTCUT_CHANGED;
            }
            s->capture_error=1;return MENU_CHANGED;
        }
        return MENU_NONE;
    }
    if(!chord){s->chord_since=0;s->chord_latched=0;}
    else if(!s->chord_latched) {
        if(!s->chord_since)s->chord_since=now;
        if(now-s->chord_since>=800) {
            s->chord_latched=1;
            if(!s->visible&&!s->draining){menu_show(s);return MENU_OPEN;}
        }
    }
    if(s->visible&&!buttons)s->armed=1;
    if(s->draining&&!buttons)s->draining=0;
    return MENU_NONE;
}
/* The account page opens from the lobby and from Settings; go back to whichever it was. */
static int menu_account_back(MenuState *s){
    if(s->account_from_lobby){s->page=PAGE_LOBBY;s->selection=6+s->lobby_room_count;}
    else{s->page=PAGE_SETTINGS_HOME;s->selection=5;}
    s->armed=0;return MENU_CHANGED;
}
static int menu_execute_favorite_item(MenuState *s,int id){
    s->armed=0;
    switch(id){
        case FAV_SCREENSHOT: return MENU_SCREENSHOT;
        case FAV_FIGHT_REPORT: s->page=PAGE_FIGHT_REPORT;s->selection=0;return MENU_FIGHT_REPORT_OPEN;
        case FAV_RESTART: s->page=PAGE_RESTART;s->selection=0;return MENU_CHANGED;
        case FAV_QUIT: s->page=PAGE_QUIT;s->selection=0;return MENU_CHANGED;
        case FAV_STAMINA: return MENU_CHEAT_STAMINA;
        case FAV_NO_DAMAGE: return MENU_CHEAT_HEALTH;
        case FAV_NEXT_HIT_KO: return MENU_NEXT_HIT_KO;
        case FAV_CAREER_CHEATS: if(menu_is_top_edge_layout(s)){s->page=PAGE_MAIN;s->topbar_tab=TOPBAR_CHEATS;s->cheats_subtab=1;s->selection=0;}else{s->page=PAGE_FIGHTER_STATS;s->stat_category=0;s->selection=0;}return MENU_CHANGED;
        case FAV_SAVE_BACKUPS: s->page=PAGE_BACKUPS;s->selection=0;return MENU_BACKUP_OPEN;
        case FAV_PHOTO_ENTER: s->page=PAGE_PHOTO;s->selection=0;return MENU_CHANGED;
        case FAV_PHOTO_FREEZE: return MENU_PHOTO_FREEZE;
        case FAV_PHOTO_FX: s->page=PAGE_PHOTO_EFFECTS;s->selection=0;return MENU_CHANGED;
        case FAV_PHOTO_WATERMARK: s->page=PAGE_PHOTO_WATERMARK;s->selection=0;return MENU_CHANGED;
        case FAV_FPV_CAMERA: s->fpv_mode=(s->fpv_mode+1)%5;return MENU_FPV_CAMERA_CHANGED;
        case FAV_APPEARANCE: if(menu_is_top_edge_layout(s)){s->page=PAGE_MAIN;s->topbar_tab=TOPBAR_SETTINGS;s->settings_subtab=0;s->selection=0;}else{s->page=PAGE_APPEARANCE;s->selection=0;}return MENU_CHANGED;
        case FAV_CONTROLS: if(menu_is_top_edge_layout(s)){s->page=PAGE_MAIN;s->topbar_tab=TOPBAR_SETTINGS;s->settings_subtab=1;s->selection=0;}else{s->page=PAGE_CONTROLS;s->selection=0;}return MENU_CHANGED;
        case FAV_GAME_SETTINGS: if(menu_is_top_edge_layout(s)){s->page=PAGE_MAIN;s->topbar_tab=TOPBAR_SETTINGS;s->settings_subtab=2;s->selection=0;}else{s->page=PAGE_GAME_SETTINGS;s->selection=0;}return MENU_CHANGED;
        case FAV_PERFORMANCE: s->page=PAGE_PERFORMANCE;s->selection=0;return MENU_PERFORMANCE_OPEN;
        case FAV_TOOLS: if(menu_is_top_edge_layout(s)){s->page=PAGE_MAIN;s->topbar_tab=TOPBAR_SETTINGS;s->settings_subtab=3;s->selection=0;}else{s->page=PAGE_TOOLS;s->selection=0;}return MENU_CHANGED;
        case FAV_PARSECTAGON_WEB: return MENU_OPEN_PARSECTAGON;
        case FAV_DISCORD: return MENU_OPEN_DISCORD;
        case FAV_GITHUB: return MENU_OPEN_GITHUB;
        default: return MENU_NONE;
    }
}
static int menu_button(MenuState *s,uint32_t button,int down) {
    if(!s->visible||!s->armed||!down||s->capturing)return MENU_NONE;
    if(s->hud_preview_mode==1){
        if(button==PAD_STICK_LEFT)button=PAD_LEFT;
        else if(button==PAD_STICK_RIGHT)button=PAD_RIGHT;
        else if(button==PAD_STICK_UP)button=PAD_UP;
        else if(button==PAD_STICK_DOWN)button=PAD_DOWN;
        if(button==PAD_LEFT||button==PAD_RIGHT||button==PAD_LB||button==PAD_RB){
            int dir=(button==PAD_LEFT||button==PAD_LB)?-1:1;
            s->photo_hud_style=(s->photo_hud_style+(dir<0?4:1))%5;
            return MENU_FPV_TUNE_CHANGED;
        }
        if(button==PAD_UP||button==PAD_DOWN){
            int op=menu_hud_opacity(s)+(button==PAD_UP?5:-5);
            if(op<20)op=20;else if(op>85)op=85;
            s->hud_opacity=op;
            return MENU_FPV_TUNE_CHANGED;
        }
        if(button==PAD_B||button==PAD_A){
            s->hud_preview_mode=0;s->armed=0;
            return MENU_CHANGED;
        }
        return MENU_NONE;
    }
    if(s->hud_preview_mode==2){
        if(button==PAD_STICK_LEFT)button=PAD_LEFT;
        else if(button==PAD_STICK_RIGHT)button=PAD_RIGHT;
        else if(button==PAD_STICK_UP)button=PAD_UP;
        else if(button==PAD_STICK_DOWN)button=PAD_DOWN;
        if(button==PAD_B)return menu_close(s,MENU_RESUME);
        if(button==PAD_X){s->hud_preview_mode=0;s->armed=0;return MENU_CHANGED;}
        if(button==PAD_LB||button==PAD_RB){
            int dir=(button==PAD_LB)?-1:1;
            s->fpv_hud_tab=(s->fpv_hud_tab+3+dir)%3;
            s->fpv_hud_sel=0;
            return MENU_CHANGED;
        }
        if(button==PAD_Y){
            s->fpv_pitch_deg=0;s->fpv_height_offset_cm=0;s->fpv_fwd_offset_cm=0;
            return MENU_FPV_TUNE_CHANGED;
        }
        int tab=(s->fpv_hud_tab>=0&&s->fpv_hud_tab<3)?s->fpv_hud_tab:0;
        int count=4;
        if(button==PAD_UP||button==PAD_DOWN){
            int dir=(button==PAD_UP)?-1:1;
            s->fpv_hud_sel=(s->fpv_hud_sel+count+dir)%count;
            return MENU_CHANGED;
        }
        if(button==PAD_LEFT||button==PAD_RIGHT||button==PAD_A){
            int dir=(button==PAD_LEFT)?-1:1;
            int sel=(s->fpv_hud_sel>=0&&s->fpv_hud_sel<count)?s->fpv_hud_sel:0;
            if(tab==0){
                if(sel==0){s->fpv_fwd_offset_cm+=dir*5;if(s->fpv_fwd_offset_cm<-150)s->fpv_fwd_offset_cm=-150;if(s->fpv_fwd_offset_cm>80)s->fpv_fwd_offset_cm=80;return MENU_FPV_TUNE_CHANGED;}
                if(sel==1){s->fpv_height_offset_cm+=dir*5;if(s->fpv_height_offset_cm<-40)s->fpv_height_offset_cm=-40;if(s->fpv_height_offset_cm>40)s->fpv_height_offset_cm=40;return MENU_FPV_TUNE_CHANGED;}
                if(sel==2){int v=(s->fpv_fov_deg>=60&&s->fpv_fov_deg<=110)?s->fpv_fov_deg:90;v+=dir*5;if(v<60)v=60;if(v>110)v=110;s->fpv_fov_deg=v;return MENU_FPV_TUNE_CHANGED;}
                s->fpv_pitch_deg+=dir*5;if(s->fpv_pitch_deg<-45)s->fpv_pitch_deg=-45;if(s->fpv_pitch_deg>45)s->fpv_pitch_deg=45;return MENU_FPV_TUNE_CHANGED;
            }
            if(tab==1){
                if(sel==0){s->fpv_mode=(s->fpv_mode+(dir<0?4:1))%5;return MENU_FPV_CAMERA_CHANGED;}
                if(sel==1){s->fpv_head_feel=(s->fpv_head_feel+(dir<0?2:1))%3;return MENU_FPV_TUNE_CHANGED;}
                if(sel==2){s->fpv_hide_head=!s->fpv_hide_head;return MENU_FPV_TUNE_CHANGED;}
                int g=(s->fpv_grapple_cm<0)?0:(s->fpv_grapple_cm==0?65:s->fpv_grapple_cm);g+=dir*5;if(g<45)g=-1;else if(g>100)g=100;s->fpv_grapple_cm=g;return MENU_FPV_TUNE_CHANGED;
            }
            if(sel==0){s->fpv_hud_style=(s->fpv_hud_style+(dir<0?3:1))%4;s->fpv_hud_ghost=0;return MENU_FPV_TUNE_CHANGED;}
            if(sel==1){int op=menu_hud_opacity(s)+dir*5;if(op<20)op=85;else if(op>85)op=20;s->hud_opacity=op;return MENU_FPV_TUNE_CHANGED;}
            if(sel==2){s->fpv_show_cage=!s->fpv_show_cage;return MENU_FPV_TUNE_CHANGED;}
            s->fpv_hud_pin=!s->fpv_hud_pin;return MENU_FPV_TUNE_CHANGED;
        }
        return MENU_NONE;
    }
    if(button==PAD_B) {
        if(s->page==PAGE_WELCOME){s->page=PAGE_MAIN;s->selection=MAIN_RESUME;s->armed=0;return MENU_WELCOME_DONE;}
        if(s->page==PAGE_STARTUP_CONFIRM){s->page=PAGE_STARTUP;s->selection=s->startup_patch_enable?0:1;s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_AVATAR_REPAIR){menu_return_setting(s,SETTING_AVATAR_REPAIR);s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_AVATAR_ALWAYS){menu_return_setting(s,SETTING_AVATAR_ALWAYS);s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_STARTUP){menu_return_setting(s,SETTING_STARTUP_PATCH);return MENU_CHANGED;}
        if(s->page==PAGE_EXPERIMENTAL){menu_return_setting(s,SETTING_EXPERIMENTAL);s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_PERFORMANCE_RESTART||s->page==PAGE_PERFORMANCE_DISCARD){int page=s->page;s->page=PAGE_PERFORMANCE;s->selection=page==PAGE_PERFORMANCE_RESTART?PERF_RESTART:PERF_BACK;s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_PERFORMANCE){s->page=s->performance_dirty?PAGE_PERFORMANCE_DISCARD:PAGE_SETTINGS_HOME;s->selection=s->performance_dirty?0:4;s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_PHOTO_EFFECTS||s->page==PAGE_PHOTO_WATERMARK){int page=s->page;s->page=PAGE_PHOTO;s->selection=page==PAGE_PHOTO_EFFECTS?9:10;s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_PHOTO_CONTROLS){s->page=PAGE_PHOTO;s->selection=8;s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_PHOTO){s->page=PAGE_MAIN;s->selection=MAIN_PHOTO;if(s->layout_style!=LAYOUT_CLASSIC){s->topbar_tab=TOPBAR_PHOTO;s->selection=0;}s->armed=0;return MENU_CHANGED;}
        if(menu_setting_page(s->page)&&s->page!=PAGE_SETTINGS){if(s->layout_style!=LAYOUT_CLASSIC&&menu_is_top_edge_layout(s)){s->page=PAGE_MAIN;s->topbar_tab=TOPBAR_SETTINGS;s->selection=0;}else{int page=s->page;s->page=PAGE_SETTINGS_HOME;s->selection=page-PAGE_APPEARANCE;}s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_SETTINGS_HOME){if(s->online_takeover){s->page=PAGE_LOBBY_HOME;s->selection=6;s->armed=0;return MENU_CHANGED;}s->page=PAGE_MAIN;s->selection=MAIN_SETTINGS;if(s->layout_style!=LAYOUT_CLASSIC){s->topbar_tab=TOPBAR_SETTINGS;s->selection=0;}s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_BINDING){s->page=PAGE_KEYBINDS;s->selection=s->binding_action;s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_KEYBINDS||s->page==PAGE_THEME){int id=s->page==PAGE_KEYBINDS?SETTING_KEYBINDS:SETTING_THEME;menu_return_setting(s,id);return MENU_CHANGED;}
        if(s->page==PAGE_FAVORITE_SEARCH){s->page=PAGE_MAIN;if(s->layout_style!=LAYOUT_CLASSIC){s->topbar_tab=TOPBAR_QUICK;s->selection=0;}else s->selection=MAIN_RESUME;s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_FIGHT_REPORT){s->page=PAGE_MAIN;if(s->layout_style!=LAYOUT_CLASSIC){s->topbar_tab=TOPBAR_QUICK;s->selection=4;}else s->selection=MAIN_RESUME;s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_QUIT){s->page=PAGE_MAIN;s->selection=MAIN_QUIT;if(s->layout_style!=LAYOUT_CLASSIC){s->topbar_tab=TOPBAR_QUICK;s->selection=3;}s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_FIGHTER_STATS){if(s->layout_style!=LAYOUT_CLASSIC){s->page=PAGE_MAIN;s->topbar_tab=TOPBAR_CHEATS;s->cheats_subtab=0;s->selection=0;}else{s->page=PAGE_CHEATS;s->selection=12;}s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_BACKUPS){if(menu_is_top_edge_layout(s)){s->page=PAGE_MAIN;s->topbar_tab=TOPBAR_CHEATS;s->cheats_subtab=0;s->selection=3;}else{s->page=PAGE_CHEATS;s->selection=13;}s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_GAME_ICONS_CONFIRM){int from_overlay=s->game_icons_from_overlay_change;s->page=from_overlay?s->game_icons_return_page:PAGE_GAME_ICONS;s->selection=from_overlay?s->game_icons_return_selection:s->game_icons_style;s->game_icons_from_overlay_change=0;s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_GAME_ICONS){menu_return_setting(s,SETTING_GAME_ICONS);return MENU_CHANGED;}
        if(s->page==PAGE_CAREER_ADD){s->page=PAGE_CHEATS;s->selection=menu_career_row(s->career_kind);s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_CHEATS){s->page=PAGE_MAIN;s->selection=MAIN_CHEATS;if(s->layout_style!=LAYOUT_CLASSIC){s->topbar_tab=TOPBAR_CHEATS;s->selection=0;}s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_LOBBY_ACCOUNT)return menu_account_back(s);
        if(s->page==PAGE_STREAM_PRESETS){s->page=PAGE_LOBBY_HOME;s->selection=5;s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_HOST_FIGHT){s->page=PAGE_LOBBY_HOME;s->selection=s->host_mode?2:0;s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_LOBBY){s->page=PAGE_LOBBY_HOME;s->selection=4;s->armed=0;return MENU_CHANGED;}
        if(s->page==PAGE_LOBBY_HOME){if(s->online_takeover&&!s->lobby_from_main)return menu_close(s,MENU_RESUME);s->page=PAGE_MAIN;s->selection=MAIN_LOBBY;if(s->layout_style!=LAYOUT_CLASSIC){s->topbar_tab=TOPBAR_LOBBY;s->selection=0;}s->armed=0;s->online_takeover=0;s->lobby_from_main=0;return MENU_CHANGED;}
        if(s->page==PAGE_RESET){menu_return_setting(s,SETTING_RESET);return MENU_CHANGED;}
        if(s->page==PAGE_SCREENSHOT){s->page=PAGE_MAIN;s->selection=MAIN_SCREENSHOT;s->armed=0;return MENU_CHANGED;}
        if(menu_power_page(s)){menu_cancel_shutdown(s);s->selection=menu_power_selection(s);s->page=PAGE_MAIN;s->armed=0;return MENU_CHANGED;}
        if(s->page!=PAGE_MAIN){s->selection=s->page==PAGE_RESTART?MAIN_RESTART:MAIN_SETTINGS;s->page=PAGE_MAIN;s->armed=0;return MENU_CHANGED;}
        return menu_close(s,MENU_RESUME);
    }
    if(s->page==PAGE_WELCOME&&button==PAD_A){s->page=PAGE_MAIN;s->selection=MAIN_RESUME;s->armed=0;return MENU_WELCOME_DONE;}
    if(s->page==PAGE_LOBBY_HOME){
        if(button==PAD_A){
            if(s->selection==0||s->selection==2){s->host_mode=(s->selection==2);s->page=PAGE_HOST_FIGHT;s->selection=5;return MENU_CHANGED;}
            if(s->selection==1||s->selection==3||s->selection==4){s->lobby_mode=s->selection==1?2:s->selection==3?1:0;s->page=PAGE_LOBBY;s->selection=1;return MENU_LOBBY_FILTER_CHANGED;}
            if(s->selection==5){s->page=PAGE_STREAM_PRESETS;s->selection=0;return MENU_CHANGED;}
            if(s->selection==6){s->page=PAGE_SETTINGS_HOME;s->selection=0;return MENU_CHANGED;}
            if(s->online_takeover&&!s->lobby_from_main)return menu_close(s,MENU_RESUME);
            s->page=PAGE_MAIN;s->selection=MAIN_LOBBY;s->online_takeover=0;s->lobby_from_main=0;return MENU_CHANGED;
        }
        if(button==PAD_LEFT||button==PAD_RIGHT){
            if(s->selection<4){int next=s->selection^1;s->selection=next;return MENU_CHANGED;}
            int next=s->selection+(button==PAD_LEFT?-1:1);
            if(next>=4&&next<=7){s->selection=next;return MENU_CHANGED;}
            return MENU_NONE;
        }
        if(button==PAD_UP||button==PAD_DOWN){
            if(s->selection<4){
                int next=s->selection+(button==PAD_UP?-2:2);
                if(next<0)s->selection=4;
                else if(next>=4)s->selection=4;
                else s->selection=next;
                return MENU_CHANGED;
            } else {
                s->selection=button==PAD_UP?2:0;
                return MENU_CHANGED;
            }
        }
        return MENU_NONE;
    }
    if(s->page==PAGE_STREAM_PRESETS){
        if(button==PAD_A){
            if(s->selection==4){s->page=PAGE_LOBBY_HOME;s->selection=5;return MENU_CHANGED;}
            return MENU_STREAM_PRESET_APPLY;
        }
        if(button==PAD_UP||button==PAD_DOWN){
            int next=(s->selection+(button==PAD_UP?4:1))%5;
            s->selection=next;return MENU_CHANGED;
        }
        return MENU_NONE;
    }
    if(s->page==PAGE_HOST_FIGHT){
        if(button==PAD_A){
            if(s->selection==0){s->host_mode=!s->host_mode;return MENU_CHANGED;}
            if(s->selection==1){s->host_region=(s->host_region+1)%3;return MENU_CHANGED;}
            if(s->selection==2){s->host_preset=(s->host_preset+1)%3;return MENU_CHANGED;}
            if(s->selection==3){s->host_rounds=!s->host_rounds;return MENU_CHANGED;}
            if(s->selection==4){s->host_note_index=(s->host_note_index+1)%3;return MENU_CHANGED;}
            if(s->selection==5)return MENU_HOST_ROOM_PUBLISH;
            s->page=PAGE_LOBBY_HOME;s->selection=s->host_mode?2:0;return MENU_CHANGED;
        }
        if(button==PAD_LEFT||button==PAD_RIGHT){
            int dir=(button==PAD_LEFT?-1:1);
            if(s->selection==0){s->host_mode=!s->host_mode;return MENU_CHANGED;}
            if(s->selection==1){s->host_region=(s->host_region+(dir<0?2:1))%3;return MENU_CHANGED;}
            if(s->selection==2){s->host_preset=(s->host_preset+(dir<0?2:1))%3;return MENU_CHANGED;}
            if(s->selection==3){s->host_rounds=!s->host_rounds;return MENU_CHANGED;}
            if(s->selection==4){s->host_note_index=(s->host_note_index+(dir<0?2:1))%3;return MENU_CHANGED;}
            return MENU_NONE;
        }
        if(button==PAD_UP||button==PAD_DOWN){
            int next=(s->selection+(button==PAD_UP?6:1))%7;
            s->selection=next;return MENU_CHANGED;
        }
        return MENU_NONE;
    }
    if(s->page==PAGE_LOBBY){
        int rooms=s->lobby_room_count,first=4,last=first+rooms-1,refresh=first+rooms,export=refresh+1,account=refresh+2,back=refresh+3;
        int columns=lobby_grid_columns(s);
        if(button==PAD_A){
            if(s->selection==0||(s->selection>=first&&s->selection<=last))return MENU_LOBBY_OPEN_ROOM;
            if(s->selection>=1&&s->selection<=3){
                int *value=s->selection==1?&s->lobby_region:s->selection==2?&s->lobby_rank:&s->lobby_mode;
                int size=s->selection==1?4:s->selection==2?8:3;*value=(*value+1)%size;return MENU_LOBBY_FILTER_CHANGED;
            }
            if(s->selection==refresh)return MENU_LOBBY_REFRESH;
            if(s->selection==export)return MENU_FIGHT_EXPORT;
            if(s->selection==account){s->page=PAGE_LOBBY_ACCOUNT;s->selection=0;s->account_from_lobby=1;return MENU_CHANGED;}
            s->page=PAGE_LOBBY_HOME;s->selection=4;s->armed=0;return MENU_CHANGED;
        }
        if(button==PAD_LEFT||button==PAD_RIGHT){
            if(s->selection>=1&&s->selection<=3){
                int *value=s->selection==1?&s->lobby_region:s->selection==2?&s->lobby_rank:&s->lobby_mode;
                int size=s->selection==1?4:s->selection==2?8:3;*value=(*value+(button==PAD_LEFT?size-1:1))%size;return MENU_LOBBY_FILTER_CHANGED;
            }
            if(s->selection>=first&&s->selection<=last){int next=s->selection+(button==PAD_LEFT?-1:1);
                if(next>=first&&next<=last&&(next-first)/columns==(s->selection-first)/columns){s->selection=next;return MENU_CHANGED;}}
            else if(s->selection>=refresh&&s->selection<=back){int next=s->selection+(button==PAD_LEFT?-1:1);
                if(next>=refresh&&next<=back){s->selection=next;return MENU_CHANGED;}}
            return MENU_NONE;
        }
        if(button==PAD_DOWN){
            if(s->selection==0)s->selection=1;
            else if(s->selection<3)s->selection++;
            else if(s->selection==3)s->selection=rooms?first:refresh;
            else if(s->selection<=last)s->selection=s->selection+columns<=last?s->selection+columns:refresh+(s->selection-first)%columns;
            else s->selection=s->selection==back?0:s->selection+1;
            return MENU_CHANGED;
        }
        if(button==PAD_UP){
            if(s->selection==0)s->selection=back;
            else if(s->selection<=3)s->selection--;
            else if(s->selection<=last)s->selection=s->selection>=first+columns?s->selection-columns:3;
            else if(s->selection==back)s->selection=account;
            else if(s->selection==account)s->selection=export;
            else if(rooms){int column=s->selection==refresh?0:s->selection==export?1:columns-1;int candidate=last-((last-first)%columns)+column;s->selection=candidate<=last?candidate:last;}
            else s->selection=3;
            return MENU_CHANGED;
        }
    }
    if(s->page==PAGE_LOBBY_ACCOUNT&&button==PAD_A){
        if(s->selection==0)return MENU_LOBBY_LINK;
        if(s->selection==1)return MENU_LOBBY_UNLINK;
        return menu_account_back(s);
    }
    if(s->page==PAGE_MAIN&&s->layout_style!=LAYOUT_CLASSIC){
        if(button==PAD_Y){
            s->page=PAGE_FAVORITE_SEARCH;s->selection=0;s->fav_search_mode=1;s->fav_search_category=FAV_CAT_ALL;s->fav_search_query[0]=0;s->armed=0;return MENU_CHANGED;
        }
        if(button==PAD_X&&s->topbar_tab==TOPBAR_PHOTO&&s->photo_subtab==1){
            if(s->fpv_hud_style<0||s->fpv_hud_style>3)s->fpv_hud_style=0;
            s->fpv_hud_ghost=0;s->hud_preview_mode=2;s->fpv_hud_tab=0;s->fpv_hud_sel=0;s->armed=0;
            return MENU_FPV_TUNE_CHANGED;
        }
        if(button==PAD_LB||button==PAD_RB){
            s->topbar_tab=topbar_next_tab(s->topbar_tab,button==PAD_LB?-1:1);
            s->selection=(s->topbar_tab==TOPBAR_CHEATS&&menu_is_top_edge_layout(s)&&s->cheats_subtab>=2)?2:0;
            return MENU_CHANGED;
        }
        if((button==PAD_LT||button==PAD_RT)&&(menu_is_top_edge_layout(s)||s->topbar_tab==TOPBAR_PHOTO)){
            int dir=(button==PAD_RT)?1:-1;
            if(s->topbar_tab==TOPBAR_PHOTO){s->photo_subtab=s->photo_subtab==1?0:1;s->selection=0;return MENU_CHANGED;}
            if(s->topbar_tab==TOPBAR_SETTINGS){
                s->settings_subtab=(s->settings_subtab+4+dir)%4;
                s->selection=0;return MENU_CHANGED;
            }
#ifndef UFC4_OVERLAY
            if(s->topbar_tab==TOPBAR_CHEATS){
                s->cheats_subtab=(s->cheats_subtab+5+dir)%5;
                s->selection=s->cheats_subtab>=2?2:0;return MENU_CHANGED;
            }
#endif
            return MENU_NONE;
        }
        if(button==PAD_LEFT||button==PAD_RIGHT){
            int dir=(button==PAD_RIGHT)?1:-1;
            if(s->topbar_tab==TOPBAR_SETTINGS&&menu_is_top_edge_layout(s)){
                int spage=topbar_settings_page(s),row=s->selection,id=menu_setting_id(spage,row);
                s->page=PAGE_SETTINGS;s->selection=id;
                int res=menu_button(s,button,down);
                if(s->game_icons_from_overlay_change){s->game_icons_return_page=PAGE_MAIN;s->game_icons_return_selection=row;}
                if(s->page==PAGE_SETTINGS){s->page=PAGE_MAIN;s->topbar_tab=TOPBAR_SETTINGS;s->selection=row;}
                return res;
            }
            if(s->topbar_tab==TOPBAR_SETTINGS&&s->selection==0){
                s->layout_style=next_layout_for_style(s->layout_style,button==PAD_LEFT);
                s->master_preset=PRESET_CUSTOM;return MENU_LAYOUT_STYLE_CHANGED;
            }
            if(s->topbar_tab==TOPBAR_CHEATS&&menu_is_top_edge_layout(s)){
                if(s->cheats_subtab==0){
                    if(s->selection==0){s->armed=0;return MENU_CHEAT_STAMINA;}
                    if(s->selection==1){s->armed=0;return MENU_CHEAT_HEALTH;}
#ifdef UFC4_OVERLAY
                    if(s->selection==3){s->unlock_dlc=!s->unlock_dlc;return MENU_UNLOCK_DLC_CHANGED;}
#endif
                    return MENU_NONE;
                }
#ifndef UFC4_OVERLAY
                if(s->cheats_subtab==1){
                    if(s->selection==0||s->selection==1){
                        int kind=s->selection;
                        int i=s->career_amount_index[kind]+dir,n=kind==0?5:9;
                        if(i<0||i>=n)return MENU_NONE;s->career_amount_index[kind]=i;return MENU_CHANGED;
                    }
                    if(s->selection==2){s->armed=0;return MENU_CAREER_LONGEVITY;}
                    if(s->selection==3){s->training_multiplier_index=(s->training_multiplier_index+(dir<0?3:1))%4;return MENU_TRAINING_MULTIPLIER;}
                    if(s->selection==4){s->move_xp_multiplier_index=(s->move_xp_multiplier_index+(dir<0?3:1))%4;return MENU_MOVE_XP_MULTIPLIER;}
                    if(s->selection==5){s->move_group_index=(s->move_group_index+(dir<0?7:1))%8;return MENU_CHANGED;}
                    return MENU_NONE;
                }
                if(s->cheats_subtab>=2&&s->selection>=2){
                    int cat=s->cheats_subtab-1;
                    s->stat_edit_index=menu_stat_cat_start(cat)+(s->selection-2);
                    s->stat_edit_delta=dir;s->armed=0;return MENU_CAREER_STAT_ADJUST;
                }
#endif
                return MENU_NONE;
            }
            if(s->topbar_tab==TOPBAR_PHOTO&&topbar_photo_item(s,s->selection)==4){
                s->fpv_mode=(s->fpv_mode+(button==PAD_LEFT?4:1))%5;
                return MENU_FPV_CAMERA_CHANGED;
            }
            if(s->topbar_tab==TOPBAR_PHOTO&&topbar_photo_item(s,s->selection)==5){
                s->fpv_auto_trigger=(s->fpv_auto_trigger+(button==PAD_LEFT?3:1))%4;
                return MENU_FPV_TUNE_CHANGED;
            }
            if(s->topbar_tab==TOPBAR_PHOTO&&topbar_photo_item(s,s->selection)==6){
                s->fpv_hide_head=!s->fpv_hide_head;
                return MENU_FPV_TUNE_CHANGED;
            }
            if(s->topbar_tab==TOPBAR_PHOTO&&topbar_photo_item(s,s->selection)==7){
                s->fpv_pitch_deg+=dir*5;
                if(s->fpv_pitch_deg<-45)s->fpv_pitch_deg=-45;
                if(s->fpv_pitch_deg>45)s->fpv_pitch_deg=45;
                return MENU_FPV_TUNE_CHANGED;
            }
            if(s->topbar_tab==TOPBAR_PHOTO&&topbar_photo_item(s,s->selection)==8){
                s->fpv_height_offset_cm+=dir*5;
                if(s->fpv_height_offset_cm<-40)s->fpv_height_offset_cm=-40;
                if(s->fpv_height_offset_cm>40)s->fpv_height_offset_cm=40;
                return MENU_FPV_TUNE_CHANGED;
            }
            if(s->topbar_tab==TOPBAR_PHOTO&&topbar_photo_item(s,s->selection)==9){
                s->fpv_fwd_offset_cm+=dir*5;
                if(s->fpv_fwd_offset_cm<-150)s->fpv_fwd_offset_cm=-150;
                if(s->fpv_fwd_offset_cm>80)s->fpv_fwd_offset_cm=80;
                return MENU_FPV_TUNE_CHANGED;
            }
            if(s->topbar_tab==TOPBAR_PHOTO&&topbar_photo_item(s,s->selection)==10){
                int v=(s->fpv_fov_deg>=60&&s->fpv_fov_deg<=110)?s->fpv_fov_deg:90;
                v+=dir*5;if(v<60)v=60;if(v>110)v=110;s->fpv_fov_deg=v;
                return MENU_FPV_TUNE_CHANGED;
            }
            if(s->topbar_tab==TOPBAR_PHOTO&&topbar_photo_item(s,s->selection)==11){
                int g=(s->fpv_grapple_cm<0)?0:(s->fpv_grapple_cm==0?65:s->fpv_grapple_cm);
                g+=dir*5;if(g<45)g=-1;else if(g>100)g=100;
                s->fpv_grapple_cm=g;
                return MENU_FPV_TUNE_CHANGED;
            }
            if(s->topbar_tab==TOPBAR_PHOTO&&topbar_photo_item(s,s->selection)==12){
                s->photo_hud_style=(s->photo_hud_style+(button==PAD_LEFT?4:1))%5;
                s->hud_preview_mode=1;
                return MENU_FPV_TUNE_CHANGED;
            }
            if(s->topbar_tab==TOPBAR_PHOTO&&topbar_photo_item(s,s->selection)==13){
                s->fpv_hud_style=(s->fpv_hud_style+(button==PAD_LEFT?3:1))%4;
                s->fpv_hud_ghost=0;
                s->hud_preview_mode=2;
                s->fpv_hud_tab=2;
                s->fpv_hud_sel=0;
                return MENU_FPV_TUNE_CHANGED;
            }
            if(s->topbar_tab==TOPBAR_PHOTO&&topbar_photo_item(s,s->selection)==14){
                int op=menu_hud_opacity(s)+dir*5;
                if(op<20)op=85;else if(op>85)op=20;
                s->hud_opacity=op;
                return MENU_FPV_TUNE_CHANGED;
            }
            if(s->topbar_tab==TOPBAR_PHOTO&&topbar_photo_item(s,s->selection)==15){
                s->fpv_head_feel=(s->fpv_head_feel+(button==PAD_LEFT?2:1))%3;
                return MENU_FPV_TUNE_CHANGED;
            }
            if(s->topbar_tab==TOPBAR_PHOTO&&topbar_photo_item(s,s->selection)==16){
                s->fpv_show_cage=!s->fpv_show_cage;
                return MENU_FPV_TUNE_CHANGED;
            }
            return MENU_NONE;
        }
    }
    if((s->page==PAGE_APPEARANCE||s->page==PAGE_CONTROLS||s->page==PAGE_GAME_SETTINGS||s->page==PAGE_TOOLS)&&(button==PAD_LB||button==PAD_RB)){
        static const int spages[4]={PAGE_APPEARANCE,PAGE_CONTROLS,PAGE_GAME_SETTINGS,PAGE_TOOLS};
        int cur=0;for(int k=0;k<4;++k)if(spages[k]==s->page){cur=k;break;}
        s->page=spages[(cur+(button==PAD_LB?3:1))%4];
        s->selection=0;s->armed=0;return MENU_CHANGED;
    }
    if(button==PAD_STICK_LEFT||button==PAD_STICK_RIGHT){
        int dir=(button==PAD_STICK_RIGHT)?1:-1;
        if((s->page==PAGE_APPEARANCE||s->page==PAGE_CONTROLS||s->page==PAGE_GAME_SETTINGS||s->page==PAGE_TOOLS)&&menu_is_top_edge_layout(s)){
            int stab=s->page-PAGE_APPEARANCE;
            int next=settings_grid_move(stab,menu_rows(s),s->selection,0,dir);
            if(next!=s->selection){s->selection=next;return MENU_CHANGED;}
            return MENU_NONE;
        }
        if(s->page==PAGE_MAIN&&menu_is_top_edge_layout(s)&&s->topbar_tab==TOPBAR_SETTINGS){
            int stab=(s->settings_subtab>=0&&s->settings_subtab<4)?s->settings_subtab:0;
            int next=settings_grid_move(stab,menu_rows(s),s->selection,0,dir);
            if(next!=s->selection){s->selection=next;return MENU_CHANGED;}
            return MENU_NONE;
        }
        if(s->page==PAGE_MAIN&&menu_is_top_edge_layout(s)&&s->topbar_tab==TOPBAR_CHEATS&&s->cheats_subtab>=1){
            if(s->cheats_subtab==1){
                int col=s->selection%3,row=s->selection/3,nc=col+dir;
                if(nc>=0&&nc<3){s->selection=row*3+nc;return MENU_CHANGED;}
                return MENU_NONE;
            }
            if(s->selection==0||s->selection==1){
                int next=s->selection+dir;
                if(next==0||next==1){s->selection=next;return MENU_CHANGED;}
                return MENU_NONE;
            }
            int cat_cnt=menu_stat_cat_count(s->cheats_subtab-1);
            int idx=s->selection-2,col=idx%3,row=idx/3,nc=col+dir,nidx=row*3+nc;
            if(nc>=0&&nc<3&&nidx<cat_cnt){s->selection=2+nidx;return MENU_CHANGED;}
            return MENU_NONE;
        }
        if(s->page==PAGE_MAIN&&(s->layout_style==LAYOUT_DYNAMIC_PILL||s->layout_style==LAYOUT_APEX_DROP||s->layout_style==LAYOUT_TOP_BENTO)){
            int count=menu_rows(s);
            int next=s->selection+dir;
            if(next>=0&&next<count&&(s->selection/2)==(next/2)){s->selection=next;return MENU_CHANGED;}
            return MENU_NONE;
        }
        if(s->page==PAGE_FIGHTER_STATS&&menu_is_top_edge_layout(s)){
            int cat_cnt=menu_stat_cat_count(s->stat_category);
            int back_idx=s->stat_category==0?9:(2+cat_cnt);
            if(s->stat_category==0){
                if(s->selection<9){
                    int col=s->selection%3,row=s->selection/3,nc=col+dir;
                    if(nc>=0&&nc<3){s->selection=row*3+nc;return MENU_CHANGED;}
                }
                return MENU_NONE;
            }
            if(s->selection==0||s->selection==1||s->selection==back_idx){
                int top[3]={0,1,back_idx};
                int pos=s->selection==0?0:s->selection==1?1:2;
                int np=pos+dir;
                if(np>=0&&np<3){s->selection=top[np];return MENU_CHANGED;}
                return MENU_NONE;
            }
            int idx=s->selection-2;
            int col=idx%3,row=idx/3,nc=col+dir,nidx=row*3+nc;
            if(nc>=0&&nc<3&&nidx<cat_cnt){s->selection=2+nidx;return MENU_CHANGED;}
            return MENU_NONE;
        }
        return MENU_NONE;
    }
    if(button==PAD_STICK_UP||button==PAD_STICK_DOWN||button==PAD_UP||button==PAD_DOWN) {
        if(menu_power_page(s))menu_cancel_shutdown(s);
        int count=menu_rows(s);
        int is_up=(button==PAD_STICK_UP||button==PAD_UP);
        if(s->page==PAGE_MAIN&&menu_is_top_edge_layout(s)&&s->topbar_tab==TOPBAR_CHEATS&&s->cheats_subtab>=1){
            if(s->cheats_subtab==1){
                int next=s->selection+(is_up?-3:3);
                if(next<0)next=6+(s->selection%3);
                else if(next>=9)next=s->selection%3;
                s->selection=next;return MENU_CHANGED;
            }
            int cat_cnt=menu_stat_cat_count(s->cheats_subtab-1);
            if(s->selection==0||s->selection==1){
                int col=s->selection;
                if(!is_up){int target=2+col;if(target>=2+cat_cnt)target=2+cat_cnt-1;s->selection=target;return MENU_CHANGED;}
                int last_row=(cat_cnt-1)/3;int target=2+last_row*3+col;if(target>=2+cat_cnt)target=2+cat_cnt-1;s->selection=target;return MENU_CHANGED;
            }
            int idx=s->selection-2,col=idx%3,nidx=idx+(is_up?-3:3);
            if(nidx<0||nidx>=cat_cnt){s->selection=(col==0?0:1);return MENU_CHANGED;}
            s->selection=2+nidx;return MENU_CHANGED;
        }
        if(s->page==PAGE_FIGHTER_STATS&&menu_is_top_edge_layout(s)){
            int cat_cnt=menu_stat_cat_count(s->stat_category);
            int back_idx=s->stat_category==0?9:(2+cat_cnt);
            if(s->stat_category==0){
                if(s->selection==9){s->selection=is_up?7:1;return MENU_CHANGED;}
                int next=s->selection+(is_up?-3:3);
                if(next<0||next>=9){s->selection=9;return MENU_CHANGED;}
                s->selection=next;return MENU_CHANGED;
            }
            int is_top=(s->selection==0||s->selection==1||s->selection==back_idx);
            if(is_top){
                int col=s->selection==0?0:s->selection==1?1:2;
                if(!is_up){int target=2+col;if(target>=2+cat_cnt)target=2+cat_cnt-1;s->selection=target;return MENU_CHANGED;}
                int last_row=(cat_cnt-1)/3;int target=2+last_row*3+col;if(target>=2+cat_cnt)target=2+cat_cnt-1;s->selection=target;return MENU_CHANGED;
            }
            int idx=s->selection-2,col=idx%3,nidx=idx+(is_up?-3:3);
            if(nidx<0||nidx>=cat_cnt){s->selection=(col==0?0:col==1?1:back_idx);return MENU_CHANGED;}
            s->selection=2+nidx;return MENU_CHANGED;
        }
        if((s->page==PAGE_APPEARANCE||s->page==PAGE_CONTROLS||s->page==PAGE_GAME_SETTINGS||s->page==PAGE_TOOLS)&&menu_is_top_edge_layout(s)&&count>2){
            int stab=s->page-PAGE_APPEARANCE;
            s->selection=settings_grid_move(stab,count,s->selection,is_up?-1:1,0);
            return MENU_CHANGED;
        }
        if(s->page==PAGE_MAIN&&menu_is_top_edge_layout(s)&&s->topbar_tab==TOPBAR_SETTINGS&&count>2){
            int stab=(s->settings_subtab>=0&&s->settings_subtab<4)?s->settings_subtab:0;
            s->selection=settings_grid_move(stab,count,s->selection,is_up?-1:1,0);
            return MENU_CHANGED;
        }
        if(s->page==PAGE_MAIN&&(s->layout_style==LAYOUT_DYNAMIC_PILL||s->layout_style==LAYOUT_APEX_DROP||s->layout_style==LAYOUT_TOP_BENTO)&&count>2){
            int step=is_up?-2:2;
            int next=s->selection+step;
            if(next<0){int col=s->selection&1;next=((count-1)&~1)+col;if(next>=count)next-=2;if(next<0)next=count-1;}
            else if(next>=count){next=s->selection&1;if(next>=count)next=0;}
            s->selection=next;
            return MENU_CHANGED;
        }
        s->selection=(s->selection+(is_up?count-1:1))%count;
        return MENU_CHANGED;
    }
    if(s->page==PAGE_PERFORMANCE&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){
        s->armed=0;
        if(s->selection==PERF_BACK){if(button!=PAD_A)return MENU_NONE;s->page=s->performance_dirty?PAGE_PERFORMANCE_DISCARD:PAGE_SETTINGS_HOME;s->selection=s->performance_dirty?0:4;return MENU_CHANGED;}
        if(!s->performance_available)return MENU_PERFORMANCE_OPEN;
        if(s->selection<PERF_SAVE){performance_adjust(&s->performance,s->selection,button==PAD_LEFT?-1:1);s->performance_feedback=0;s->performance_dirty=!performance_equal(&s->performance,&s->performance_original);return MENU_CHANGED;}
        if(button!=PAD_A)return MENU_NONE;
        if(s->selection==PERF_SAVE)return MENU_PERFORMANCE_SAVE;
        s->page=PAGE_PERFORMANCE_RESTART;s->selection=0;return MENU_CHANGED;
    }
    if(s->page==PAGE_PERFORMANCE_RESTART&&button==PAD_A){s->armed=0;if(s->selection==1)return MENU_PERFORMANCE_RESTART;s->page=PAGE_PERFORMANCE;s->selection=PERF_RESTART;return MENU_CHANGED;}
    if(s->page==PAGE_PERFORMANCE_DISCARD&&button==PAD_A){s->armed=0;if(s->selection==1){s->performance=s->performance_original;s->performance_dirty=0;s->page=PAGE_SETTINGS_HOME;s->selection=4;}else{s->page=PAGE_PERFORMANCE;s->selection=PERF_BACK;}return MENU_CHANGED;}
    if((s->page==PAGE_PHOTO_EFFECTS||s->page==PAGE_PHOTO_WATERMARK)&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){
        int direction=button==PAD_LEFT?-1:1;s->armed=0;
        if(s->selection==menu_rows(s)-1){if(button==PAD_A){int page=s->page;s->page=PAGE_PHOTO;s->selection=page==PAGE_PHOTO_EFFECTS?9:10;}return MENU_CHANGED;}
        if(s->page==PAGE_PHOTO_EFFECTS)photo_effects_change(&s->effects,s->selection,direction);
        else photo_watermark_change(&s->effects,s->selection,direction);
        return MENU_PHOTO_EFFECTS_CHANGED;
    }
    if(s->page==PAGE_PHOTO&&s->selection==11&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){
        s->armed=0;
        s->photo_speed=(s->photo_speed+(button==PAD_LEFT?5:1))%6;
        return MENU_PHOTO_SPEED_CHANGED;
    }
    if(s->page==PAGE_PHOTO&&button==PAD_A){
        s->armed=0;
        if(s->selection==0)return menu_close(s,MENU_PHOTO_ENTER);
        if(s->selection==1)return MENU_PHOTO_FREEZE;
        if(s->selection==2)return MENU_PHOTO_HUD;
        if(s->selection==3)return MENU_PHOTO_CAGE;
        if(s->selection==4)return MENU_PHOTO_HELP;
        if(s->selection==5)return MENU_PHOTO_RESET;
        if(s->selection==6)return MENU_SCREENSHOT;
        if(s->selection==7)return menu_close(s,MENU_PHOTO_EXIT);
        if(s->selection==8){s->page=PAGE_PHOTO_CONTROLS;s->selection=0;return MENU_CHANGED;}
        if(s->selection==9||s->selection==10){s->page=s->selection==9?PAGE_PHOTO_EFFECTS:PAGE_PHOTO_WATERMARK;s->selection=0;return MENU_CHANGED;}
        s->page=PAGE_MAIN;s->selection=MAIN_PHOTO;return MENU_CHANGED;
    }
    if(s->page==PAGE_PHOTO_CONTROLS&&button==PAD_A){s->page=PAGE_PHOTO;s->selection=8;s->armed=0;return MENU_CHANGED;}
    if(s->page==PAGE_SETTINGS_HOME&&button==PAD_A){
        if(s->selection==6){
            if(s->online_takeover){s->page=PAGE_LOBBY_HOME;s->selection=6;s->armed=0;return MENU_CHANGED;}
            s->page=PAGE_MAIN;s->selection=MAIN_SETTINGS;
        }
        else if(s->selection==4){s->page=PAGE_PERFORMANCE;s->selection=0;s->armed=0;return MENU_PERFORMANCE_OPEN;}
        else if(s->selection==5){s->page=PAGE_LOBBY_ACCOUNT;s->selection=0;s->account_from_lobby=0;}
        else {s->page=PAGE_APPEARANCE+s->selection;s->selection=0;}
        s->armed=0;return MENU_CHANGED;
    }
    if(menu_setting_page(s->page)&&s->page!=PAGE_SETTINGS){
        int page=s->page,row=s->selection,id=menu_setting_id(page,row);
        if(id==SETTING_EXPERIMENTAL&&button==PAD_A){s->page=PAGE_EXPERIMENTAL;s->selection=0;s->armed=0;return MENU_CHANGED;}
        if(page==PAGE_EXPERIMENTAL&&id==SETTING_BACK&&button==PAD_A){menu_return_setting(s,SETTING_EXPERIMENTAL);s->armed=0;return MENU_CHANGED;}
        if(id==SETTING_BACK&&button==PAD_A){s->page=PAGE_SETTINGS_HOME;s->selection=page-PAGE_APPEARANCE;s->armed=0;return MENU_CHANGED;}
        s->page=PAGE_SETTINGS;s->selection=id;int result=menu_button(s,button,down);
        if(s->game_icons_from_overlay_change){s->game_icons_return_page=page;s->game_icons_return_selection=row;}
        if(s->page==PAGE_SETTINGS){s->page=page;s->selection=row;}return result;
    }
    if(s->page==PAGE_KEYBINDS&&button==PAD_A){
        if(s->selection==BIND_COUNT){menu_return_setting(s,SETTING_KEYBINDS);}
        else{s->binding_action=s->selection;s->page=PAGE_BINDING;s->selection=0;}
        s->armed=0;return MENU_CHANGED;
    }
    if(s->page==PAGE_THEME&&button==PAD_A){
        if(s->selection==6){menu_return_setting(s,SETTING_THEME);return MENU_CHANGED;}
        s->theme_selection=s->selection;return MENU_THEME_CHANGED;
    }
    if(s->page==PAGE_BINDING&&button==PAD_A){
        s->armed=0;
        if(s->selection==0){s->capturing=1;s->key_capturing=1;return MENU_BIND_KEY_CAPTURE;}
        if(s->selection==1){s->capture_target=s->binding_action;s->capturing=1;s->capture_ready=0;s->capture_mask=0;s->capture_since=0;s->capture_error=0;return MENU_CHANGED;}
        if(s->selection==2)return MENU_BIND_CLEAR_KEY;
        if(s->selection==3)return MENU_BIND_CLEAR_PAD;
        s->page=PAGE_KEYBINDS;s->selection=s->binding_action;return MENU_CHANGED;
    }
    if(s->page==PAGE_QUIT&&button==PAD_A){
        if(s->selection==1)return menu_close(s,MENU_QUIT);
        s->page=PAGE_MAIN;s->selection=MAIN_QUIT;s->armed=0;return MENU_CHANGED;
    }
    if(s->page==PAGE_BACKUPS){
        if(button!=PAD_A)return MENU_NONE;
        s->armed=0;
        if(s->selection==0)return MENU_BACKUP_CREATE;
        if(s->selection==1)return MENU_BACKUP_FOLDER;
        s->page=PAGE_CHEATS;s->selection=13;return MENU_CHANGED;
    }
    if(s->page==PAGE_STARTUP){
        if(button!=PAD_A)return MENU_NONE;
        if(s->selection==2)menu_return_setting(s,SETTING_STARTUP_PATCH);
        else{s->startup_patch_enable=s->selection==0;s->page=PAGE_STARTUP_CONFIRM;s->selection=0;}
        s->armed=0;return MENU_CHANGED;
    }
    if(s->page==PAGE_STARTUP_CONFIRM){
        if(button!=PAD_A)return MENU_NONE;int apply=s->selection==1;
        s->page=PAGE_STARTUP;s->selection=2;s->armed=0;return apply?MENU_STARTUP_PATCH_APPLY:MENU_CHANGED;
    }
    if(s->page==PAGE_AVATAR_REPAIR){
        if(button!=PAD_A)return MENU_NONE;
        if(s->selection==1){menu_return_setting(s,SETTING_AVATAR_REPAIR);s->armed=0;return MENU_CHANGED;}
        s->armed=0;return s->avatar_mode==1?MENU_AVATAR_REPAIR_FINISH:s->avatar_mode==0?MENU_AVATAR_REPAIR_START:MENU_CHANGED;
    }
    if(s->page==PAGE_AVATAR_ALWAYS){
        if(button!=PAD_A)return MENU_NONE;
        if(s->selection==0){menu_return_setting(s,SETTING_AVATAR_ALWAYS);s->armed=0;return MENU_CHANGED;}
        s->armed=0;return MENU_AVATAR_ALWAYS_CHANGED;
    }
    if(s->page==PAGE_GAME_ICONS){
        if(button!=PAD_A)return MENU_NONE;
        if(s->selection==4){menu_return_setting(s,SETTING_GAME_ICONS);s->armed=0;return MENU_CHANGED;}
        if(s->selection==3){s->armed=0;return MENU_GAME_ICONS_EDIT;}
        s->game_icons_style=s->selection;s->game_icons_from_overlay_change=0;s->page=PAGE_GAME_ICONS_CONFIRM;s->selection=0;
        s->armed=0;return MENU_CHANGED;
    }
    if(s->page==PAGE_GAME_ICONS_CONFIRM){
        if(button!=PAD_A)return MENU_NONE;int apply=s->selection==1;
        if(s->game_icons_from_overlay_change){s->page=s->game_icons_return_page;s->selection=s->game_icons_return_selection;s->game_icons_from_overlay_change=0;}
        else{s->page=PAGE_GAME_ICONS;s->selection=s->game_icons_style;}
        s->armed=0;return apply?MENU_GAME_ICONS_APPLY:MENU_CHANGED;
    }
    if(s->page==PAGE_CAREER_ADD){
        if(button!=PAD_A)return MENU_NONE;
        int add=s->selection==1;s->page=PAGE_CHEATS;s->selection=menu_career_row(s->career_kind);s->armed=0;
        return add?MENU_CAREER_ADD:MENU_CHANGED;
    }
    if(s->page==PAGE_CHEATS){
#ifdef UFC4_OVERLAY
        if(s->selection<2&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->armed=0;return s->selection==0?MENU_CHEAT_STAMINA:MENU_CHEAT_HEALTH;}
        if(s->selection==2&&button==PAD_A){s->armed=0;return MENU_NEXT_HIT_KO;}
        if(s->selection==3&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->unlock_dlc=!s->unlock_dlc;return MENU_UNLOCK_DLC_CHANGED;}
        if(s->selection==4&&button==PAD_A){s->page=PAGE_MAIN;s->selection=MAIN_CHEATS;s->armed=0;return MENU_CHANGED;}
        return MENU_NONE;
#else
        if(s->selection==2&&button==PAD_A){s->armed=0;return MENU_NEXT_HIT_KO;}
        if(s->selection>=3&&s->selection<=4){
            int kind=s->selection-3;
            if(button==PAD_LEFT||button==PAD_RIGHT){
                int i=s->career_amount_index[kind]+(button==PAD_LEFT?-1:1),n=kind==0?5:9;
                if(i<0||i>=n)return MENU_NONE;s->career_amount_index[kind]=i;return MENU_CHANGED;
            }
            if(button==PAD_A){s->career_kind=kind;s->page=PAGE_CAREER_ADD;s->selection=0;s->armed=0;return MENU_CHANGED;}
        }
        if(s->selection<2&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->armed=0;return s->selection==0?MENU_CHEAT_STAMINA:MENU_CHEAT_HEALTH;}
        if(s->selection==5&&button==PAD_A){s->career_kind=2;s->page=PAGE_CAREER_ADD;s->selection=0;s->armed=0;return MENU_CHANGED;}
        if(s->selection==6&&button==PAD_A){s->career_kind=3;s->page=PAGE_CAREER_ADD;s->selection=0;s->armed=0;return MENU_CHANGED;}
        if(s->selection==7&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->armed=0;return MENU_CAREER_LONGEVITY;}
        if(s->selection==8&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->training_multiplier_index=(s->training_multiplier_index+(button==PAD_LEFT?3:1))%4;return MENU_TRAINING_MULTIPLIER;}
        if(s->selection==9&&button==PAD_A){s->career_kind=5;s->page=PAGE_CAREER_ADD;s->selection=0;s->armed=0;return MENU_CHANGED;}
        if(s->selection==10&&(button==PAD_LEFT||button==PAD_RIGHT)){s->move_group_index=(s->move_group_index+(button==PAD_LEFT?7:1))%8;return MENU_CHANGED;}
        if(s->selection==10&&button==PAD_A){s->career_kind=6;s->page=PAGE_CAREER_ADD;s->selection=0;s->armed=0;return MENU_CHANGED;}
        if(s->selection==11&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->move_xp_multiplier_index=(s->move_xp_multiplier_index+(button==PAD_LEFT?3:1))%4;return MENU_MOVE_XP_MULTIPLIER;}
        if(s->selection==12&&button==PAD_A){s->page=PAGE_FIGHTER_STATS;s->selection=0;s->armed=0;return MENU_CHANGED;}
        if(s->selection==13&&button==PAD_A){s->page=PAGE_BACKUPS;s->selection=0;s->armed=0;return MENU_BACKUP_OPEN;}
        if(s->selection==14&&button==PAD_A){s->page=PAGE_MAIN;s->selection=MAIN_CHEATS;s->armed=0;return MENU_CHANGED;}
        return MENU_NONE;
#endif
    }
    if(s->page==PAGE_FIGHTER_STATS){
        int cat_start=menu_stat_cat_start(s->stat_category);
        int cat_cnt=menu_stat_cat_count(s->stat_category);
        int back_idx=s->stat_category==0?9:(2+cat_cnt);
        if(button==PAD_LB||button==PAD_RB){
            s->stat_category=(s->stat_category+(button==PAD_LB?3:1))%4;
            s->selection=s->stat_category==0?0:2;s->armed=0;return MENU_CHANGED;
        }
        if(s->stat_category==0){
            if(s->selection==0||s->selection==1){
                int kind=s->selection;
                if(button==PAD_LEFT||button==PAD_RIGHT){
                    int i=s->career_amount_index[kind]+(button==PAD_LEFT?-1:1),n=kind==0?5:9;
                    if(i<0||i>=n)return MENU_NONE;s->career_amount_index[kind]=i;return MENU_CHANGED;
                }
                if(button==PAD_A){s->career_kind=kind;s->armed=0;return MENU_CAREER_ADD;}
            }
            if(s->selection==2&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->armed=0;return MENU_CAREER_LONGEVITY;}
            if(s->selection==3&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->training_multiplier_index=(s->training_multiplier_index+(button==PAD_LEFT?3:1))%4;return MENU_TRAINING_MULTIPLIER;}
            if(s->selection==4&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->move_xp_multiplier_index=(s->move_xp_multiplier_index+(button==PAD_LEFT?3:1))%4;return MENU_MOVE_XP_MULTIPLIER;}
            if(s->selection==5){
                if(button==PAD_LEFT||button==PAD_RIGHT){s->move_group_index=(s->move_group_index+(button==PAD_LEFT?7:1))%8;return MENU_CHANGED;}
                if(button==PAD_A){s->career_kind=6;s->armed=0;return MENU_CAREER_ADD;}
            }
            if(s->selection==6&&button==PAD_A){s->career_kind=5;s->armed=0;return MENU_CAREER_ADD;}
            if(s->selection==7&&button==PAD_A){s->career_kind=2;s->armed=0;return MENU_CAREER_ADD;}
            if(s->selection==8&&button==PAD_A){s->career_kind=3;s->armed=0;return MENU_CAREER_ADD;}
            if(s->selection==9&&button==PAD_A){s->page=PAGE_MAIN;s->topbar_tab=TOPBAR_CHEATS;s->selection=3;s->armed=0;return MENU_CHANGED;}
            return MENU_NONE;
        }
        if(s->selection==0&&button==PAD_A){s->armed=0;return MENU_CAREER_STATS_MAX;}
        if(s->selection==1&&button==PAD_A){s->armed=0;return MENU_CAREER_STATS_BOOST;}
        if(s->selection>=2&&s->selection<back_idx){
            if(button==PAD_LEFT||button==PAD_RIGHT||button==PAD_A){
                s->stat_edit_index=cat_start+(s->selection-2);
                s->stat_edit_delta=button==PAD_LEFT?-1:button==PAD_RIGHT?1:5;
                s->armed=0;return MENU_CAREER_STAT_ADJUST;
            }
        }
        if(s->selection==back_idx&&button==PAD_A){if(s->layout_style!=LAYOUT_CLASSIC){s->page=PAGE_MAIN;s->topbar_tab=TOPBAR_CHEATS;s->selection=4;}else{s->page=PAGE_CHEATS;s->selection=12;}s->armed=0;return MENU_CHANGED;}
        return MENU_NONE;
    }
    if(s->page==PAGE_SETTINGS) {
        if(s->selection==SETTING_UI_STYLE&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){
            if(menu_is_modern_ui(s->layout_style)){
                apply_master_preset(s,PRESET_CLASSIC);
                s->page=PAGE_APPEARANCE;s->selection=0;
            }else{
                apply_master_preset(s,PRESET_DYNAMIC_PILL);
                s->page=PAGE_MAIN;s->topbar_tab=TOPBAR_SETTINGS;s->settings_subtab=0;s->selection=0;
            }
            s->armed=0;
            return MENU_LAYOUT_STYLE_CHANGED;
        }
        if(s->selection==SETTING_MASTER_PRESET&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){
            int p=next_visible_preset_for_style(s->master_preset,s->layout_style,button==PAD_LEFT);
            apply_master_preset(s,p);return MENU_MASTER_PRESET_CHANGED;
        }
        if(s->selection==SETTING_LAYOUT_STYLE&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){
            s->layout_style=next_layout_for_style(s->layout_style,button==PAD_LEFT);
            s->master_preset=PRESET_CUSTOM;return MENU_LAYOUT_STYLE_CHANGED;
        }
        if(s->selection==SETTING_BACKDROP_STYLE&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){
            s->backdrop_style=(s->backdrop_style+1)%BACKDROP_COUNT;
            s->master_preset=PRESET_CUSTOM;return MENU_BACKDROP_STYLE_CHANGED;
        }
        if(s->selection==SETTING_SCRIM_MODE&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){
            s->scrim_mode=(s->scrim_mode+(button==PAD_LEFT?2:1))%3;
            return MENU_BACKDROP_STYLE_CHANGED;
        }
        if(s->selection==SETTING_SCRIM_OPACITY&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){
            int op=(s->scrim_opacity>=0&&s->scrim_opacity<=85)?s->scrim_opacity:20;
            op+=(button==PAD_LEFT?-5:5);
            if(op<0)op=85;
            else if(op>85)op=0;
            s->scrim_opacity=op;
            return MENU_BACKDROP_STYLE_CHANGED;
        }
        if(s->selection==SETTING_SCRIM_PRESET&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){
            s->scrim_preset=(s->scrim_preset+(button==PAD_LEFT?4:1))%5;
            return MENU_BACKDROP_STYLE_CHANGED;
        }
        if(s->selection==SETTING_INSTANT_REPLAY&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->instant_replay=!s->instant_replay;return MENU_INSTANT_REPLAY_CHANGED;}
        if((s->selection==SETTING_NO_SLOWMO_ASSISTS||s->selection==SETTING_ASSIST_TEST_PRESET||s->selection==SETTING_ASSIST_SPEED_PERCENT||s->selection==SETTING_ASSIST_DURATION_PERCENT)&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){
            AssistTiming c=assist_timing_normalize(s->no_slowmo_assists,s->assist_speed_percent,s->assist_duration_percent);int direction=button==PAD_LEFT?-1:1;
            if(s->selection==SETTING_NO_SLOWMO_ASSISTS)c.mode=(c.mode+(direction<0?4:1))%5;
            else if(s->selection==SETTING_ASSIST_TEST_PRESET)c=assist_timing_select_preset((assist_timing_preset(c)+ASSIST_PRESET_COUNT+direction)%ASSIST_PRESET_COUNT,c);
            else if(s->selection==SETTING_ASSIST_SPEED_PERCENT){c.speed_percent=assist_timing_step(c.speed_percent,25,100,direction);c.mode=4;}
            else c.duration_percent=assist_timing_step(c.duration_percent,50,200,direction);
            s->no_slowmo_assists=c.mode;s->assist_speed_percent=c.speed_percent;s->assist_duration_percent=c.duration_percent;return MENU_NO_SLOWMO_CHANGED;
        }
        if(s->selection==SETTING_BLOOD_GORE&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->blood_gore_level=(s->blood_gore_level+(button==PAD_LEFT?4:1))%5;return MENU_BLOOD_GORE_CHANGED;}
        if(s->selection==SETTING_NO_DOCTOR_STOPPAGE&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->no_doctor_stoppage=!s->no_doctor_stoppage;return MENU_NO_DOCTOR_STOPPAGE_CHANGED;}
        if(s->selection==SETTING_HIDE_GAME_HUD&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->hide_game_hud=!s->hide_game_hud;return MENU_HIDE_GAME_HUD_CHANGED;}
        if(s->selection==SETTING_FIGHT_SPEED&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->fight_speed=(s->fight_speed+(button==PAD_LEFT?4:1))%5;return MENU_FIGHT_SPEED_CHANGED;}
        if(s->selection==SETTING_REF_STOPPAGE&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->ref_stoppage_mode=(s->ref_stoppage_mode+(button==PAD_LEFT?2:1))%3;return MENU_REF_STOPPAGE_CHANGED;}
        if(s->selection==SETTING_REMOVE_GLOVES&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->remove_gloves=!s->remove_gloves;return MENU_REMOVE_GLOVES_CHANGED;}
        if(s->selection==SETTING_FIGHT_RULESET&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){int was_bare=s->fight_ruleset==1;s->fight_ruleset=(s->fight_ruleset+(button==PAD_LEFT?4:1))%5;if(s->fight_ruleset==1)s->remove_gloves=1;else if(was_bare)s->remove_gloves=0;return MENU_FIGHT_RULESET_CHANGED;}
        if(s->selection==SETTING_AI_STYLE&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->ai_fight_style=(s->ai_fight_style+(button==PAD_LEFT?4:1))%5;return MENU_AI_STYLE_CHANGED;}
        if(s->selection==SETTING_BROADCAST_FOV&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->broadcast_fov=(s->broadcast_fov+(button==PAD_LEFT?4:1))%5;return MENU_BROADCAST_FOV_CHANGED;}
        if(s->selection==SETTING_HIDE_REFEREE&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->hide_referee=!s->hide_referee;return MENU_HIDE_REFEREE_CHANGED;}
        if(s->selection==SETTING_AVATAR_REPAIR&&button==PAD_A){s->page=PAGE_AVATAR_REPAIR;s->selection=0;s->armed=0;return MENU_CHANGED;}
        if(s->selection==SETTING_AVATAR_ALWAYS&&button==PAD_A){s->page=PAGE_AVATAR_ALWAYS;s->selection=0;s->armed=0;return MENU_CHANGED;}
        if(s->selection==SETTING_DECISION_REPLAY&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->decision_replays=!s->decision_replays;return MENU_DECISION_REPLAY_CHANGED;}
        if(s->selection==SETTING_FAVORITES_FIRST&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){
            s->open_favorites_first=!s->open_favorites_first;
            return MENU_FAVORITES_FIRST_CHANGED;
        }
        if(s->selection==SETTING_REPLACE_ONLINE&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){
            s->replace_online_tab=!s->replace_online_tab;
            if(!s->replace_online_tab){s->online_takeover=0;s->lobby_columns=0;s->lobby_from_main=0;}
            return MENU_REPLACE_ONLINE_CHANGED;
        }
        if(s->selection==SETTING_UNLOCK_DLC&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){
            s->unlock_dlc=!s->unlock_dlc;
            return MENU_UNLOCK_DLC_CHANGED;
        }
        if(s->selection==SETTING_AUDIO_FOCUS&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->mute_background=!s->mute_background;return MENU_AUDIO_FOCUS_CHANGED;}
        if(s->selection==SETTING_SCREENSHOT_UI&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->screenshot_include_ui=!s->screenshot_include_ui;s->armed=0;return MENU_SCREENSHOT_UI_CHANGED;}
        if((s->selection==SETTING_STARTUP_POPUPS||s->selection==SETTING_SKIP_SPLASHES||s->selection==SETTING_SUPPRESS_ONLINE_NOTICES)&&(button==PAD_LEFT||button==PAD_RIGHT||button==PAD_A)){
            if(s->selection==SETTING_STARTUP_POPUPS)s->startup_popups=!s->startup_popups;
            else if(s->selection==SETTING_SUPPRESS_ONLINE_NOTICES){s->suppress_online_notices=!s->suppress_online_notices;return MENU_ONLINE_NOTICES_CHANGED;}
            else {s->skip_splashes=!s->skip_splashes;s->startup_popups=s->skip_splashes;s->suppress_online_notices=s->skip_splashes;}
            return MENU_STARTUP_CHANGED;
        }
        if(s->selection==SETTING_WINDOW_SIZE&&(button==PAD_LEFT||button==PAD_RIGHT||button==PAD_A)){s->window_size=(s->window_size+(button==PAD_LEFT?2:1))%3;return MENU_WINDOW_SIZE_CHANGED;}
        if(s->selection==SETTING_FONT&&(button==PAD_LEFT||button==PAD_RIGHT||button==PAD_A)){s->font_index=(s->font_index+(button==PAD_LEFT?2:1))%3;return MENU_FONT_CHANGED;}
        if(s->selection==SETTING_BOX_STYLE&&(button==PAD_LEFT||button==PAD_RIGHT||button==PAD_A)){s->box_style=(s->box_style+(button==PAD_LEFT?4:1))%5;return MENU_BOX_STYLE_CHANGED;}
        if(s->selection==SETTING_KEYBINDS&&button==PAD_A){s->page=PAGE_KEYBINDS;s->selection=0;s->armed=0;return MENU_CHANGED;}
        if(s->selection==SETTING_THEME&&button==PAD_A){s->page=PAGE_THEME;s->selection=s->theme_selection;s->armed=0;return MENU_CHANGED;}
        if(s->selection==SETTING_DIAGNOSTICS&&button==PAD_A){s->armed=0;return MENU_EXPORT_DIAGNOSTICS;}
        if(s->selection==SETTING_LINK_PARSECTAGON&&button==PAD_A){s->armed=0;return MENU_OPEN_PARSECTAGON;}
        if(s->selection==SETTING_LINK_DISCORD&&button==PAD_A){s->armed=0;return MENU_OPEN_DISCORD;}
        if(s->selection==SETTING_LINK_GITHUB&&button==PAD_A){s->armed=0;return MENU_OPEN_GITHUB;}
        if(s->selection==SETTING_UPDATE&&button==PAD_A){s->armed=0;return MENU_CHECK_UPDATES;}
        if(s->selection==SETTING_STARTUP_PATCH&&button==PAD_A){s->page=PAGE_STARTUP;s->selection=2;s->armed=0;return MENU_STARTUP_PATCH_OPEN;}
        if(s->selection==SETTING_GAME_ICONS&&button==PAD_A){s->armed=0;return MENU_GAME_ICONS_EDIT;}
        if(s->selection==SETTING_SCREENSHOTS&&button==PAD_A){s->armed=0;return MENU_OPEN_SCREENSHOTS;}
        if(s->selection==SETTING_RESET&&button==PAD_A){s->page=PAGE_RESET;s->selection=0;s->armed=0;return MENU_CHANGED;}
        if(s->selection==SETTING_ACCESS&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){s->first_player_only=!s->first_player_only;s->armed=0;menu_cancel_shutdown(s);return MENU_ACCESS_CHANGED;}
        if(s->selection==SETTING_LAUNCHER&&button==PAD_A){s->armed=0;return MENU_LAUNCHER_SETTINGS;}
        if(s->selection==SETTING_GAMEBAR&&(button==PAD_LEFT||button==PAD_RIGHT||button==PAD_A)){
            s->armed=0;return MENU_GAMEBAR_CHANGED;
        }
        if(s->selection==SETTING_GUIDE&&(button==PAD_LEFT||button==PAD_RIGHT||button==PAD_A)){
            s->disable_guide=!s->disable_guide;return MENU_GUIDE_CHANGED;
        }
        if(s->selection==SETTING_AUTO_LAUNCH&&(button==PAD_LEFT||button==PAD_RIGHT||button==PAD_A)){
            s->disable_auto_launch=!s->disable_auto_launch;return MENU_AUTO_LAUNCH_CHANGED;
        }
        if(s->selection==SETTING_SCALE&&(button==PAD_LEFT||button==PAD_RIGHT||button==PAD_A)){
            int scale=menu_scale(s);
            int value=button==PAD_A?MENU_SCALE_DEFAULT:scale+(button==PAD_LEFT?-MENU_SCALE_STEP:MENU_SCALE_STEP);
            if(!overlay_valid_scale(value)||value==scale)return MENU_NONE;
            s->ui_scale_percent=value;return MENU_SCALE_CHANGED;
        }
        if(s->selection==SETTING_AUTO_ICONS&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)){
            s->auto_icons=!s->auto_icons;return MENU_AUTO_ICONS_CHANGED;
        }
        if(s->selection==SETTING_ICONS&&(button==PAD_A||button==PAD_LEFT||button==PAD_RIGHT)) {
            s->playstation_icons=(s->playstation_icons+(button==PAD_LEFT?2:1))%3;
            s->auto_icons=0;
            return MENU_STYLE_CHANGED;
        }
        if(button!=PAD_A)return MENU_NONE;
        if(s->selection==SETTING_SHORTCUT) {
            s->capture_target=0;
            s->capturing=1;s->capture_ready=0;s->capture_mask=0;s->capture_since=0;
            s->capture_error=0;s->armed=0;return MENU_CHANGED;
        }
        s->page=PAGE_MAIN;s->selection=MAIN_SETTINGS;s->armed=0;return MENU_CHANGED;
    }
    if(s->page==PAGE_FAVORITE_SEARCH){
        int ids[FAV_CATALOG_COUNT];
        int count=fav_filter_items(s->fav_search_category,s->fav_search_query,ids,FAV_CATALOG_COUNT);
        if(button==PAD_X){if(fav_query_backspace(s->fav_search_query)){if(s->selection>1)s->selection=1;s->armed=0;return MENU_CHANGED;}return MENU_NONE;}
        if(button==PAD_Y){if(fav_query_append(' ',s->fav_search_query,sizeof(s->fav_search_query))){if(s->selection>1)s->selection=1;s->armed=0;return MENU_CHANGED;}return MENU_NONE;}
        if(button==PAD_LB||button==PAD_RB){if(s->fav_search_query[0]){s->fav_search_query[0]=0;if(s->selection>1)s->selection=1;s->armed=0;return MENU_CHANGED;}return MENU_NONE;}
        if(s->selection==0&&(button==PAD_LEFT||button==PAD_RIGHT)){
            s->fav_search_category=(s->fav_search_category+(button==PAD_LEFT?FAV_CAT_COUNT-1:1))%FAV_CAT_COUNT;
            s->selection=0;s->armed=0;return MENU_CHANGED;
        }
        if(s->selection==1&&(button==PAD_LEFT||button==PAD_RIGHT)){
            s->fav_carousel_index=(s->fav_carousel_index+(button==PAD_LEFT?FAV_CAROUSEL_COUNT-1:1))%FAV_CAROUSEL_COUNT;
            s->armed=0;return MENU_CHANGED;
        }
        if(button!=PAD_A)return MENU_NONE;
        s->armed=0;
        if(s->selection==0){
            s->fav_search_category=(s->fav_search_category+1)%FAV_CAT_COUNT;return MENU_CHANGED;
        }
        if(s->selection==1){
            fav_carousel_apply(s->fav_carousel_index,s->fav_search_query,sizeof(s->fav_search_query));
            return MENU_CHANGED;
        }
        if(s->selection==count+2){
            s->page=PAGE_MAIN;if(s->layout_style!=LAYOUT_CLASSIC){s->topbar_tab=TOPBAR_QUICK;s->selection=0;}else s->selection=MAIN_RESUME;
            return MENU_CHANGED;
        }
        if(s->selection>=2&&s->selection<=count+1){
            int id=ids[s->selection-2];
            if(s->fav_search_mode)return menu_execute_favorite_item(s,id);
            fav_toggle_pin(s->favorites,&s->favorite_count,id);
            return MENU_FAVORITES_CHANGED;
        }
        return MENU_NONE;
    }
    if(button!=PAD_A)return MENU_NONE;
    if(s->page==PAGE_SCREENSHOT){
        if(s->selection==0){s->armed=0;return MENU_OPEN_SCREENSHOTS;}
        s->page=PAGE_MAIN;s->selection=MAIN_SCREENSHOT;s->armed=0;return MENU_CHANGED;
    }
    if(s->page==PAGE_RESET){
        s->armed=0;
        if(s->selection==1)return MENU_RESET_SETTINGS;
        menu_return_setting(s,SETTING_RESET);return MENU_CHANGED;
    }
    if(menu_power_page(s)) {
        if(s->shutdown_countdown||s->selection==0){menu_cancel_shutdown(s);s->selection=menu_power_selection(s);s->page=PAGE_MAIN;s->armed=0;return MENU_CHANGED;}
        s->shutdown_holding=1;s->shutdown_hold_since=0;s->shutdown_progress=0;return MENU_CHANGED;
    }
    if(s->page==PAGE_RESTART) {
        if(s->selection==1)return menu_close(s,MENU_RESTART);
        s->page=PAGE_MAIN;s->selection=MAIN_RESTART;s->armed=0;return MENU_CHANGED;
    }
    if(s->page==PAGE_FIGHT_REPORT){
        if(s->selection==0)return MENU_FIGHT_REPORT_RETRY;
        if(s->selection==1)return MENU_FIGHT_EXPORT;
        if(s->selection==2)return MENU_FIGHT_REPORT_REFRESH;
        s->page=PAGE_MAIN;if(s->layout_style!=LAYOUT_CLASSIC){s->topbar_tab=TOPBAR_QUICK;s->selection=4;}else s->selection=MAIN_RESUME;s->armed=0;return MENU_CHANGED;
    }
    if(s->page==PAGE_MAIN&&s->layout_style!=LAYOUT_CLASSIC){
        switch(s->topbar_tab){
            case TOPBAR_QUICK:
                if(s->selection==0)return menu_close(s,MENU_RESUME);
                if(s->selection==1)return MENU_SCREENSHOT;
                if(s->selection==2){s->page=PAGE_RESTART;s->selection=0;s->armed=0;return MENU_CHANGED;}
                if(s->selection==3){s->page=PAGE_QUIT;s->selection=0;s->armed=0;return MENU_CHANGED;}
                if(s->selection==4){s->page=PAGE_FIGHT_REPORT;s->selection=0;s->armed=0;return MENU_FIGHT_REPORT_OPEN;}
                if(s->selection==5+s->favorite_count){
                    s->page=PAGE_FAVORITE_SEARCH;s->selection=0;s->fav_search_mode=0;s->fav_search_category=FAV_CAT_ALL;s->fav_search_query[0]=0;s->armed=0;return MENU_CHANGED;
                }
                if(s->selection>=5&&s->selection<5+s->favorite_count)return menu_execute_favorite_item(s,s->favorites[s->selection-5]);
                break;
            case TOPBAR_LOBBY:
                if(s->selection==0){menu_open_lobby(s,1,0);return MENU_CHANGED;}
                if(s->selection==1){s->page=PAGE_LOBBY;s->selection=1;s->armed=0;return MENU_LOBBY_FILTER_CHANGED;}
                if(s->selection==2){s->page=PAGE_STREAM_PRESETS;s->selection=0;s->armed=0;return MENU_CHANGED;}
                if(s->selection==3){s->page=PAGE_HOST_FIGHT;s->selection=5;s->armed=0;return MENU_CHANGED;}
                break;
            case TOPBAR_CHEATS:
                if(!menu_is_top_edge_layout(s)||s->cheats_subtab==0){
                    if(s->selection==0)return MENU_CHEAT_STAMINA;
                    if(s->selection==1)return MENU_CHEAT_HEALTH;
                    if(s->selection==2)return MENU_NEXT_HIT_KO;
#ifdef UFC4_OVERLAY
                    if(s->selection==3){s->unlock_dlc=!s->unlock_dlc;return MENU_UNLOCK_DLC_CHANGED;}
                    if(s->selection==4){s->page=PAGE_BACKUPS;s->selection=0;s->armed=0;return MENU_BACKUP_OPEN;}
#else
                    if(s->selection==3){s->page=PAGE_BACKUPS;s->selection=0;s->armed=0;return MENU_BACKUP_OPEN;}
                    if(s->selection==4){s->page=PAGE_FIGHTER_STATS;s->stat_category=0;s->selection=0;s->armed=0;return MENU_CHANGED;}
#endif
                    break;
                }
#ifndef UFC4_OVERLAY
                if(s->cheats_subtab==1){
                    if(s->selection==0||s->selection==1){s->career_kind=s->selection;s->armed=0;return MENU_CAREER_ADD;}
                    if(s->selection==2){s->armed=0;return MENU_CAREER_LONGEVITY;}
                    if(s->selection==3){s->training_multiplier_index=(s->training_multiplier_index+1)%4;return MENU_TRAINING_MULTIPLIER;}
                    if(s->selection==4){s->move_xp_multiplier_index=(s->move_xp_multiplier_index+1)%4;return MENU_MOVE_XP_MULTIPLIER;}
                    if(s->selection==5){s->career_kind=6;s->armed=0;return MENU_CAREER_ADD;}
                    if(s->selection==6){s->career_kind=5;s->armed=0;return MENU_CAREER_ADD;}
                    if(s->selection==7){s->career_kind=2;s->armed=0;return MENU_CAREER_ADD;}
                    if(s->selection==8){s->career_kind=3;s->armed=0;return MENU_CAREER_ADD;}
                    break;
                }
                if(s->selection==0){s->armed=0;return MENU_CAREER_STATS_MAX;}
                if(s->selection==1){s->armed=0;return MENU_CAREER_STATS_BOOST;}
                if(s->selection>=2){
                    int cat=s->cheats_subtab-1;
                    s->stat_edit_index=menu_stat_cat_start(cat)+(s->selection-2);
                    s->stat_edit_delta=5;s->armed=0;return MENU_CAREER_STAT_ADJUST;
                }
#endif
                break;
            case TOPBAR_PHOTO:{
                int photo_item=topbar_photo_item(s,s->selection);
                if(photo_item==0){s->page=PAGE_PHOTO;s->selection=0;s->armed=0;return MENU_CHANGED;}
                if(photo_item==1)return MENU_PHOTO_FREEZE;
                if(photo_item==2){s->page=PAGE_PHOTO_EFFECTS;s->selection=0;s->armed=0;return MENU_CHANGED;}
                if(photo_item==3){s->page=PAGE_PHOTO_WATERMARK;s->selection=0;s->armed=0;return MENU_CHANGED;}
                if(photo_item==4){s->fpv_mode=(s->fpv_mode+1)%5;s->armed=0;return MENU_FPV_CAMERA_CHANGED;}
                if(photo_item==5){s->fpv_auto_trigger=(s->fpv_auto_trigger+1)%4;s->armed=0;return MENU_FPV_TUNE_CHANGED;}
                if(photo_item==6){s->fpv_hide_head=!s->fpv_hide_head;s->armed=0;return MENU_FPV_TUNE_CHANGED;}
                if(photo_item==7){s->fpv_pitch_deg=(s->fpv_pitch_deg>=45)?-45:(s->fpv_pitch_deg+5);s->armed=0;return MENU_FPV_TUNE_CHANGED;}
                if(photo_item==8){s->fpv_height_offset_cm=(s->fpv_height_offset_cm>=40)?-40:(s->fpv_height_offset_cm+5);s->armed=0;return MENU_FPV_TUNE_CHANGED;}
                if(photo_item==9){s->fpv_fwd_offset_cm=(s->fpv_fwd_offset_cm>=80)?-150:(s->fpv_fwd_offset_cm+5);s->armed=0;return MENU_FPV_TUNE_CHANGED;}
                if(photo_item==10){int v=(s->fpv_fov_deg>=60&&s->fpv_fov_deg<=110)?s->fpv_fov_deg:90;s->fpv_fov_deg=(v>=110)?60:(v+5);s->armed=0;return MENU_FPV_TUNE_CHANGED;}
                if(photo_item==11){int g=(s->fpv_grapple_cm<0)?45:(s->fpv_grapple_cm==0?65:s->fpv_grapple_cm);s->fpv_grapple_cm=(g>=100)?-1:(g+5);s->armed=0;return MENU_FPV_TUNE_CHANGED;}
                if(photo_item==12){s->photo_hud_style=(s->photo_hud_style+1)%5;s->hud_preview_mode=1;s->armed=0;return MENU_FPV_TUNE_CHANGED;}
                if(photo_item==13){s->fpv_hud_style=(s->fpv_hud_style+1)%4;s->fpv_hud_ghost=0;s->hud_preview_mode=2;s->fpv_hud_tab=2;s->fpv_hud_sel=0;s->armed=0;return MENU_FPV_TUNE_CHANGED;}
                if(photo_item==14){int op=menu_hud_opacity(s)+5;if(op>85)op=20;s->hud_opacity=op;s->armed=0;return MENU_FPV_TUNE_CHANGED;}
                if(photo_item==15){s->fpv_head_feel=(s->fpv_head_feel+1)%3;s->armed=0;return MENU_FPV_TUNE_CHANGED;}
                if(photo_item==16){s->fpv_show_cage=!s->fpv_show_cage;s->armed=0;return MENU_FPV_TUNE_CHANGED;}
                break;
            }
            case TOPBAR_SETTINGS:
                if(menu_is_top_edge_layout(s)){
                    int spage=topbar_settings_page(s),row=s->selection,id=menu_setting_id(spage,row);
                    if(id==SETTING_EXPERIMENTAL){s->page=PAGE_EXPERIMENTAL;s->selection=0;s->armed=0;return MENU_CHANGED;}
                    s->page=PAGE_SETTINGS;s->selection=id;
                    int res=menu_button(s,button,down);
                    if(s->game_icons_from_overlay_change){s->game_icons_return_page=PAGE_MAIN;s->game_icons_return_selection=row;}
                    if(s->page==PAGE_SETTINGS){s->page=PAGE_MAIN;s->topbar_tab=TOPBAR_SETTINGS;s->selection=row;}
                    return res;
                }
                if(s->selection==0){s->layout_style=next_layout_for_style(s->layout_style,0);s->master_preset=PRESET_CUSTOM;return MENU_LAYOUT_STYLE_CHANGED;}
                if(s->selection==1){s->page=PAGE_APPEARANCE;s->selection=0;s->armed=0;return MENU_CHANGED;}
                if(s->selection==2){s->page=PAGE_CONTROLS;s->selection=0;s->armed=0;return MENU_CHANGED;}
                s->page=PAGE_SETTINGS_HOME;s->selection=0;s->armed=0;return MENU_CHANGED;
        }
    }
    switch(s->selection) {
        case MAIN_RESUME:return menu_close(s,MENU_RESUME);
        case MAIN_SCREENSHOT:return MENU_SCREENSHOT;
        case MAIN_RESTART:s->page=PAGE_RESTART;s->selection=0;s->armed=0;return MENU_CHANGED;
        case MAIN_PHOTO:s->page=PAGE_PHOTO;s->selection=0;s->armed=0;return MENU_CHANGED;
        case MAIN_CHEATS:s->page=PAGE_CHEATS;s->selection=0;s->armed=0;return MENU_CHANGED;
        case MAIN_LOBBY:menu_open_lobby(s,1,0);return MENU_CHANGED;
        case MAIN_SETTINGS:s->page=s->settings_legacy?PAGE_SETTINGS:PAGE_SETTINGS_HOME;s->selection=SETTING_ICONS;s->armed=0;return MENU_CHANGED;
        case MAIN_REBOOT:case MAIN_SHUTDOWN:menu_cancel_shutdown(s);s->page=s->selection==MAIN_REBOOT?PAGE_REBOOT:PAGE_SHUTDOWN;s->selection=0;s->armed=0;return MENU_CHANGED;
        case MAIN_QUIT:return menu_close(s,MENU_QUIT);
        default:return MENU_NONE;
    }
}
static int menu_lobby_stick(MenuState *s,uint32_t direction){
    if(s->page!=PAGE_LOBBY||direction==PAD_UP||direction==PAD_DOWN)
        return menu_button(s,direction,1);
    if(!s->visible||!s->armed||s->capturing)return MENU_NONE;
    if(s->selection>=1&&s->selection<=3){
        int next=s->selection+(direction==PAD_LEFT?-1:direction==PAD_RIGHT?1:0);
        if(next>=0&&next<=3&&next!=s->selection){s->selection=next;return MENU_CHANGED;}
        return MENU_NONE;
    }
    return menu_button(s,direction,1);
}
static int menu_favorite_search_char(MenuState *s,int ch){
    if(!s->visible||s->page!=PAGE_FAVORITE_SEARCH)return 0;
    size_t len=0;while(s->fav_search_query[len]&&len+1<sizeof(s->fav_search_query))++len;
    if(ch=='\b'){if(len==0)return 0;s->fav_search_query[len-1]=0;s->selection=0;return 1;}
    if((ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')||(ch>='0'&&ch<='9')||ch==' '){
        if(len+1>=sizeof(s->fav_search_query))return 0;
        if(ch==' '&&len==0)return 0;
        s->fav_search_query[len]=(char)ch;s->fav_search_query[len+1]=0;s->selection=0;return 1;
    }
    return 0;
}
#endif
