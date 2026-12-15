/* In-process quit menu for the verified Kyty UFC6 3309ab23f build. */
#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <wctype.h>
#include <xinput.h>
#include <shellapi.h>
#include <objbase.h>
#include "exact_hooks.h"
#include "menu_state.h"
#include "keyboard_navigation.h"
#include "southpaw_input.h"
#include "southpaw_avatar.h"
#include "input_icons.h"
#include "input_icon_policy.h"
#include "lobby_bridge.h"
#include "fight_report_export.h"
#include "log_file.h"
#include "overlay_widget.h"
#include "restart_client.h"
#include "avatar_readback.h"
#include "xinput_menu.h"
#include "gamebar_shortcut.h"
#include "gamebar_monitor.h"
#include "launcher_dialog.h"
#include "launch_config.h"
#include "screenshot_folder.h"
#include "live_cheats.h"
#include "career_cheats.h"
#include "game_icons.h"
#include "icons_process_env.h"
#include "save_backups.h"
#include "overlay_version.h"
#include "game_version.h"
#include "overlay_preferences.h"
#include "controller_artwork.h"
#include "lobby_brand_data.h"
#include "lobby_poster_data.h"
#include "startup_options.h"
#include "progression_notice.h"
#include "instant_replay_gate.h"
#include "blood_gore_mod.h"
#include "bare_knuckle.h"
#include "startup_prompts.h"
#include "photo_mode.h"
#include "replay_controls.h"
#include "audio_focus.h"
#include "audio_session_mute.h"
#include "photo_effects_settings.h"
#include "photo_panel_controls.h"
#include <math.h>
static StartupOptions startup_options;
static InstantReplayGate instant_replay_gate;
static ULONGLONG progression_notice_retry_tick;
static ULONGLONG progression_notice_trace_tick;
static unsigned long progression_notice_last_calls;
static int progression_notice_last_state;
static const char *progression_notice_last_error;
static int bare_knuckle_last_state=-1;
#if !defined(QUIT_MENU_TEST) && !defined(UFC4_OVERLAY)
#define UFC6_ENGINE_COMPAT_IMPL
#include "engine_fingerprint.h"
#else
int engine_fingerprint(void){return 0;}
#ifdef UFC4_OVERLAY
static uintptr_t engine_new_button_rva(void){return 0;}
#endif
#endif
#ifdef UFC4_OVERLAY
extern void ufc4_start_report_watcher(void);
extern void ufc4_install_sdl_hooks(int (*is_open)(void));
extern int ufc4_sync_skip_movies(int change);
extern void ufc4_set_unlock_enabled(int enabled);
#define OVERLAY_GAME_NAME L"UFC 4"
#define OVERLAY_BRAND_SUB L"UFC 4 OVERLAY"
#define OVERLAY_APP_TITLE L"UFC 4 Parsectagon Overlay"
#define OVERLAY_REPORT_DIR L"UFC4"
#else
#define OVERLAY_GAME_NAME L"UFC 6"
#define OVERLAY_BRAND_SUB L"UFC 6 OVERLAY"
#define OVERLAY_APP_TITLE L"UFC 6 Parsectagon Overlay"
#define OVERLAY_REPORT_DIR L"UFC6"
#endif

#define WM_MENU_ACTION (WM_APP + 40)
#define WM_MENU_TOGGLE (WM_APP + 41)
#define WM_SCREENSHOT_READY (WM_APP + 42)
#define WM_BINDING_ACTION (WM_APP + 43)
#define WM_FIGHT_REPORT_READY (WM_APP + 44)
#define BUTTON_RVA 0x126f040
#define AXIS_RVA 0x126f270
#define DISCONNECT_RVA 0x126ef60
#define CONTROLLER_RVA 0x3937c90
#define NEW_CONTROLLER_RVA 0x2cc1780
#define NEW_SECOND_CONTROLLER_RVA 0x2cc1788
#define NEW_SECOND_ID_RVA 0x1a7a198

typedef void (*ButtonFn)(void *, int, uint32_t, bool);
typedef void (*AxisFn)(void *, int, int, int);
typedef void (*DisconnectFn)(void *, int);
typedef DWORD (WINAPI *XStateFn)(DWORD, XINPUT_STATE *);
static ButtonFn original_button;
static AxisFn original_axis;
static DisconnectFn original_disconnect;
static CRITICAL_SECTION lock;
static MenuState menu;
static int native_icon_input;
static OverlayPreferences preferences;
static OverlayTheme current_theme;
static __thread OverlayTheme paint_theme;
static wchar_t theme_path[MAX_PATH];
static wchar_t performance_bin[LAUNCH_PATH];
#ifdef QUIT_MENU_TEST
static PerformanceSettings test_performance_saved={.crowd_off=1,.drs_off=1,.render_scale=133};
static int test_performance_saves,test_performance_restarts;
#endif
static BindingLatch pad_bindings[BIND_COUNT][20],key_bindings[BIND_COUNT];
static uint64_t next_theme_read;
static int key_capture_ready;static uint32_t captured_key;
#ifdef QUIT_MENU_TEST
static unsigned char test_keys[256];
#endif

static HINSTANCE instance;
static HWND game_window, overlay;
static DWORD ui_thread;
static volatile LONG fight_report_busy;
static int fight_report_ok;
static wchar_t fight_report_message[120];
static wchar_t fight_report_last_status[120];
static void log_line(const char *line);
static int auto_report_armed=1;
static volatile LONG auto_report_saved;
static volatile LONG auto_result_saved;
static wchar_t auto_result_path[MAX_PATH];
static ULONGLONG auto_report_finished_at,auto_report_retry_at,next_auto_state_poll;
static int auto_report_failures;
static FightMods fight_mods=FIGHT_MODS_NONE; /* Guarded by lock. */
static int fight_mods_known; /* Only a fight the overlay watched from the start is described. */

static const wchar_t *assist_setting_value(const MenuState *s,int id,wchar_t *buf,size_t count){
    AssistTiming c=assist_timing_normalize(s->no_slowmo_assists,s->assist_speed_percent,s->assist_duration_percent);
    if(id==SETTING_ASSIST_TEST_PRESET)return assist_timing_preset_label(assist_timing_preset(c));
    if(id==SETTING_NO_SLOWMO_ASSISTS)return assist_timing_speed_label(c.mode);
    swprintf(buf,count,L"%d%%",id==SETTING_ASSIST_SPEED_PERCENT?c.speed_percent:c.duration_percent);return buf;
}
static const wchar_t *assist_setting_description(int id){
    if(id==SETTING_ASSIST_TEST_PRESET)return L"Experimental speed / event-cap presets. Stock restores both native arguments. Compare one variable at a time.";
    if(id==SETTING_ASSIST_SPEED_PERCENT)return L"Set a custom assist simulation speed (25-100%, 5% steps). Selecting this value activates Custom speed.";
    if(id==SETTING_ASSIST_DURATION_PERCENT)return L"Scale the native assist event duration cap (50-200%, 5% steps). This is not a direct denial-window adjustment.";
    return L"Choose native slowdown, 50%, 75%, real-time or Custom. Event-cap tests are configured below.";
}

static const wchar_t *remove_gloves_description(int enabled){
    if(enabled){
        int result=bare_knuckle_state();
        if(result==BARE_CONFLICT)return L"Glove removal could not verify the Lua assembly data. No foreign changes are overwritten; UFC 6 01.006 is verified.";
        if(result==BARE_UNSUPPORTED)return L"Glove removal is unavailable on this emulator build.";
        if(result!=BARE_READY)return L"Return to the main menu and wait for glove removal to be ready before loading a fresh fight. Hand blood/cuts remain limited.";
        return L"Glove removal is ready. Load a fresh fight from the main menu; Restart Fight reuses meshes. Hand blood/cuts remain limited.";
    }
    return L"Gloves return on freshly loaded fighters after restoration at the main menu. Separate from combat rules; hand blood/cuts remain limited.";
}

/* Prefix a setting's help text with what the memory tuner really achieved. */
static int tuning_group(int id){
    return id==SETTING_BLOOD_GORE?BLOOD_GROUP_GORE:id==SETTING_NO_DOCTOR_STOPPAGE?BLOOD_GROUP_DOCTOR:
        id==SETTING_REF_STOPPAGE?BLOOD_GROUP_REF_STOP:id==SETTING_HIDE_REFEREE?BLOOD_GROUP_HIDE_REF:
        id==SETTING_FIGHT_RULESET?BLOOD_GROUP_RULESET:id==SETTING_AI_STYLE?BLOOD_GROUP_AI:-1;
}
static const wchar_t *tuning_description(int id,const wchar_t *base,wchar_t *buf,size_t count){
    BloodGoreTargets t=blood_gore_targets();int group=tuning_group(id);
    int active=group==BLOOD_GROUP_GORE?t.level!=BLOOD_GORE_NORMAL:group==BLOOD_GROUP_DOCTOR?t.no_doc:group==BLOOD_GROUP_REF_STOP?t.ref_stop:
        group==BLOOD_GROUP_HIDE_REF?t.hide_ref:group==BLOOD_GROUP_RULESET?t.ruleset:group==BLOOD_GROUP_AI?t.ai_style:0;
    if(!active)return base;
    int applied=(int)InterlockedCompareExchange(&blood_gore_applied[group],0,0),total=blood_gore_group_total(group);
    int n=applied?swprintf(buf,count,L"%d/%d values applied at last check. %ls",applied,total,base):
        swprintf(buf,count,L"Not applied yet; waiting for a live fight. %ls",base);
    return n<0?base:buf;
}

static FightReportSummary latest_report;
static int test_fight_report_override;
static void refresh_fight_report_summary(void){
    if(test_fight_report_override)return;
    FightReportSummary snap={0};
    fight_report_read_latest(&snap);
    if(snap.available&&(InterlockedCompareExchange(&fight_report_busy,0,0)||(auto_report_retry_at!=AUTO_REPORT_STOPPED&&GetTickCount64()<auto_report_retry_at))&&snap.upload_state==REPORT_UPLOAD_SAVED_LOCAL)
        snap.upload_state=REPORT_UPLOAD_WAITING;
    EnterCriticalSection(&lock);latest_report=snap;LeaveCriticalSection(&lock);
}
static HFONT font_title, font_body, font_small, font_main, font_settings, font_stat_label, font_stat_value;
static HFONT font_sets[3][5];static __thread int frame_font_index;
static uint64_t toast_until;
#ifdef QUIT_MENU_TEST
static int test_photo_help_override,test_require_renderer;
#endif
static XStateFn xstate;
static wchar_t log_path[MAX_PATH];
static wchar_t settings_path[MAX_PATH];
static LobbySnapshot lobby_view,lobby_display;
static wchar_t lobby_open_url[LOBBY_URL_LENGTH+100];
#ifdef QUIT_MENU_TEST
static wchar_t test_lobby_url[LOBBY_URL_LENGTH+100];
#endif
static int settings_save_failed;
static int welcome_pending;
static uint64_t welcome_earliest;
static GameVersion installed_game_version;
static int guide_was_down, f10_was_down;
static int test_mode;
#ifdef QUIT_MENU_TEST
static int test_guide;
static int test_gamebar_shortcut=1;
static volatile LONG test_gamebar_redirected;
static int test_raw_input;
static int test_primary_id=1,test_secondary_id=2;
static int test_folder_requests;
static int test_game_icons=GAME_ICONS_PS,test_game_icon_applies,test_text_clips;
#endif
static XINPUT_STATE raw_states[4];
static int raw_connected[4],guide_source=-1,raw_owner=-1,raw_navigation;
static uint32_t raw_previous;
static uint32_t raw_idle_previous[4];
static volatile LONG vulkan_active;
static volatile LONG screenshot_with_overlay;
static volatile LONG screenshot_request,screenshot_busy,screenshot_capable;
static int screenshot_capturing(void){return InterlockedCompareExchange(&screenshot_busy,0,0)!=0;}
static wchar_t status_text[120];
static wchar_t last_screenshot_name[128];
static PWSTR last_screenshot_path;
static uint64_t status_until;
static LiveCheats live_cheats;
static CareerSnapshot career;
static int ko_status;
static int live_status[LIVE_COUNT],live_enabled[LIVE_COUNT];
static uint64_t next_live_check;
#ifdef QUIT_MENU_TEST
static int test_live_status[LIVE_COUNT]={LIVE_OFF,LIVE_OFF};
static int test_live_requested[LIVE_COUNT];
#endif
static uint32_t render_width=MENU_BASE_WIDTH,render_height=MENU_BASE_HEIGHT;
static int engine_profile;

static void status(const wchar_t *message) {
    EnterCriticalSection(&lock);lstrcpynW(status_text,message,120);status_until=GetTickCount64()+5000;toast_until=GetTickCount64()+3000;LeaveCriticalSection(&lock);
}

/* The full stats response is scanned by a child helper. The overlay's UI and
   Vulkan present path never wait for game-memory enumeration or JSON output. */
static void launch_fight_report_upload(const wchar_t *helper,const wchar_t *path){
    if(!path||!path[0]||GetFileAttributesW(helper)==INVALID_FILE_ATTRIBUTES)return;
    wchar_t url[LOBBY_URL_LENGTH],command[LAUNCH_PATH+MAX_PATH+LOBBY_URL_LENGTH+100];
    GetPrivateProfileStringW(L"Menu",L"LobbyServerURL",L"https://parsectagon.cc",url,LOBBY_URL_LENGTH,settings_path);
    if(swprintf(command,sizeof(command)/sizeof(command[0]),
                L"\"%ls\" --upload-fight-report \"%ls\" --lobby-url \"%ls\"",helper,path,url)<0)return;
    STARTUPINFOW si={.cb=sizeof(si)};PROCESS_INFORMATION pi={0};
    wchar_t *environment=icons_process_environment();
    if(environment&&CreateProcessW(helper,command,NULL,NULL,FALSE,CREATE_NO_WINDOW|CREATE_UNICODE_ENVIRONMENT,
                                   environment,performance_bin,&si,&pi)){
        CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
    }else log_line("Fight report upload helper could not start; local report remains saved.");
    if(environment)HeapFree(GetProcessHeap(),0,environment);
}
static void launch_lobby_account(const wchar_t *operation){
#ifdef QUIT_MENU_TEST
    if(test_mode){status(L"Test account action requested; no browser or key changed.");return;}
#endif
    wchar_t helper[LAUNCH_PATH+40],url[LOBBY_URL_LENGTH],command[LAUNCH_PATH+LOBBY_URL_LENGTH+120];
    swprintf(helper,LAUNCH_PATH+40,L"%ls\\ufc6_menu_icons.exe",performance_bin);
    if(GetFileAttributesW(helper)==INVALID_FILE_ATTRIBUTES){status(L"Account helper is missing. Reinstall the overlay.");return;}
    GetPrivateProfileStringW(L"Menu",L"LobbyServerURL",L"https://parsectagon.cc",url,LOBBY_URL_LENGTH,settings_path);
    if(swprintf(command,sizeof(command)/sizeof(command[0]),L"\"%ls\" %ls --lobby-url \"%ls\"",helper,operation,url)<0)return;
    STARTUPINFOW si={.cb=sizeof(si)};PROCESS_INFORMATION pi={0};
    if(CreateProcessW(helper,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,performance_bin,&si,&pi)){
        CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
        lobby_bridge_refresh();
    }else status(L"Could not start Parsectagon account setup.");
}
static DWORD WINAPI fight_report_worker(void *unused){
    int automatic=(intptr_t)unused!=0;
    ULONGLONG started=GetTickCount64();
    wchar_t helper[LAUNCH_PATH+40],temp[MAX_PATH],report[MAX_PATH];
    wchar_t command[LAUNCH_PATH+2*MAX_PATH+LOBBY_URL_LENGTH+1400],lobby_upload_url[LOBBY_URL_LENGTH];
    swprintf(helper,LAUNCH_PATH+40,L"%ls\\ufc6_menu_icons.exe",performance_bin);
    GetPrivateProfileStringW(L"Menu",L"LobbyServerURL",L"https://parsectagon.cc",
                             lobby_upload_url,LOBBY_URL_LENGTH,settings_path);
    char changes[400]="";
    EnterCriticalSection(&lock);
    if(!fight_mods_known||!fight_mods_json(&fight_mods,changes,sizeof(changes)))changes[0]=0;
    LeaveCriticalSection(&lock);
    fight_report_set_overlay_changes(changes);
    fight_report_ok=0;
    lstrcpyW(fight_report_message,L"Could not start the fight-report helper.");
    const wchar_t *version=installed_game_version.known?installed_game_version.label:L"unknown";
    if(automatic&&!InterlockedCompareExchange(&auto_result_saved,0,0)){
        wchar_t result_error[160];
        ULONGLONG result_started=GetTickCount64();
        if(fight_report_export_result(version,engine_profile==3,auto_result_path,MAX_PATH,
                                      result_error,160)){
            InterlockedExchange(&auto_result_saved,1);
            status(L"Fight result saved; collecting full statistics...");
            char timing[210];
            snprintf(timing,sizeof(timing),
                     "Automatic fight result: saved, native_elapsed_ms=%llu, finish_observed_to_result_ms=%llu.",
                     (unsigned long long)(GetTickCount64()-result_started),
                     (unsigned long long)(GetTickCount64()-auto_report_finished_at));
            log_line(timing);
            launch_fight_report_upload(helper,auto_result_path);
        }else log_line("Automatic fight result: not ready; complete capture will still be attempted.");
    }
    if(GetFileAttributesW(helper)!=INVALID_FILE_ATTRIBUTES&&GetTempPathW(MAX_PATH,temp)&&
       GetTempFileNameW(temp,L"u6r",0,report)){
        wchar_t overlay_argument[1000]=L"";
        if(changes[0]){
            /* The JSON has quotes but no backslashes, so escaping the quotes is enough. */
            size_t n=(size_t)swprintf(overlay_argument,1000,L" --overlay-changes \"");
            for(const char *c=changes;*c&&n<995;++c){if(*c=='"')overlay_argument[n++]=L'\\';overlay_argument[n++]=(wchar_t)*c;}
            overlay_argument[n++]=L'"';overlay_argument[n]=0;
        }
        if(automatic&&InterlockedCompareExchange(&auto_result_saved,0,0))
            swprintf(command,sizeof(command)/sizeof(command[0]),
                     L"\"%ls\" --export-fight-report --auto-fight-report --game-version \"%ls\" --report \"%ls\" --preliminary-report \"%ls\" --lobby-url \"%ls\"%ls",
                     helper,version,report,auto_result_path,lobby_upload_url,overlay_argument);
        else
            swprintf(command,sizeof(command)/sizeof(command[0]),
                     L"\"%ls\" --export-fight-report %ls--game-version \"%ls\" --report \"%ls\"%ls",
                     helper,automatic?L"--auto-fight-report ":L"",version,report,overlay_argument);
        STARTUPINFOW si={.cb=sizeof(si)};PROCESS_INFORMATION pi={0};
        wchar_t *environment=icons_process_environment();
        if(environment&&CreateProcessW(helper,command,NULL,NULL,FALSE,CREATE_NO_WINDOW|CREATE_UNICODE_ENVIRONMENT,
                                       environment,performance_bin,&si,&pi)){
            CloseHandle(pi.hThread);
            DWORD waited=WaitForSingleObject(pi.hProcess,60000);
            DWORD state=(DWORD)GetPrivateProfileIntW(L"FightReport",L"State",0,report);
            if(waited==WAIT_OBJECT_0&&state==2){
                fight_report_ok=1;
                lstrcpyW(fight_report_message,L"Complete report saved in Documents\\UFC Parsectagon Overlay\\" OVERLAY_REPORT_DIR L"\\Fight Reports.");
            }else{
                GetPrivateProfileStringW(L"FightReport",L"Message",L"Complete report could not be captured.",
                                         fight_report_message,120,report);
            }
            CloseHandle(pi.hProcess);
        }
        if(environment)HeapFree(GetProcessHeap(),0,environment);
        DeleteFileW(report);
    }
    int gave_up=0;
    if(automatic){
        if(fight_report_ok){
            InterlockedExchange(&auto_report_saved,1);
            swprintf(fight_report_message,120,L"Fight report saved automatically in %llu s.",
                     (unsigned long long)((GetTickCount64()-started+500)/1000));
        }else{
            unsigned delay=fight_report_retry_delay(++auto_report_failures);
            auto_report_retry_at=delay?GetTickCount64()+delay:AUTO_REPORT_STOPPED;
            if(!delay){gave_up=1;lstrcpyW(fight_report_message,L"Full fight statistics were not captured. Use Retry in Fight report.");}
        }
        char timing[200];
        ULONGLONG finished=auto_report_finished_at;
        snprintf(timing,sizeof(timing),"Automatic fight report: %s, helper_elapsed_ms=%llu, finish_observed_to_result_ms=%llu.",
                 fight_report_ok?"saved":gave_up?"stopped after repeated failures":"retry pending",(unsigned long long)(GetTickCount64()-started),
                 (unsigned long long)(finished?GetTickCount64()-finished:0));
        log_line(timing);
    }
    InterlockedExchange(&fight_report_busy,0);
    if(!automatic||fight_report_ok||gave_up)PostThreadMessageW(ui_thread,WM_FIGHT_REPORT_READY,(WPARAM)fight_report_ok,0);
    return 0;
}

static int foreground(void);
static void log_line(const char *line);
static void refresh_live_cheats(void){
    EnterCriticalSection(&lock);
#ifdef QUIT_MENU_TEST
    if(test_mode){memcpy(live_status,test_live_status,sizeof(live_status));for(int i=0;i<LIVE_COUNT;++i)live_enabled[i]=test_live_requested[i]||test_live_status[i]==LIVE_LAUNCHER||test_live_status[i]==LIVE_GAME;LeaveCriticalSection(&lock);return;}
#endif
    live_cheats_tick(&live_cheats);
    ReplaySnapshot ko_replay;replay_snapshot(&ko_replay);
    int previous_ko=ko_status;ko_status=live_ko_poll(foreground()&&!IsIconic(game_window)&&!menu.photo_active&&!ko_replay.available&&fight_report_match_state()!=3);
    if(previous_ko==1&&ko_status!=1)status(ko_status==2?L"Knockout triggered. Next hit KO disarmed.":L"Next hit KO cancelled or expired.");
    CareerSnapshot before=career;career_cheats_tick();career_cheats_snapshot(&career);
    CareerDiagnostics diagnostic;career_cheats_diagnostics(&diagnostic);
    static int last_career_diagnostic=-1;static uint64_t next_career_diagnostic;
    if(diagnostic.reason!=last_career_diagnostic&&GetTickCount64()>=next_career_diagnostic){
        char line[200];snprintf(line,sizeof(line),"Career binding: reason=%s hooks=%d probes=%u ready=%d status=%d.",career_cheats_diagnostic_name(diagnostic.reason),diagnostic.hooks,diagnostic.probes,career.ready,career.status);log_line(line);
        last_career_diagnostic=diagnostic.reason;next_career_diagnostic=GetTickCount64()+5000;
    }
    if(career.ready&&(!before.ready||before.balance[0]!=career.balance[0]||before.balance[1]!=career.balance[1])){
        char line[120];snprintf(line,sizeof(line),"Career balances verified: money=%u skill_points=%u.",career.balance[0],career.balance[1]);log_line(line);
    }
    if(career.ready&&(!before.ready||before.sparring_grades_ready!=career.sparring_grades_ready)){
        char line[120];snprintf(line,sizeof(line),"Sparring grade binding: verified=%d upgradable=%u.",career.sparring_grades_ready,career.sparring_grades_completed);log_line(line);
    }
    if(career.longevity_blocked>before.longevity_blocked)log_line("Career longevity protection blocked a decrease.");
    if(before.status==CAREER_PENDING&&career.status!=CAREER_PENDING){
        status(career.status==CAREER_ADDED?L"Career change applied once. The game saves normally.":career.status==CAREER_LIMIT?L"Addition cancelled: the game's balance limit was reached.":L"Addition cancelled: career changed or refresh timed out.");
        log_line(career.status==CAREER_ADDED?"Career change applied once.":"Pending career addition cancelled or rejected.");
    }
    for(int i=0;i<LIVE_COUNT;++i){live_status[i]=live_cheats.flags[i].status;live_enabled[i]=live_cheats.flags[i].requested||live_status[i]==LIVE_LAUNCHER||live_status[i]==LIVE_GAME;}
    LeaveCriticalSection(&lock);
}
static void change_live_cheat(int which){
    if(!test_mode&&!foreground())return;
    EnterCriticalSection(&lock);
#ifdef QUIT_MENU_TEST
    if(test_mode){if(test_live_status[which]!=LIVE_LAUNCHER&&test_live_status[which]!=LIVE_UNSUPPORTED){test_live_requested[which]=!(test_live_requested[which]||test_live_status[which]==LIVE_GAME);if(test_live_status[which]!=LIVE_WAIT)test_live_status[which]=test_live_requested[which]?LIVE_ON:LIVE_OFF;}}
    else
#endif
    live_cheats_toggle(&live_cheats,which);
    LeaveCriticalSection(&lock);refresh_live_cheats();
    EnterCriticalSection(&lock);int value=live_status[which],enabled=live_enabled[which];LeaveCriticalSection(&lock);
    status((value==LIVE_ON||value==LIVE_WAIT)&&enabled?(which==LIVE_STAMINA?L"Infinite stamina enabled for Player 1.":L"No damage enabled for Player 1."):
        (value==LIVE_OFF||value==LIVE_RESTORING||value==LIVE_WAIT)&&!enabled?L"Cheat disabled for Player 1.":value==LIVE_LAUNCHER?L"Disable this cheat in PORTHEON, then restart the game.":
        value==LIVE_GAME?L"The game/practice settings still enable this flag.":value==LIVE_RESTORING?L"Waiting to disable the controlled fighter flags.":value==LIVE_WAIT?L"Waiting for the fight binding update.":L"In-fight cheats require an active fight in the Octagon.");
}
static void add_career_value(void){
#ifdef UFC4_OVERLAY
    status(L"Career cheats are not yet available in UFC 4.");
    return;
#endif
    if(!test_mode&&!foreground())return;
    EnterCriticalSection(&lock);int kind=menu.career_kind,move_group=menu.move_group_index;uint32_t amount=(kind==CAREER_GRADES||kind==CAREER_MOVES)?0:kind==CAREER_DAYS?7:kind==CAREER_FITNESS?10000:menu_career_amount(&menu,kind);int ok=0;
#ifdef QUIT_MENU_TEST
    if(test_mode){if(kind==CAREER_MOVES&&career.moves_ready){career.moves_upgradable=0;career.status=CAREER_ADDED;ok=1;}else if(kind==CAREER_GRADES&&career.sparring_grades_ready){career.sparring_grades_completed=0;career.status=CAREER_ADDED;ok=1;}else if(kind==CAREER_DAYS&&career.training_ready){career.training_days=7;career.status=CAREER_ADDED;ok=1;}else if(kind==CAREER_FITNESS&&career.fitness_ready){career.fitness=10000;career.status=CAREER_ADDED;ok=1;}else if(kind<2&&career.ready&&amount<=career.maximum[kind]-career.balance[kind]){career.balance[kind]+=amount;career.status=CAREER_ADDED;ok=1;}}
    else
#endif
    {ok=kind==CAREER_MOVES?career_cheats_max_moves_group(move_group):kind==CAREER_GRADES?career_cheats_grade_a():kind==CAREER_DAYS?career_cheats_restore_days():kind==CAREER_FITNESS?career_cheats_restore_fitness():career_cheats_add(kind,amount);career_cheats_snapshot(&career);}
    int result=career.status,grades_ready=career.sparring_grades_ready,moves_ready=career.moves_ready;uint32_t grade_count=career.sparring_grades_completed;LeaveCriticalSection(&lock);
    if(!test_mode){CareerDiagnostics diagnostic;career_cheats_diagnostics(&diagnostic);char line[240];snprintf(line,sizeof(line),"Career action: kind=%d amount=%u queued=%d ready=%d status=%d reason=%s hooks=%d probes=%u.",kind,amount,ok,career.ready,result,career_cheats_diagnostic_name(diagnostic.reason),diagnostic.hooks,diagnostic.probes);log_line(line);}
    if(kind==CAREER_GRADES&&!test_mode){char line[140];snprintf(line,sizeof(line),"Grade A request: queued=%d verified=%d upgradable=%u status=%d.",ok,grades_ready,grade_count,result);log_line(line);}
    status(ok?(test_mode?L"Career test addition applied.":L"Addition queued. Resume and reopen a career screen to apply."):
        result==CAREER_LIMIT?L"This amount exceeds the game's balance limit.":result==CAREER_PENDING?L"An addition is already pending. Resume the game to apply it.":kind==CAREER_MOVES?(moves_ready?L"All learned moves are already 5★.":L"Move XP unavailable: open a Career screen first."):kind==CAREER_GRADES?(grades_ready?L"All sparring grades are already A.":L"Sparring grades unavailable: career data could not be verified."):result==CAREER_UNSUPPORTED?L"Career cheats unavailable: loaded game code did not match.":L"Career data could not be verified. Export a support report from Settings.");
}
static const wchar_t *move_group_label(int g){static const wchar_t *names[]={L"All moves",L"Punches",L"Kicks",L"Clinch",L"Takedowns",L"Ground",L"Submissions",L"Combos"};return names[g>=0&&g<8?g:0];}
static int ufc4_row_unavailable(int page,int index,int setting_id){
#ifdef UFC4_OVERLAY
    if(page==PAGE_CHEATS&&index>=3&&index<=11)return 1;
    if(setting_id==SETTING_LAUNCHER||
       setting_id==SETTING_DECISION_REPLAY||setting_id==SETTING_INSTANT_REPLAY||setting_id==SETTING_NO_SLOWMO_ASSISTS||setting_id==SETTING_ASSIST_TEST_PRESET||setting_id==SETTING_ASSIST_SPEED_PERCENT||setting_id==SETTING_ASSIST_DURATION_PERCENT||setting_id==SETTING_BLOOD_GORE||setting_id==SETTING_NO_DOCTOR_STOPPAGE||setting_id==SETTING_HIDE_GAME_HUD||setting_id==SETTING_FIGHT_SPEED||setting_id==SETTING_REF_STOPPAGE||setting_id==SETTING_FIGHT_RULESET||setting_id==SETTING_REMOVE_GLOVES||setting_id==SETTING_AI_STYLE||setting_id==SETTING_BROADCAST_FOV||setting_id==SETTING_HIDE_REFEREE||setting_id==SETTING_STARTUP_PATCH||
       setting_id==SETTING_UPDATE||setting_id==SETTING_DIAGNOSTICS)return 1;
#else
    (void)page;(void)index;(void)setting_id;
#endif
    return 0;
}
static void format_number(uint32_t value,wchar_t *out){
    wchar_t digits[16];swprintf(digits,16,L"%u",value);size_t n=wcslen(digits),j=0;
    for(size_t i=0;i<n;++i){out[j++]=digits[i];if(i+1<n&&(n-i-1)%3==0)out[j++]=L',';}out[j]=0;
}
static void stop_live_cheats(void){
    EnterCriticalSection(&lock);
#ifdef QUIT_MENU_TEST
    if(test_mode){career.longevity_enabled=0;career.longevity_requested=0;for(int i=0;i<LIVE_COUNT;++i){test_live_requested[i]=0;if(test_live_status[i]==LIVE_ON)test_live_status[i]=LIVE_OFF;}}
    else
#endif
    {live_cheats_stop(&live_cheats);career_cheats_cancel();}
    LeaveCriticalSection(&lock);refresh_live_cheats();
}
typedef struct {
    void *controller;
    int id, used;
    uint32_t buttons;
    int axes[6];
} InputDevice;
static InputDevice devices[16];
static int menu_device = -1;
static int wait_guide_release;
static int wait_access_release;
static int wait_access_guide_release;
static uint64_t next_gamebar_read;
static int gamebar_conflict;
static int launcher_setup_active;
static uintptr_t engine_base;
static int engine_parsec;
static void *native_manager;
static void *native_secondary_manager;
static int native_primary_id=-1,native_secondary_id=-1;
static int input_redirected(void){
#ifdef QUIT_MENU_TEST
    if(test_mode)return InterlockedCompareExchange(&test_gamebar_redirected,0,0)!=0;
#endif
    return gamebar_input_redirected();
}

static void log_line(const char *line) {log_file_append(log_path,line);}
/* Bounded lifecycle records preserve the original log lines for support tools. */
static void log_timeline(const char *event){
 SYSTEMTIME utc;GetSystemTime(&utc);
 EnterCriticalSection(&lock);int photo=menu.photo_active,frozen=menu.photo_frozen,hud=menu.photo_hud,cage=menu.photo_cage,page=menu.page,visible=menu.visible,include_ui=menu.screenshot_include_ui;LeaveCriticalSection(&lock);
 char line[360];snprintf(line,sizeof(line),"Timeline UTC=%04u-%02u-%02uT%02u:%02u:%02u.%03uZ tick=%llu event=%s photo=%d frozen=%d hud_hidden=%d cage_visible=%d page=%d menu=%d include_ui=%d",utc.wYear,utc.wMonth,utc.wDay,utc.wHour,utc.wMinute,utc.wSecond,utc.wMilliseconds,(unsigned long long)GetTickCount64(),event,photo,frozen,hud,cage,page,visible,include_ui);log_line(line);
}
static int read_gamebar(void){
#ifdef QUIT_MENU_TEST
    if(test_mode)return test_gamebar_shortcut;
#endif
    return gamebar_shortcut_read();
}
static void refresh_gamebar(void){
    int value=read_gamebar();
    EnterCriticalSection(&lock);menu.gamebar_shortcut=value;LeaveCriticalSection(&lock);
}
static void change_gamebar(void){
    if(!test_mode&&!foreground())return;
    int before=read_gamebar();LONG result=ERROR_INVALID_DATA;
    if(before>=0){
#ifdef QUIT_MENU_TEST
        if(test_mode){test_gamebar_shortcut=!before;result=ERROR_SUCCESS;}else
#endif
        result=gamebar_shortcut_write(!before);
    }
    refresh_gamebar();
    if(result==ERROR_SUCCESS){
        status(before?L"Game Bar controller shortcut Off. Win+G still works.":L"Game Bar controller shortcut On. Guide may conflict.");
        log_line(before?"Windows Game Bar controller shortcut disabled.":"Windows Game Bar controller shortcut enabled.");
    }else status(L"Windows Game Bar setting could not be changed.");
}
static InputDevice *device_for(void *controller, int id) {
    for (int i = 0; i < 16; ++i)
        if (devices[i].used && devices[i].controller == controller && devices[i].id == id)
            return &devices[i];
    for (int i = 0; i < 16; ++i) if (!devices[i].used) {
        memset(&devices[i],0,sizeof(devices[i]));
        devices[i].used = 1; devices[i].controller = controller; devices[i].id = id;
        for (int a = 0; a < 6; ++a) devices[i].axes[a] = a < 4 ? 128 : 0;
        return &devices[i];
    }
    return NULL;
}
/* Only exact, verified engine profiles enable these read-only identity offsets.
 * SDL instance IDs are arbitrary; they are not player numbers. */
static void refresh_native_players(void){
#ifdef QUIT_MENU_TEST
    if(test_mode){native_manager=(void*)1;native_primary_id=test_primary_id;native_secondary_id=test_secondary_id;return;}
#endif
    native_primary_id=-1;native_secondary_id=-1;native_manager=NULL;native_secondary_manager=NULL;
    if(!engine_base||engine_profile<1||engine_profile>3)return;
    HANDLE self=GetCurrentProcess();void *manager=NULL;int primary=-1;
    uintptr_t controller_rva=engine_profile==3?NEW_CONTROLLER_RVA:CONTROLLER_RVA;
    if(!ReadProcessMemory(self,(void*)(engine_base+controller_rva),&manager,sizeof(manager),NULL)||!manager)return;
    if(!ReadProcessMemory(self,(BYTE*)manager+(engine_profile==3?0x30:0x28),&primary,sizeof(primary),NULL))return;
    native_manager=manager;native_primary_id=primary;
    if(engine_parsec){int state[2];if(ReadProcessMemory(self,(void*)(engine_base+0x3c04008),state,sizeof(state),NULL)&&state[1])native_secondary_id=state[0];}
    if(engine_profile==3){
        void *second=NULL;int id=-1;
        if(ReadProcessMemory(self,(void*)(engine_base+NEW_SECOND_CONTROLLER_RVA),&second,sizeof(second),NULL)&&second&&
           ReadProcessMemory(self,(void*)(engine_base+NEW_SECOND_ID_RVA),&id,sizeof(id),NULL)){
            native_secondary_manager=second;native_secondary_id=id;
        }
    }
}
static int native_player(const InputDevice *d){
    if(d->controller==native_secondary_manager&&native_secondary_manager&&d->id==native_secondary_id)return 2;
    if(d->controller!=native_manager||d->id<0)return 0;
    return d->id==native_primary_id?1:d->id==native_secondary_id?2:0;
}
static int native_allowed(const InputDevice *d){return menu_controller_allowed(&menu,native_player(d));}
static int raw_allowed(int slot){return menu_controller_allowed(&menu,slot+1);}
static uint32_t raw_menu_buttons(int slot);
static void reset_menu_owner(void){
    menu_device=-1;raw_owner=-1;raw_previous=0;raw_navigation=0;
    for(int slot=0;slot<4;++slot){raw_idle_previous[slot]=raw_menu_buttons(slot);if(raw_connected[slot])raw_navigation=1;}
    menu.armed=0;wait_access_release=1;wait_access_guide_release=1;
}
static int foreground(void) {
    HWND f = GetForegroundWindow();
    if(!f)return 0;
    if(f==game_window||f==overlay)return 1;
    DWORD pid=0;GetWindowThreadProcessId(f,&pid);
    return pid==GetCurrentProcessId();
}
/* Sample the game's presented frame. Desktop GetPixel misses exclusive
 * fullscreen frames and only saw the Online underline after minimizing. */
static volatile LONG online_frame_selected=-1,online_frame_tick;
static volatile LONG online_frame_logged;
__declspec(dllexport) BOOL Ufc6OnlineTabProbeRequest(void){
#if !UFC6_ENABLE_LOBBY
    return FALSE;
#else
    if(!game_window||!IsWindowVisible(game_window)||IsIconic(game_window))return FALSE;
    EnterCriticalSection(&lock);int needed=!menu.visible&&!menu.draining;LeaveCriticalSection(&lock);
    return needed;
#endif
}
__declspec(dllexport) void Ufc6OnlineTabFrame(const void *pixels,BOOL rgba){
    if(!pixels)return;
    if(!InterlockedExchange(&online_frame_logged,1))log_line("Online tab Vulkan frame probe active.");
    const unsigned char *p=pixels;int match=0;
#ifdef UFC4_OVERLAY
    for(int i=0;i<6;++i){
        int red=p[i*4+(rgba?0:2)],green=p[i*4+1],blue=p[i*4+(rgba?2:0)];
        if(green>180&&green>red+60&&blue>100)++match;
    }
    int br=p[24+(rgba?0:2)],bg=p[25],bb=p[24+(rgba?2:0)];
    int badge_ok=(br>150&&bg<55&&bb<55&&br>bg+100&&br>bb+100);
    InterlockedExchange(&online_frame_selected,match>=4&&badge_ok);
#else
    for(int i=0;i<7;++i){
        int red=p[i*4+(rgba?0:2)],green=p[i*4+1],blue=p[i*4+(rgba?2:0)];
        if(red>160&&green>65&&blue<100&&red>green+50&&green>blue+25)++match;
    }
    InterlockedExchange(&online_frame_selected,match>=5);
#endif
    InterlockedExchange(&online_frame_tick,(LONG)GetTickCount());
}
static int online_tab_selected(void){
    if(!game_window||!IsWindowVisible(game_window)||IsIconic(game_window))return -1;
    LONG age=(LONG)GetTickCount()-InterlockedCompareExchange(&online_frame_tick,0,0);
    if(age<0||age>1200)return -1;
    return InterlockedCompareExchange(&online_frame_selected,0,0);
}
static void log_online_focus(const char *phase){
    HWND f=GetForegroundWindow();DWORD pid=0;wchar_t cls[80]=L"";
    if(f){GetWindowThreadProcessId(f,&pid);GetClassNameW(f,cls,80);}
    char line[200];snprintf(line,sizeof(line),"Online takeover %s: game=%p foreground=%p pid=%lu class=%ls",phase,(void*)game_window,(void*)f,(unsigned long)pid,cls);
    log_line(line);
}
/* All callers hold lock, including calls into the original controller mutex. */
static void neutralize(void) {
    for (int i = 0; i < 16; ++i) if (devices[i].used) {
        InputDevice *d = &devices[i];
        original_button(d->controller, d->id, 0x0010fffeu, false);
        for (int a = 0; a < 6; ++a)
            original_axis(d->controller, d->id, a, a < 4 ? 128 : 0);
    }
}
static int renderer_input_ready(void){
#ifdef QUIT_MENU_TEST
    if(test_mode&&!test_require_renderer)return 1;
#endif
    return InterlockedCompareExchange(&vulkan_active,0,0)!=0;
}
static void lobby_rebuild_display(void){
    static const wchar_t *regions[]={L"",L"Europe",L"North America",L"South America"};
    static const wchar_t *ranks[]={L"",L"provisional",L"bronze",L"silver",L"gold",L"platinum",L"diamond",L"champion"};
    static const wchar_t *modes[]={L"",L"ranked",L"casual"};
    lobby_display=lobby_view;lobby_display.room_count=0;
    int region=menu.lobby_region,rank=menu.lobby_rank,mode=menu.lobby_mode;
    if(region<0||region>=4)region=0;if(rank<0||rank>=8)rank=0;if(mode<0||mode>=3)mode=0;
    for(int i=0;i<lobby_view.room_count&&i<LOBBY_MAX_ROOMS;++i){const LobbyRoom *room=&lobby_view.rooms[i];
        if(region&&_wcsicmp(room->region,regions[region]))continue;
        if(rank&&_wcsicmp(room->qualified?room->rank:L"provisional",ranks[rank]))continue;
        if(mode&&_wcsicmp(room->mode[0]?room->mode:L"ranked",modes[mode]))continue;
        lobby_display.rooms[lobby_display.room_count++]=*room;
    }
    menu.lobby_room_count=lobby_display.room_count;
    if(menu.selection>=menu_rows(&menu))menu.selection=menu_rows(&menu)-1;
}
static void action(int result) {
    if(result==MENU_STREAM_PRESET_APPLY){
        apply_parsec_preset(menu.selection);
        status(menu.selection==PARSEC_PRESET_RESTORE?L"Parsec settings restored from backup":L"Parsec streaming preset applied to config");
        return;
    }
    if(result==MENU_HOST_ROOM_PUBLISH){
        apply_parsec_preset(menu.host_preset);
        menu.page=PAGE_LOBBY;
        menu.selection=0;
        status(menu.host_mode?L"Ranked room published! Waiting for challengers...":L"Casual room published! Waiting for challengers...");
        return;
    }
    if(result==MENU_LOBBY_FILTER_CHANGED){lobby_rebuild_display();return;}
    if(result==MENU_LOBBY_OPEN_ROOM){
        lobby_open_url[0]=0;
        int selected=menu.selection;
        if(selected>=4&&selected<4+lobby_display.room_count)lobby_room_url(lobby_view.url,lobby_display.rooms[selected-4].id,lobby_open_url,sizeof(lobby_open_url)/sizeof(lobby_open_url[0]));
        else if(selected==0||menu.page==PAGE_LOBBY_HOME){wchar_t probe[LOBBY_URL_LENGTH+100];if(lobby_room_url(lobby_view.url,L"probe",probe,sizeof(probe)/sizeof(probe[0])))lstrcpynW(lobby_open_url,lobby_view.url,sizeof(lobby_open_url)/sizeof(lobby_open_url[0]));}
    }
    if(result==MENU_OPEN&&!renderer_input_ready()){
        menu.visible=0;menu.draining=0;menu.armed=0;reset_menu_owner();
        log_line("Menu opening blocked: Vulkan renderer is inactive; game input remains available.");return;
    }
    southpaw_input_block(menu.visible||menu.draining||photo_mode_blocks_input());
    /* Log page transitions only; no watermark/player name is recorded. */
    static int diagnostic_page=-1;
    if(result!=MENU_NONE&&diagnostic_page!=menu.page){diagnostic_page=menu.page;
        if(menu.page==PAGE_PHOTO||menu.page==PAGE_PHOTO_CONTROLS||menu.page==PAGE_PHOTO_EFFECTS||menu.page==PAGE_PHOTO_WATERMARK){char line[160];snprintf(line,sizeof(line),"Photo tools: page=%d row=%d active=%d filter=%d strength=%d",menu.page,menu.selection,menu.photo_active,menu.effects.preset,menu.effects.strength);log_line(line);}}
    if(result==MENU_ACCESS_CHANGED)reset_menu_owner();
    if (result != MENU_NONE) PostThreadMessageW(ui_thread, WM_MENU_ACTION, result, 0);
}
static void navigate_device(int index,uint32_t pressed,int stick){
    const uint32_t navigation[]={PAD_B,PAD_LB,PAD_RB,PAD_LT,PAD_RT,PAD_UP,PAD_DOWN,PAD_LEFT,PAD_RIGHT,PAD_STICK_UP,PAD_STICK_DOWN,PAD_STICK_LEFT,PAD_STICK_RIGHT,PAD_A,PAD_X,PAD_Y};
    if(wait_access_release||!native_allowed(&devices[index])||launcher_setup_active||input_redirected()||!menu.visible||!menu.armed||menu.capturing||!(pressed&(PAD_B|PAD_LB|PAD_RB|PAD_LT|PAD_RT|PAD_UP|PAD_DOWN|PAD_LEFT|PAD_RIGHT|PAD_STICK_UP|PAD_STICK_DOWN|PAD_STICK_LEFT|PAD_STICK_RIGHT|PAD_A|PAD_X|PAD_Y)))return;
    if(raw_navigation){
        if(raw_owner>=0)return;
        /* Guide can be reported by an XInput bridge while actual navigation
         * arrives through SDL/HID. Whichever path sees a fresh action owns it. */
        raw_navigation=0;raw_owner=-1;
        log_line("Guide navigation acquired through engine controller input.");
    }
    if(menu_device<0)menu_device=index;
    if(menu_device!=index)return;
    for(unsigned i=0;i<sizeof(navigation)/sizeof(navigation[0]);++i)if(pressed&navigation[i]){action(stick?menu_lobby_stick(&menu,navigation[i]):menu_button(&menu,navigation[i],1));break;}
}
static void hooked_button(void *controller, int id, uint32_t button, bool down) {
    EnterCriticalSection(&lock);
    InputDevice *d = device_for(controller, id);
    if (d) {
        uint32_t before = d->buttons;
        d->buttons = down ? before | button : before & ~button;
        int index = (int)(d - devices);
        if(down&&(button&~before)&&native_allowed(d))native_icon_input=1;
        if(down&&menu.visible&&menu.online_takeover&&menu.layout_style==LAYOUT_CLASSIC&&(button&(PAD_LB|PAD_RB))){
            action(menu_close(&menu,MENU_RESUME));
            menu.draining=0;
        }
        if(down)navigate_device(index,button&~before,0);
    }
    if (!menu.visible && !menu.draining && !photo_mode_blocks_input())
        original_button(controller, id, button, down);
    LeaveCriticalSection(&lock);
}
static void hooked_axis(void *controller, int id, int axis, int value) {
    EnterCriticalSection(&lock);
    InputDevice *d = device_for(controller, id);
    if (d && axis >= 0 && axis < 6){
        uint32_t before=native_menu_stick(d->axes[0],d->axes[1]);
        uint32_t before_trig=native_menu_triggers(d->axes[4],d->axes[5]);
        d->axes[axis]=value;
        if(native_allowed(d)&&((axis<2&&(native_menu_stick(d->axes[0],d->axes[1])&~before))||((axis==4||axis==5)&&(native_menu_triggers(d->axes[4],d->axes[5])&~before_trig))))native_icon_input=1;
        if(axis<2)navigate_device((int)(d-devices),native_menu_stick(d->axes[0],d->axes[1])&~before,1);
        else if(axis==4||axis==5)navigate_device((int)(d-devices),native_menu_triggers(d->axes[4],d->axes[5])&~before_trig,0);
    }
    if (!menu.visible && !menu.draining && !photo_mode_blocks_input())
        original_axis(controller, id, axis, value);
    LeaveCriticalSection(&lock);
}
static void hooked_disconnect(void *controller, int id) {
    EnterCriticalSection(&lock);
    for (int i = 0; i < 16; ++i)
        if (devices[i].used && devices[i].controller == controller && devices[i].id == id) {
            devices[i].used = 0;
            if (menu.visible && menu_device == i) {
                action(menu_close(&menu,MENU_RESUME));
            }
        }
    original_disconnect(controller, id);
    LeaveCriticalSection(&lock);
}

static BOOL CALLBACK find_window(HWND w, LPARAM unused) {
    DWORD pid = 0;
    wchar_t cls[80];
    (void)unused;
    GetWindowThreadProcessId(w, &pid);
    GetClassNameW(w, cls, 80);
    if (pid == GetCurrentProcessId() && IsWindowVisible(w) &&
        GetWindow(w, GW_OWNER) == NULL && lstrcmpW(cls, L"SDL_app") == 0) {
        game_window = w;
        return FALSE;
    }
    return TRUE;
}
static HFONT render_font(HFONT f){int role=f==font_title?0:f==font_small?2:f==font_stat_label?3:f==font_stat_value?4:1;HFONT scaled=font_sets[frame_font_index][role];return scaled?scaled:f;}
static void text(HDC dc, HFONT f, const wchar_t *str, RECT r, COLORREF color, UINT flags) {
    flags|=DT_NOPREFIX;
    HFONT previous = SelectObject(dc, render_font(f));
    SetTextColor(dc, color);
    if(!(flags&DT_WORDBREAK))flags|=DT_SINGLELINE;
#ifdef QUIT_MENU_TEST
    if(test_mode&&(flags&DT_SINGLELINE)){TEXTMETRICW metrics;if(GetTextMetricsW(dc,&metrics)&&metrics.tmHeight>r.bottom-r.top){++test_text_clips;char diagnostic[200];snprintf(diagnostic,sizeof(diagnostic),"Text height overflow: %ls height=%ld box=%ld top=%ld",str,metrics.tmHeight,r.bottom-r.top,r.top);log_line(diagnostic);}}
#endif
    DrawTextW(dc, str, -1, &r, flags);
    SelectObject(dc, previous);
}
static void button_icon(HDC dc,int x,int y,int back,int playstation){controller_artwork_draw(dc,x,y,30,30,back?PAD_B:PAD_A,playstation);}
static void dpad_icon(HDC dc,int x,int y,int ps){controller_artwork_draw(dc,x,y,30,30,0,ps);}
static const wchar_t *menu_overlay_icons_label(int style){return style==OVERLAY_ICONS_PLAYSTATION?L"PlayStation":style==OVERLAY_ICONS_KEYBOARD?L"Keyboard":L"Xbox";}
/* The parameter deliberately replaces the live path, so every write below stays in the staged copy. */
static BOOL write_settings(const wchar_t *settings_path) {
    EnterCriticalSection(&lock); int training_setting=menu_training_multiplier(&menu),move_xp_setting=menu_move_xp_multiplier(&menu),longevity_setting=career.longevity_requested,ps=menu.playstation_icons,auto_icons=menu.auto_icons,scale=menu_scale(&menu),auto_launch=menu_auto_launch(&menu),guide_enabled=menu_guide_enabled(&menu),startup_popups=menu.startup_popups,skip_splashes=menu.skip_splashes,suppress_online_notices=menu.suppress_online_notices,first_only=menu.first_player_only,include_ui=menu.screenshot_include_ui,mute_background=menu.mute_background,decision_replays=menu.decision_replays,instant_replay=menu.instant_replay,no_slowmo=menu.no_slowmo_assists,assist_speed=menu.assist_speed_percent,assist_duration=menu.assist_duration_percent,blood_gore=menu.blood_gore_level,no_doc=menu.no_doctor_stoppage,hide_hud=menu.hide_game_hud,fight_speed=menu.fight_speed,ref_stop=menu.ref_stoppage_mode,fight_ruleset=menu.fight_ruleset,no_gloves=menu.remove_gloves,ai_style=menu.ai_fight_style,bc_fov=menu.broadcast_fov,hide_ref=menu.hide_referee,replay_step=menu.replay_step_index,replace_online=menu.replace_online_tab,unlock_dlc=menu.unlock_dlc,open_fav_first=menu.open_favorites_first,photo_hud_style=menu.photo_hud_style,fpv_hud_style=menu.fpv_hud_style,hud_opacity=menu_hud_opacity(&menu),fav_count=menu.favorite_count,fav_ids[MENU_MAX_FAVORITES];for(int i=0;i<fav_count&&i<MENU_MAX_FAVORITES;++i)fav_ids[i]=menu.favorites[i];uint32_t chord=menu_shortcut(&menu); LeaveCriticalSection(&lock);
    wchar_t value[24];swprintf(value,24,L"0x%08lx",(unsigned long)chord);
    BOOL saved=WritePrivateProfileStringW(L"Menu",L"ButtonIcons",menu_overlay_icons_label(ps),settings_path);
    saved=WritePrivateProfileStringW(L"Menu",L"AutoDetectInputIcons",auto_icons?L"1":L"0",settings_path)&&saved;
    saved=WritePrivateProfileStringW(L"Menu",L"OpeningShortcut",value,settings_path)&&saved;
    swprintf(value,24,L"%d",scale);
    saved=WritePrivateProfileStringW(L"Menu",L"UIScale",value,settings_path)&&saved;
    saved=WritePrivateProfileStringW(L"Menu",L"AutoLaunchAfterRestart",auto_launch?L"1":L"0",settings_path)&&saved;
    saved=WritePrivateProfileStringW(L"Menu",L"SkipStartupSplashes",skip_splashes?L"1":L"0",settings_path)&&saved;
    saved=WritePrivateProfileStringW(L"Menu",L"SuppressOnlineNotices",suppress_online_notices?L"1":L"0",settings_path)&&saved;
    saved=WritePrivateProfileStringW(L"Menu",L"StartupSkipPopups",startup_popups?L"1":L"0",settings_path)&&saved;
    saved=WritePrivateProfileStringW(L"Menu",L"OfferDecisionReplays",decision_replays?L"1":L"0",settings_path)&&saved;
    saved=WritePrivateProfileStringW(L"Menu",L"InstantReplayInFight",instant_replay?L"1":L"0",settings_path)&&saved;
    {wchar_t ns[8];swprintf(ns,8,L"%d",(no_slowmo>=0&&no_slowmo<=4)?no_slowmo:0);saved=WritePrivateProfileStringW(L"Menu",L"NoSlowMoAssists",ns,settings_path)&&saved;}
    {AssistTiming c=assist_timing_normalize(no_slowmo,assist_speed,assist_duration);wchar_t value[16];swprintf(value,16,L"%d",c.speed_percent);saved=WritePrivateProfileStringW(L"Menu",L"AssistCustomSpeedPercent",value,settings_path)&&saved;swprintf(value,16,L"%d",c.duration_percent);saved=WritePrivateProfileStringW(L"Menu",L"AssistEventDurationPercent",value,settings_path)&&saved;}
    {wchar_t bg[8];swprintf(bg,8,L"%d",(blood_gore>=0&&blood_gore<=4)?blood_gore:2);saved=WritePrivateProfileStringW(L"Menu",L"BloodGoreLevel",bg,settings_path)&&saved;}
    saved=WritePrivateProfileStringW(L"Menu",L"RemoveGloves",no_gloves?L"1":L"0",settings_path)&&saved;
    saved=WritePrivateProfileStringW(L"Menu",L"NoDoctorStoppages",no_doc?L"1":L"0",settings_path)&&saved;
    saved=WritePrivateProfileStringW(L"Menu",L"HideGameHudInFight",hide_hud?L"1":L"0",settings_path)&&saved;
    {wchar_t fsp[8];swprintf(fsp,8,L"%d",(fight_speed>=0&&fight_speed<=4)?fight_speed:2);saved=WritePrivateProfileStringW(L"Menu",L"FightSpeed",fsp,settings_path)&&saved;}
    {wchar_t rsp[8];swprintf(rsp,8,L"%d",(ref_stop>=0&&ref_stop<=2)?ref_stop:0);saved=WritePrivateProfileStringW(L"Menu",L"RefStoppageMode",rsp,settings_path)&&saved;}
    {wchar_t frs[8];swprintf(frs,8,L"%d",(fight_ruleset>=0&&fight_ruleset<=4)?fight_ruleset:0);saved=WritePrivateProfileStringW(L"Menu",L"FightRuleset",frs,settings_path)&&saved;}
    {wchar_t ais[8];swprintf(ais,8,L"%d",(ai_style>=0&&ai_style<=4)?ai_style:0);saved=WritePrivateProfileStringW(L"Menu",L"AiFightStyle",ais,settings_path)&&saved;}
    {wchar_t bcf[8];swprintf(bcf,8,L"%d",(bc_fov>=0&&bc_fov<=4)?bc_fov:0);saved=WritePrivateProfileStringW(L"Menu",L"BroadcastFov",bcf,settings_path)&&saved;}
    saved=WritePrivateProfileStringW(L"Menu",L"HideReferee",hide_ref?L"1":L"0",settings_path)&&saved;
    saved=WritePrivateProfileStringW(L"Menu",L"ReplaceOnlineTabWithParsectagon",replace_online?L"1":L"0",settings_path)&&saved;
    saved=WritePrivateProfileStringW(L"Menu",L"UnlockDlcVanity",unlock_dlc?L"1":L"0",settings_path)&&saved;
    saved=WritePrivateProfileStringW(L"Menu",L"OpenFavoritesFirst",open_fav_first?L"1":L"0",settings_path)&&saved;
    {wchar_t fav_buf[256];fav_serialize(fav_ids,fav_count,fav_buf,256);saved=WritePrivateProfileStringW(L"Menu",L"Favorites",fav_buf,settings_path)&&saved;}
    saved=WritePrivateProfileStringW(L"Menu",L"MuteWhenUnfocused",mute_background?L"1":L"0",settings_path)&&saved;
    swprintf(value,24,L"%d",replay_step);saved=WritePrivateProfileStringW(L"Menu",L"ReplayStepIndex",value,settings_path)&&saved;
    saved=WritePrivateProfileStringW(L"Menu",L"IncludeOverlayInScreenshots",include_ui?L"1":L"0",settings_path)&&saved;
    saved=WritePrivateProfileStringW(L"Menu",L"GuideButtonOpensMenu",guide_enabled?L"1":L"0",settings_path)&&saved;
    saved=WritePrivateProfileStringW(L"Menu",L"ControllerAccess",first_only?L"Player1":L"Either",settings_path)&&saved;
    saved=WritePrivateProfileStringW(L"Menu",L"LongevityProtection",longevity_setting?L"1":L"0",settings_path)&&saved;
    swprintf(value,24,L"%d",training_setting);saved=WritePrivateProfileStringW(L"Menu",L"TrainingRewardMultiplier",value,settings_path)&&saved;
    swprintf(value,24,L"%d",move_xp_setting);saved=WritePrivateProfileStringW(L"Menu",L"MoveXpMultiplier",value,settings_path)&&saved;
    swprintf(value,24,L"%d",menu.photo_speed);saved=WritePrivateProfileStringW(L"Menu",L"PhotoSpeed",value,settings_path)&&saved;
    swprintf(value,24,L"%d",photo_hud_style);saved=WritePrivateProfileStringW(L"Menu",L"PhotoHudStyle",value,settings_path)&&saved;
    swprintf(value,24,L"%d",fpv_hud_style);saved=WritePrivateProfileStringW(L"Menu",L"FpvHudStyle",value,settings_path)&&saved;
    swprintf(value,24,L"%d",hud_opacity);saved=WritePrivateProfileStringW(L"Menu",L"HudOpacity",value,settings_path)&&saved;
    saved=WritePrivateProfileStringW(L"Menu",L"FpvHudPin",menu.fpv_hud_pin?L"1":L"0",settings_path)&&saved;
    EnterCriticalSection(&lock);saved=photo_effects_save(&menu.effects,settings_path)&&saved;saved=preferences_save(&preferences,settings_path)&&saved; LeaveCriticalSection(&lock);
    return saved;
}
static void save_settings(void) {
    BOOL saved=FALSE,staged=FALSE;
    for(int attempt=0;attempt<3&&!saved;++attempt){
        SettingsStage stage;
        if(attempt)Sleep(15);
        if(!settings_stage_begin(settings_path,&stage))continue;
        staged=TRUE;
        if(write_settings(stage.path))saved=settings_stage_commit(settings_path,&stage);
        else settings_stage_cancel(&stage);
    }
    /* A reader can hold the INI without delete sharing, and some folders refuse new files. */
    if(!saved){saved=write_settings(settings_path);if(saved)log_line(staged?"Settings replaced in place; the INI was busy.":"Settings replaced in place; no staged copy could be made.");}
    EnterCriticalSection(&lock);settings_save_failed=!saved;LeaveCriticalSection(&lock);
    log_line(saved ? "Overlay settings saved." : "Could not save overlay settings.");
}
/* Remember every overlay change that was active at any point of the current fight. */
static void watch_fight_mods(int new_fight,int seen_from_start){
    static const int speeds[]={50,75,100,125,150};
    AssistTiming assist;int assist_speeds[]={0,50,75,100,100};
    EnterCriticalSection(&lock);
    if(new_fight){fight_mods=(FightMods)FIGHT_MODS_NONE;fight_mods_known=seen_from_start;}
    assist=assist_timing_normalize(menu.no_slowmo_assists,menu.assist_speed_percent,menu.assist_duration_percent);
    assist_speeds[4]=assist.speed_percent;
    #define ACTIVE(which) (live_status[which]==LIVE_ON||live_status[which]==LIVE_LAUNCHER||live_status[which]==LIVE_GAME)
    #define APPLIED(group) (InterlockedCompareExchange(&blood_gore_applied[group],0,0)>0)
    FightMods now={.stamina=ACTIVE(LIVE_STAMINA),.no_damage=ACTIVE(LIVE_HEALTH),.next_hit_ko_armed=ko_status==1,
        .no_doctor=menu.no_doctor_stoppage&&APPLIED(BLOOD_GROUP_DOCTOR),.remove_gloves=menu.remove_gloves,
        .speed_percent=menu.fight_speed>=0&&menu.fight_speed<=4?speeds[menu.fight_speed]:100,
        .ruleset=APPLIED(BLOOD_GROUP_RULESET)?menu.fight_ruleset:0,.ai_style=APPLIED(BLOOD_GROUP_AI)?menu.ai_fight_style:0,
        .ref_stoppage=APPLIED(BLOOD_GROUP_REF_STOP)?menu.ref_stoppage_mode:0,
        .assist_speed_percent=assist.mode?assist_speeds[assist.mode]:0,.assist_duration_percent=assist.duration_percent};
    #undef ACTIVE
    #undef APPLIED
    fight_mods_merge(&fight_mods,&now);
    LeaveCriticalSection(&lock);
}
static void avatar_change_mode(int desired){
    wchar_t error[160];int previous=avatar_readback_mode(performance_bin);
    if(previous<0){status(L"Unknown portrait repair state; no settings changed.");return;}
    if(desired==previous){status(L"Image readback is already in that mode.");return;}
#ifdef QUIT_MENU_TEST
    if(test_mode){EnterCriticalSection(&lock);menu.avatar_mode=desired;LeaveCriticalSection(&lock);
        status(L"Test portrait mode changed; no files or game were touched.");return;}
#endif
    if(southpaw_input_is_host()){
        if(!southpaw_avatar_request(game_window,instance,desired,error,160)){status(error);return;}
        EnterCriticalSection(&lock);menu_close(&menu,MENU_RESUME);LeaveCriticalSection(&lock);
        ShowWindow(overlay,SW_HIDE);return;
    }
    LaunchConfig config;
    if(!launch_config_load(performance_bin,&config)||config.custom){
        status(L"Portrait repair needs the PORTHEON launch mode.");return;}
    if(!avatar_readback_set(performance_bin,desired,error,160)){status(error);return;}
    if(!menu_restart_game(game_window,instance)){
        wchar_t rollback[160];avatar_readback_set(performance_bin,previous,rollback,160);
        status(L"Restart failed; portrait setting was rolled back.");return;
    }
    EnterCriticalSection(&lock);menu.avatar_mode=desired;menu_close(&menu,MENU_RESUME);LeaveCriticalSection(&lock);
    ShowWindow(overlay,SW_HIDE);
}
static void open_performance(void){
 PerformanceSettings values={0};int available;
#ifdef QUIT_MENU_TEST
 if(test_mode){values=test_performance_saved;available=1;}else
#endif
 available=performance_load(performance_bin,&values)==PERF_OK;
 EnterCriticalSection(&lock);menu.performance=values;menu.performance_original=values;menu.performance_available=available;menu.performance_dirty=0;menu.performance_feedback=0;LeaveCriticalSection(&lock);
 if(!available)status(L"Performance controls require the PORTHEON launcher and its settings file.");
}
static void save_performance(int restart){
 if(!test_mode&&!foreground())return;
 EnterCriticalSection(&lock);PerformanceSettings desired=menu.performance,expected=menu.performance_original;int available=menu.performance_available;LeaveCriticalSection(&lock);
 if(!available){status(L"PORTHEON performance settings are unavailable.");return;}
 int result;
#ifdef QUIT_MENU_TEST
 if(test_mode){test_performance_saved=desired;++test_performance_saves;result=PERF_OK;}else
#endif
 result=performance_save(performance_bin,&expected,&desired);
 if(result!=PERF_OK){
  status(result==PERF_CHANGED_EXTERNALLY?L"PORTHEON changed these settings. Reopen Performance to reload them.":L"Could not save performance settings. Check folder access and retry.");
  EnterCriticalSection(&lock);menu.page=PAGE_PERFORMANCE;menu.selection=restart?PERF_RESTART:PERF_SAVE;menu.performance_feedback=result==PERF_CHANGED_EXTERNALLY?3:2;menu.armed=0;LeaveCriticalSection(&lock);return;
 }
 EnterCriticalSection(&lock);menu.performance_original=desired;menu.performance_dirty=0;menu.performance_feedback=1;menu.page=PAGE_PERFORMANCE;menu.selection=restart?PERF_RESTART:PERF_SAVE;menu.armed=0;LeaveCriticalSection(&lock);
 log_timeline(restart?"performance_saved_restart_requested":"performance_saved_next_launch");
 if(!restart){status(L"Performance settings saved for the next game launch.");return;}
#ifdef QUIT_MENU_TEST
 if(test_mode){++test_performance_restarts;status(L"Test performance restart; no game was closed.");return;}
#endif
 photo_mode_command(PHOTO_STOP);
 if(menu_restart_game(game_window,instance)){EnterCriticalSection(&lock);menu_close(&menu,MENU_RESUME);LeaveCriticalSection(&lock);ShowWindow(overlay,SW_HIDE);}
 else {EnterCriticalSection(&lock);menu.performance_feedback=4;LeaveCriticalSection(&lock);status(L"Performance settings saved. Restart the game through PORTHEON to apply.");}
}
static void shortcut_label(uint32_t chord,int ps,wchar_t *out,size_t capacity) {
    static const uint32_t buttons[]={2,4,PAD_LB,PAD_RB,PAD_MENU,PAD_UP,PAD_DOWN,PAD_LEFT,PAD_RIGHT,0x1000,PAD_B,PAD_A,0x8000};
    static const wchar_t *xbox[]={L"LS",L"RS",L"LB",L"RB",L"Menu",L"Up",L"Down",L"Left",L"Right",L"Y",L"B",L"A",L"X"};
    static const wchar_t *sony[]={L"L3",L"R3",L"L1",L"R1",L"Options",L"Up",L"Down",L"Left",L"Right",L"Triangle",L"Circle",L"Cross",L"Square"};
    out[0]=0;
    for(size_t i=0;i<sizeof(buttons)/sizeof(buttons[0]);++i)if(chord&buttons[i]){
        const wchar_t *name=ps==OVERLAY_ICONS_PLAYSTATION?sony[i]:xbox[i];
        size_t used=wcslen(out),needed=wcslen(name)+(used?3:0);
        if(used+needed>=capacity)break;
        if(used)wcscat(out,L" + ");wcscat(out,name);
    }
}
static void apply_theme(void){OverlayTheme fresh;theme_load(&fresh,theme_path,preferences.theme_choice);EnterCriticalSection(&lock);current_theme=fresh;LeaveCriticalSection(&lock);}
static void save_binding(int id,int keyboard,uint32_t value){
    EnterCriticalSection(&lock);int ok=binding_set(&preferences,id,keyboard,value);
    if(!keyboard&&id==BIND_OPEN)menu.open_chord=preferences.actions[BIND_OPEN].pad;
    memset(pad_bindings,0,sizeof(pad_bindings));memset(key_bindings,0,sizeof(key_bindings));
    LeaveCriticalSection(&lock);
    if(ok){save_settings();status(L"Keybind saved.");}else status(L"Not saved: reserved, overlapping or invalid shortcut.");
}
static void binding_hint(int id,wchar_t *out,size_t count){
    EnterCriticalSection(&lock);uint32_t key=preferences.actions[id].key;LeaveCriticalSection(&lock);
    binding_key_hint(key,out,count);
}
static const wchar_t *hide_hud_description(wchar_t *out,size_t count){
    wchar_t key[40];binding_hint(BIND_HIDE_HUD,key,40);
    swprintf(out,count,key[0]?L"Hide health bars & clock during live fights for cinematic/FPV mode. Press %ls anytime to toggle.":L"Hide health bars & clock during live fights for cinematic/FPV mode.",key);
    return out;
}
static void rounded_box(HDC dc,RECT box,int radius,COLORREF fill,COLORREF edge){
    overlay_rounded_box(dc,box,radius,fill,edge);
}
static void row_surface(HDC dc,RECT box,int style,int radius,COLORREF fill,COLORREF edge){
    overlay_row_surface(dc,box,style,radius,fill,edge);
}
static void arrow_mark(HDC dc,int x,int y,int direction,COLORREF color){
    HPEN pen=CreatePen(PS_SOLID,1,color);HGDIOBJ old=SelectObject(dc,pen);
    MoveToEx(dc,x-direction*3,y-4,NULL);LineTo(dc,x+direction*1,y);LineTo(dc,x-direction*3,y+4);
    SelectObject(dc,old);DeleteObject(pen);
}
static void toggle_switch(HDC dc,RECT row,int on,int selected){
    int y=(row.top+row.bottom)/2;RECT track={row.right-54,y-9,row.right-14,y+10};
    rounded_box(dc,track,20,on?paint_theme.accent:RGB(67,78,94),on?paint_theme.accent:RGB(88,101,119));
    int x=on?track.right-17:track.left+3;RECT thumb={x,y-6,x+14,y+8};
    rounded_box(dc,thumb,14,on?paint_theme.background:RGB(222,229,240),on?paint_theme.background:RGB(222,229,240));
    RECT label={row.right-115,row.top,row.right-64,row.bottom};
    text(dc,font_small,on?L"On":L"Off",label,selected?RGB(235,247,239):on?paint_theme.accent:RGB(157,170,188),DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
}
static void value_chip(HDC dc,RECT row,const wchar_t *label,int selected,int adjustable){
    SIZE extent={0};HFONT old=SelectObject(dc,render_font(font_small));GetTextExtentPoint32W(dc,label,(int)wcslen(label),&extent);SelectObject(dc,old);
    int width=extent.cx+(adjustable?46:24);if(width<64)width=64;if(width>226)width=226;
    int y=(row.top+row.bottom)/2;RECT box={row.right-14-width,y-12,row.right-14,y+12};
    rounded_box(dc,box,10,selected?paint_theme.focus:paint_theme.surface,selected?paint_theme.focus_border:paint_theme.border);
    RECT label_box=box;label_box.left+=adjustable?19:10;label_box.right-=adjustable?19:10;
    text(dc,font_small,label,label_box,selected?paint_theme.text:RGB(192,207,225),DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    if(adjustable){arrow_mark(dc,box.left+10,y,-1,RGB(144,170,154));arrow_mark(dc,box.right-10,y,1,RGB(144,170,154));}
}
static COLORREF lobby_rank_color(const LobbyRoom *room){
    if(!room->qualified)return RGB(140,146,157);
    if(!_wcsicmp(room->rank,L"champion"))return RGB(231,102,114);
    if(!_wcsicmp(room->rank,L"diamond"))return RGB(138,169,241);
    if(!_wcsicmp(room->rank,L"platinum"))return RGB(112,208,201);
    if(!_wcsicmp(room->rank,L"gold"))return RGB(229,185,79);
    if(!_wcsicmp(room->rank,L"silver"))return RGB(185,198,208);
    return RGB(189,129,88);
}
static void lobby_rank_icon(HDC dc,int x,int y,const LobbyRoom *room,COLORREF fill){
    COLORREF color=lobby_rank_color(room);
    POINT shield[]={{x,y-18},{x+15,y-13},{x+15,y+2},{x+12,y+10},{x,y+17},{x-12,y+10},{x-15,y+2},{x-15,y-13}};
    HPEN pen=CreatePen(PS_SOLID,2,color);HBRUSH brush=CreateSolidBrush(fill);
    HGDIOBJ old_pen=SelectObject(dc,pen),old_brush=SelectObject(dc,brush);Polygon(dc,shield,8);
    SelectObject(dc,old_brush);SelectObject(dc,old_pen);DeleteObject(brush);DeleteObject(pen);
    if(room->qualified&&!_wcsicmp(room->rank,L"bronze")){
        HPEN mark_pen=CreatePen(PS_SOLID,2,color);HGDIOBJ old=SelectObject(dc,mark_pen);
        MoveToEx(dc,x-6,y-3,NULL);LineTo(dc,x,y+4);LineTo(dc,x+6,y-3);
        SelectObject(dc,old);DeleteObject(mark_pen);
    }else{const wchar_t *symbol=!room->qualified?L"?":!_wcsicmp(room->rank,L"champion")?L"♛":!_wcsicmp(room->rank,L"diamond")?L"◆":!_wcsicmp(room->rank,L"platinum")?L"◇":!_wcsicmp(room->rank,L"gold")?L"★":L"Ⅱ";
        RECT mark={x-11,y-12,x+11,y+12};text(dc,font_small,symbol,mark,color,DT_CENTER|DT_VCENTER|DT_SINGLELINE);}
}
static void lobby_octagon(HDC dc,int x,int y,int radius,COLORREF color){
    POINT points[8];
    const int unit[]={41,100,100,41,-41,-100,-100,-41};
    const int vertical[]={-100,-41,41,100,100,41,-41,-100};
    for(int i=0;i<8;++i){points[i].x=x+unit[i]*radius/100;points[i].y=y+vertical[i]*radius/100;}
    HPEN pen=CreatePen(PS_SOLID,2,color);HGDIOBJ old_pen=SelectObject(dc,pen),old_brush=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
    Polygon(dc,points,8);SelectObject(dc,old_brush);SelectObject(dc,old_pen);DeleteObject(pen);
}
static void lobby_rank_badge(HDC dc,RECT row,const LobbyRoom *room,int focused){
    COLORREF color=lobby_rank_color(room);int x=row.right-193,y=(row.top+row.bottom)/2;
    lobby_rank_icon(dc,x,y,room,focused?paint_theme.focus:paint_theme.surface);
    wchar_t name[64];lstrcpynW(name,room->qualified?room->rank:L"Provisional",64);
    if(name[0])name[0]=(wchar_t)towupper(name[0]);
    RECT title={x+24,y-24,row.right-32,y-1},score={x+24,y-1,row.right-32,y+22};
    wchar_t rating[32];swprintf(rating,32,L"%d rating",room->rating);
    text(dc,font_small,name,title,color,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    text(dc,font_small,rating,score,focused?paint_theme.text:paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    arrow_mark(dc,row.right-18,y,1,focused?paint_theme.accent:paint_theme.muted);
}
#include "shortcut_badges.h"
static void row_geometry(int page,int index,int first,int room_count,int columns,int visible,int takeover,int *top,int *height) {
    if(page==PAGE_LOBBY){
        int bottom=takeover?328+226+214:room_count?328+((visible+columns-1)/columns-1)*226+214:488;
        *top=index==0?24:index<=3?248:index>=room_count+4?bottom+16:328+((index-first)/columns)*226;
        *height=index>=4&&index<room_count+4?214:index>=1&&index<=3?52:42;return;}
    int global_index=index;if(menu_scroll_page(page))index-=first;
    *top=page==PAGE_AVATAR_REPAIR||page==PAGE_AVATAR_ALWAYS?192+38*index:page==PAGE_WELCOME?379:page==PAGE_CHEATS?84+32*index+(first<=3&&global_index>=3?24:0):page==PAGE_MAIN?84+27*index+(index>=MAIN_REBOOT?10:0):(page==PAGE_GAME_ICONS||page==PAGE_LOBBY||page==PAGE_STARTUP||menu_setting_page(page)||page==PAGE_PHOTO||page==PAGE_PHOTO_CONTROLS||page==PAGE_PHOTO_EFFECTS||page==PAGE_PHOTO_WATERMARK||page==PAGE_PERFORMANCE||page==PAGE_SETTINGS_HOME||page==PAGE_KEYBINDS||page==PAGE_BINDING||page==PAGE_THEME)?86+32*index:page==PAGE_BACKUPS?104+40*index:(page==PAGE_PERFORMANCE_RESTART||page==PAGE_PERFORMANCE_DISCARD||page==PAGE_SCREENSHOT||page==PAGE_RESET||page==PAGE_CAREER_ADD||page==PAGE_STARTUP_CONFIRM||page==PAGE_GAME_ICONS_CONFIRM||page==PAGE_QUIT)?182+48*index:100+56*index;
    *height=page==PAGE_AVATAR_REPAIR||page==PAGE_AVATAR_ALWAYS?36:page==PAGE_WELCOME?34:page==PAGE_BACKUPS?34:page==PAGE_CHEATS?30:page==PAGE_MAIN?25:(page==PAGE_GAME_ICONS||page==PAGE_LOBBY||page==PAGE_STARTUP||menu_setting_page(page)||page==PAGE_PHOTO||page==PAGE_PHOTO_CONTROLS||page==PAGE_PHOTO_EFFECTS||page==PAGE_PHOTO_WATERMARK||page==PAGE_PERFORMANCE||page==PAGE_SETTINGS_HOME||page==PAGE_KEYBINDS||page==PAGE_BINDING||page==PAGE_THEME)?30:(page==PAGE_PERFORMANCE_RESTART||page==PAGE_PERFORMANCE_DISCARD||page==PAGE_SCREENSHOT||page==PAGE_RESET||page==PAGE_CAREER_ADD||page==PAGE_STARTUP_CONFIRM||page==PAGE_GAME_ICONS_CONFIRM||page==PAGE_QUIT)?42:50;
}
static RECT lobby_item_rect(const MenuState *s,int index,int first){
    int top,height,columns=lobby_grid_columns(s);row_geometry(PAGE_LOBBY,index,first,s->lobby_room_count,columns,lobby_visible_rooms(s),s->online_takeover,&top,&height);
    int right=(int)menu_canvas_width(s)-36,span=right-36;
    if(index==0)return (RECT){right-194,top,right,top+height};
    if(index>=1&&index<=3){int left=36+(index-1)*(span+12)/3;return (RECT){left,top,index==3?right:left+(span-24)/3,top+height};}
    if(index>=s->lobby_room_count+4){int n=index-s->lobby_room_count-4,left=36+n*(span+10)/4;return (RECT){left,top,n==3?right:left+(span-30)/4,top+height};}
    int column=(index-first)%columns,gap=14,card_width=(span-gap*(columns-1))/columns,left=36+column*(card_width+gap);
    return (RECT){left,top,left+card_width,top+height};
}
static RECT lobby_home_item_rect(const MenuState *s,int index){
    int right=(int)menu_canvas_width(s)-36,span=right-36;
    if(index<4){
        int n=index/2;
        int top=n?488:214;
        int card_pad=28;
        int inner_left=36+card_pad;
        int inner_right=right-card_pad;
        int inner_span=inner_right-inner_left;
        int gap=20;
        int half=(inner_span-gap)/2;
        int left=inner_left+(index&1)*(half+gap);
        return (RECT){left,top+138,left+half,top+138+54};
    }
    int btn_gap=14,btn_w=(span-3*btn_gap)/4,col=index-4;
    int left=36+col*(btn_w+btn_gap);
    int width=(col==3)?(right-left):btn_w;
    return (RECT){left,822,left+width,872};
}
static RECT stream_presets_item_rect(const MenuState *s,int index){
    int right=(int)menu_canvas_width(s)-36;
    if(index<4){
        int top=210+index*122;
        return (RECT){36,top,right,top+104};
    }
    return (RECT){36,718,right,718+48};
}
static RECT host_fight_item_rect(const MenuState *s,int index){
    int right=(int)menu_canvas_width(s)-36;
    if(index<5){
        int top=200+index*82;
        return (RECT){36,top,right,top+70};
    }
    if(index==5)return (RECT){36,628,right,628+56};
    return (RECT){36,698,right,698+48};
}
static int lobby_item_visible(const MenuState *s,int index,int first){return index<=3||index>=s->lobby_room_count+4||(index>=first&&index<first+lobby_visible_rooms(s));}
/* The production menu is painted into the Vulkan frame, not the hidden HWND. */
static int lobby_hit_logical(int x,int y){
    if(!menu.visible||(menu.page!=PAGE_LOBBY&&menu.page!=PAGE_LOBBY_HOME&&menu.page!=PAGE_STREAM_PRESETS&&menu.page!=PAGE_HOST_FIGHT))return -1;
    if(menu.page==PAGE_LOBBY_HOME){for(int i=0;i<8;++i){RECT box=lobby_home_item_rect(&menu,i);if(x>=box.left&&x<box.right&&y>=box.top&&y<box.bottom)return i;}return -1;}
    if(menu.page==PAGE_STREAM_PRESETS){for(int i=0;i<5;++i){RECT box=stream_presets_item_rect(&menu,i);if(x>=box.left&&x<box.right&&y>=box.top&&y<box.bottom)return i;}return -1;}
    if(menu.page==PAGE_HOST_FIGHT){for(int i=0;i<7;++i){RECT box=host_fight_item_rect(&menu,i);if(x>=box.left&&x<box.right&&y>=box.top&&y<box.bottom)return i;}return -1;}
    int first=menu_first_row(&menu);
    for(int i=0;i<menu_rows(&menu);++i){
        if(!lobby_item_visible(&menu,i,first))continue;
        RECT box=lobby_item_rect(&menu,i,first);
        if(x>=box.left&&x<box.right&&y>=box.top&&y<box.bottom)return i;
    }
    return -1;
}
static int lobby_click_logical(int x,int y){int hit=lobby_hit_logical(x,y);if(hit<0||!menu.armed)return 0;menu.selection=hit;action(menu_button(&menu,PAD_A,1));return 1;}
static void lobby_pointer_screen(POINT cursor,int clicked){
    if(!game_window||!menu.visible||(menu.page!=PAGE_LOBBY&&menu.page!=PAGE_LOBBY_HOME&&menu.page!=PAGE_STREAM_PRESETS&&menu.page!=PAGE_HOST_FIGHT))return;
    RECT viewport;if(!GetClientRect(game_window,&viewport))return;
    POINT origin={0,0};if(!ClientToScreen(game_window,&origin))return;
    uint32_t vw=(uint32_t)viewport.right,vh=(uint32_t)viewport.bottom,width,height;
    overlay_extent_for_canvas(menu_scale(&menu),menu_canvas_width(&menu),menu_canvas_height(&menu),vw,vh,&width,&height);
    if(menu.online_takeover&&vw>160&&vh>160){
        uint32_t header=vh*115/1440;if(header<72)header=72;
        width=vw*96/100;if(width>vw-32)width=vw-32;
        height=(uint32_t)((uint64_t)width*menu_canvas_height(&menu)/menu_canvas_width(&menu));
        if(height>vh-header-24){width=(uint32_t)((uint64_t)width*(vh-header-24)/height);height=vh-header-24;}
    }
    if(!width||!height)return;
    int left=origin.x+(int)(vw-width)/2,top=origin.y+(int)(vh-height)/2;
    if(menu.online_takeover){uint32_t header=vh*115/1440;if(header<72)header=72;top=origin.y+(int)header+12;}
    if(cursor.x<left||cursor.y<top||cursor.x>=left+(int)width||cursor.y>=top+(int)height)return;
    int x=(int)((int64_t)(cursor.x-left)*menu_canvas_width(&menu)/width);
    int y=(int)((int64_t)(cursor.y-top)*menu_canvas_height(&menu)/height);
    if(clicked)lobby_click_logical(x,y);
    else{int hovered=lobby_hit_logical(x,y);if(hovered>=0)menu.selection=hovered;}
}
static HBITMAP lobby_brand_bitmap(HDC dc){
    static HBITMAP cached;
    if(cached)return cached;
    BITMAPINFO info={0};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=LOBBY_BRAND_WIDTH;info.bmiHeader.biHeight=-LOBBY_BRAND_HEIGHT;
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    void *pixels=NULL;HBITMAP bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,NULL,0);
    if(!bitmap||!pixels){if(bitmap)DeleteObject(bitmap);return NULL;}
    uint32_t *target=(uint32_t *)pixels;size_t at=0,limit=(size_t)LOBBY_BRAND_WIDTH*LOBBY_BRAND_HEIGHT;
    for(size_t i=0;i<sizeof(lobby_brand_runs)/sizeof(lobby_brand_runs[0]);++i){
        const LobbyBrandRun *run=&lobby_brand_runs[i];
        if(run->length>limit-at){DeleteObject(bitmap);return NULL;}
        for(unsigned int j=0;j<run->length;++j)target[at++]=run->rgb;
    }
    if(at!=limit){DeleteObject(bitmap);return NULL;}
    cached=bitmap;return bitmap;
}
static void lobby_brand_draw(HDC dc){
    HBITMAP bitmap=lobby_brand_bitmap(dc);
    if(!bitmap){RECT fallback={36,12,410,62};text(dc,font_main,L"PARSECTAGON",fallback,RGB(244,244,246),DT_LEFT|DT_VCENTER|DT_SINGLELINE);return;}
    HDC source=CreateCompatibleDC(dc);if(!source)return;
    HGDIOBJ original=SelectObject(source,bitmap);int mode=SetStretchBltMode(dc,HALFTONE);
    StretchBlt(dc,36,4,328,68,source,0,0,LOBBY_BRAND_WIDTH,LOBBY_BRAND_HEIGHT,SRCCOPY);
    SetStretchBltMode(dc,mode);SelectObject(source,original);DeleteDC(source);
}
static void lobby_brand_mark_draw(HDC dc,int x,int y){
    HBITMAP bitmap=lobby_brand_bitmap(dc);if(!bitmap)return;
    HDC source=CreateCompatibleDC(dc);if(!source)return;
    HGDIOBJ original=SelectObject(source,bitmap);
    int mode=SetStretchBltMode(dc,HALFTONE);
    StretchBlt(dc,x,y,23,23,source,0,0,195,204,SRCCOPY);
    SetStretchBltMode(dc,mode);SelectObject(source,original);DeleteDC(source);
}
static HBITMAP lobby_poster_bitmap(HDC dc,int kind){
    static HBITMAP cached[7];
    if(kind<0||kind>=7)return NULL;
    if(cached[kind])return cached[kind];
    static const unsigned short *const pixels[]={
        lobby_arena_rgb565,lobby_portrait_striker_rgb565,lobby_portrait_grappler_rgb565,
        lobby_portrait_southpaw_rgb565,lobby_portrait_champion_rgb565,
        lobby_portrait_counter_rgb565,lobby_portrait_rookie_rgb565
    };
    int width=kind?LOBBY_PORTRAIT_WIDTH:LOBBY_POSTER_WIDTH;
    int height=kind?LOBBY_PORTRAIT_HEIGHT:LOBBY_POSTER_HEIGHT;
    BITMAPINFO info={0};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=width;info.bmiHeader.biHeight=-height;
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    void *target=NULL;HBITMAP bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&target,NULL,0);
    if(!bitmap||!target){if(bitmap)DeleteObject(bitmap);return NULL;}
    uint32_t *rgb=(uint32_t *)target;
    for(int i=0;i<width*height;++i){unsigned short value=pixels[kind][i];
        unsigned int red=(value>>11)&31u,green=(value>>5)&63u,blue=value&31u;
        rgb[i]=((red*255u/31u)<<16)|((green*255u/63u)<<8)|(blue*255u/31u);
    }
    cached[kind]=bitmap;return bitmap;
}
static void lobby_poster_image(HDC dc,int kind,RECT target){
    HBITMAP bitmap=lobby_poster_bitmap(dc,kind);if(!bitmap)return;
    HDC source=CreateCompatibleDC(dc);if(!source)return;
    HGDIOBJ old=SelectObject(source,bitmap);int mode=SetStretchBltMode(dc,HALFTONE);
    int width=kind?LOBBY_PORTRAIT_WIDTH:LOBBY_POSTER_WIDTH;
    int height=kind?LOBBY_PORTRAIT_HEIGHT:LOBBY_POSTER_HEIGHT;
    StretchBlt(dc,target.left,target.top,target.right-target.left,target.bottom-target.top,source,0,0,width,height,SRCCOPY);
    SetStretchBltMode(dc,mode);SelectObject(source,old);DeleteDC(source);
}
static int lobby_avatar_kind(const wchar_t *avatar){
    const wchar_t *const names[]={L"striker",L"grappler",L"southpaw",L"champion",L"counter",L"rookie"};
    for(int i=0;i<6;++i)if(!_wcsicmp(avatar,names[i]))return i+1;
    return 1;
}
static COLORREF lobby_title_color(const LobbyRoom *room){
    wchar_t title[96];lstrcpynW(title,room->title,96);
    for(wchar_t *p=title;*p;++p)*p=(wchar_t)towlower(*p);
    if(wcsstr(title,L"stand")||wcsstr(title,L"strik")||wcsstr(title,L"kickbox")||wcsstr(title,L"boxing"))return RGB(247,162,97);
    if(wcsstr(title,L"practice")||wcsstr(title,L"spar")||wcsstr(title,L"beginner")||wcsstr(title,L"training"))return RGB(118,205,176);
    if(wcsstr(title,L"title")||wcsstr(title,L"championship"))return RGB(234,196,123);
    if(wcsstr(title,L"grappl"))return RGB(169,154,233);
    return !_wcsicmp(room->mode,L"casual")?RGB(118,205,176):RGB(250,119,122);
}
static void lobby_record_badge(HDC dc,RECT card,const LobbyRoom *room){
    RECT badge={card.right-112,card.top+156,card.right-13,card.top+178};
    const wchar_t *labels[]={L"W",L"L",L"D"};
    COLORREF colors[]={RGB(124,220,160),RGB(245,122,128),RGB(238,193,114)};
    int counts[]={room->wins,room->losses,room->draws};
    for(int i=0;i<3;++i){int left=badge.left+i*33;RECT box={left,badge.top,left+33,badge.bottom};
        wchar_t value[20];if(i==2&&!room->draws_known)swprintf(value,20,L"–%ls",labels[i]);else swprintf(value,20,L"%d%ls",counts[i],labels[i]);
        COLORREF color=i==2&&!room->draws_known?RGB(155,158,164):colors[i];
        text(dc,font_stat_label,value,box,color,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    }
}
static void lobby_poster_fill(HDC dc,RECT area,COLORREF color){
    HBRUSH brush=CreateSolidBrush(color);FillRect(dc,&area,brush);DeleteObject(brush);
}
static void lobby_draw_room_card(HDC dc,RECT card,const LobbyRoom *room,int focused,COLORREF muted,COLORREF text_color){
    COLORREF rank_color=lobby_rank_color(room),title_color=lobby_title_color(room);
    rounded_box(dc,card,6,RGB(16,17,20),focused?RGB(245,109,116):RGB(52,56,66));
    if(focused){RECT line={card.left,card.top+7,card.left+3,card.bottom-7};lobby_poster_fill(dc,line,rank_color);}
    RECT arena={card.left+2,card.top+2,card.right-2,card.top+183};lobby_poster_image(dc,0,arena);
    RECT masthead={card.left+2,card.top+2,card.right-2,card.top+28};lobby_poster_fill(dc,masthead,RGB(10,11,13));
    RECT brand={card.left+13,card.top+4,card.left+163,card.top+26};
    text(dc,font_stat_label,L"PARSECTAGON",brand,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    wchar_t league[48];swprintf(league,48,OVERLAY_GAME_NAME L" / %ls",room->mode[0]?room->mode:L"ranked");
    RECT league_box={card.right-138,card.top+4,card.right-11,card.top+26};
    text(dc,font_stat_label,league,league_box,muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    RECT event={card.left+13,card.top+29,card.left+153,card.top+56};
    wchar_t fight_card[72];swprintf(fight_card,72,L"FIGHT CARD · %ls",room->region);
    for(wchar_t *p=fight_card;*p;++p)*p=(wchar_t)towupper(*p);
    text(dc,font_stat_label,fight_card,event,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    RECT title_badge={card.left+155,card.top+33,card.right-12,card.top+53};
    lobby_poster_fill(dc,title_badge,RGB(31,26,27));
    RECT title_rule={title_badge.left,title_badge.top,title_badge.left+3,title_badge.bottom};lobby_poster_fill(dc,title_rule,title_color);
    RECT title_text={title_badge.left+8,title_badge.top,title_badge.right-4,title_badge.bottom};
    wchar_t title[96];lstrcpynW(title,room->title,96);
    for(wchar_t *p=title;*p;++p)*p=(wchar_t)towupper(*p);
    text(dc,font_stat_label,title,title_text,title_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    int mid=(card.left+card.right)/2;
    RECT host_image={card.left+2,card.top+58,mid-22,card.top+154};
    lobby_poster_image(dc,lobby_avatar_kind(room->host_avatar),host_image);
    RECT guest_image={mid+22,card.top+58,card.right-2,card.top+154};
    if(room->guest_present)lobby_poster_image(dc,lobby_avatar_kind(room->guest_avatar),guest_image);
    else{
        lobby_poster_fill(dc,guest_image,RGB(18,22,28));
        RECT open_border={guest_image.left,guest_image.top,guest_image.right,guest_image.bottom};
        rounded_box(dc,open_border,0,RGB(18,22,28),RGB(42,48,58));
        RECT guest_role={guest_image.left+6,card.top+64,guest_image.right-6,card.top+84};
        text(dc,font_stat_label,L"CHALLENGER WANTED",guest_role,RGB(165,170,185),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        lobby_octagon(dc,(guest_image.left+guest_image.right)/2,card.top+102,15,RGB(38,44,56));
        RECT question={guest_image.left,card.top+86,guest_image.right,card.top+118};
        text(dc,font_main,L"?",question,RGB(180,185,198),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        RECT open_band={guest_image.left+14,card.top+124,guest_image.right-14,card.top+146};
        rounded_box(dc,open_band,4,RGB(20,32,26),RGB(38,92,62));
        text(dc,font_stat_label,L"● OPEN SPOT",open_band,RGB(130,225,165),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    }
    RECT versus={mid-22,card.top+58,mid+22,card.top+154};
    lobby_poster_fill(dc,versus,RGB(28,24,32));
    RECT vs_text={versus.left,versus.top+31,versus.right,versus.bottom-27};
    text(dc,font_main,L"VS",vs_text,text_color,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    lobby_rank_icon(dc,card.left+24,card.top+76,room,RGB(20,22,26));
    wchar_t rank_label[64];swprintf(rank_label,64,L"%ls · %d RP",room->qualified?room->rank:L"Provisional",room->rating);
    RECT rank_box={card.left+46,card.top+62,mid-24,card.top+91};
    text(dc,font_stat_label,rank_label,rank_box,rank_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    RECT host_role={card.left+12,card.top+101,mid-24,card.top+119};
    text(dc,font_stat_label,L"HOST",host_role,rank_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    wchar_t host_name[64];lstrcpynW(host_name,room->host,64);
    for(wchar_t *p=host_name;*p;++p)*p=(wchar_t)towupper(*p);
    RECT host_label={card.left+11,card.top+117,mid-25,card.top+146};
    text(dc,font_main,host_name,host_label,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    if(room->guest_present){
        RECT guest_role={mid+26,card.top+101,card.right-11,card.top+119};
        text(dc,font_stat_label,L"CHALLENGER",guest_role,RGB(201,194,198),DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        wchar_t guest_name[64];lstrcpynW(guest_name,room->guest_name,64);
        for(wchar_t *p=guest_name;*p;++p)*p=(wchar_t)towupper(*p);
        RECT guest_label={mid+26,card.top+117,card.right-11,card.top+146};
        text(dc,font_main,guest_name,guest_label,text_color,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    }
    RECT rule={card.left+2,card.top+154,card.right-2,card.top+183};lobby_poster_fill(dc,rule,RGB(17,18,21));
    wchar_t bout[48];swprintf(bout,48,L"%ls BOUT",room->mode[0]?room->mode:L"ranked");
    RECT bout_box={card.left+11,card.top+157,card.left+101,card.top+180};
    text(dc,font_stat_label,bout,bout_box,rank_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    RECT note={card.left+103,card.top+157,card.right-112,card.top+180};
    text(dc,font_stat_label,room->notes[0]?room->notes:L"Rules agreed with host",note,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    lobby_record_badge(dc,card,room);
    RECT controls={card.left+2,card.top+184,card.right-2,card.bottom-2};
    lobby_poster_fill(dc,controls,RGB(17,18,21));
    const wchar_t *status=room->preview?(room->players>=2?L"PREVIEW · FULL":L"PREVIEW · OPEN"):L"OPEN TO JOIN";
    RECT status_box={card.left+12,card.top+184,card.left+147,card.bottom-2};
    text(dc,font_stat_label,status,status_box,room->preview?RGB(238,193,114):RGB(131,219,164),DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    wchar_t fighters[36];swprintf(fighters,36,L"%d/2 FIGHTERS",room->players);
    RECT fighters_box={card.left+149,card.top+184,card.right-108,card.bottom-2};
    text(dc,font_stat_label,fighters,fighters_box,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    RECT view={card.right-104,card.top+188,card.right-10,card.bottom-7};
    rounded_box(dc,view,3,focused?RGB(140,52,57):RGB(44,46,51),focused?RGB(209,90,96):RGB(86,89,96));
    RECT view_label={view.left+3,view.top,view.right-3,view.bottom};
    text(dc,font_stat_label,room->preview?L"DETAILS":L"VIEW ROOM",view_label,text_color,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
}
static void lobby_age_label(const LobbySnapshot *lobby,unsigned long long now,wchar_t *out,size_t capacity){
    if(!capacity)return;
    if(!lobby->updated_at){lstrcpynW(out,L"Waiting for refresh",(int)capacity);return;}
    unsigned long long elapsed=now>=lobby->updated_at?(now-lobby->updated_at)/1000:0;
    const wchar_t *action=lobby->connected?L"Rooms updated":L"Last checked";
    if(elapsed<60)swprintf(out,capacity,L"%ls %llus ago",action,elapsed);
    else if(elapsed<3600)swprintf(out,capacity,L"%ls %llum ago",action,elapsed/60);
    else swprintf(out,capacity,L"%ls %lluh ago",action,elapsed/3600);
}
static COLORREF account_rank_color(const wchar_t *rank){
    if(!rank||!rank[0])return RGB(251,191,36);
    if(wcsstr(rank,L"Champ"))return RGB(255,215,0);
    if(wcsstr(rank,L"Diam"))return RGB(56,189,248);
    if(wcsstr(rank,L"Plat"))return RGB(45,212,191);
    if(wcsstr(rank,L"Gold"))return RGB(250,204,21);
    if(wcsstr(rank,L"Silv"))return RGB(226,232,240);
    if(wcsstr(rank,L"Bronz"))return RGB(217,119,6);
    return RGB(251,191,36);
}
static void draw_fighter_card(HDC dc,RECT card,const LobbySnapshot *lobby,int compact){
    const COLORREF surface=RGB(16,18,24),white=RGB(245,246,248),muted=RGB(160,165,176);
    const COLORREF dark_border=RGB(38,42,54);

    int is_linked=lobby->account_status==2;
    int is_pending=lobby->account_status==1;
    int is_error=lobby->account_status<0;

    rounded_box(dc,card,8,surface,dark_border);

    RECT avatar={card.left+8,card.top+8,card.left+52,card.bottom-8};
    COLORREF av_bg=is_linked?RGB(24,30,42):RGB(20,22,28);
    COLORREF av_bd=RGB(52,58,72);
    rounded_box(dc,avatar,6,av_bg,av_bd);

    wchar_t initial[4]={0};
    if(is_linked&&lobby->account_name[0]){
        initial[0]=lobby->account_name[0];
        if(initial[0]>='a'&&initial[0]<='z')initial[0]-=32;
    }else{
        lstrcpyW(initial,is_pending?L"?":is_error?L"!":L"U");
    }
    RECT av_txt={avatar.left,avatar.top+7,avatar.right,avatar.bottom-7};
    text(dc,font_main,initial,av_txt,is_linked?white:muted,DT_CENTER|DT_VCENTER|DT_SINGLELINE);

    COLORREF dot_color=is_linked?RGB(74,222,128):is_pending?RGB(250,204,21):is_error?RGB(228,69,75):RGB(100,105,115);
    HBRUSH dot_br=CreateSolidBrush(dot_color);
    RECT dot={avatar.right-7,avatar.bottom-7,avatar.right-1,avatar.bottom-1};
    FillRect(dc,&dot,dot_br);
    DeleteObject(dot_br);

    COLORREF rank_col=is_linked?account_rank_color(lobby->account_rank):muted;

    if(!compact){
        int text_left=avatar.right+12;
        int text_right=card.right-120;

        RECT tag_r={text_left,card.top+8,text_right,card.top+26};
        const wchar_t *tag_str=is_linked?(lobby->account_rating>=1500?L"CHAMPIONSHIP FIGHTER":L"SANCTIONED FIGHTER"):is_pending?L"APPROVAL PENDING":is_error?L"ACCOUNT ERROR":L"UNLINKED FIGHTER";
        text(dc,font_stat_label,tag_str,tag_r,rank_col,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

        RECT name_r={text_left,card.top+25,text_right,card.top+48};
        wchar_t name_str[80];
        if(is_linked)lstrcpynW(name_str,lobby->account_name[0]?lobby->account_name:L"Fighter",80);
        else if(is_pending)swprintf(name_str,80,L"Code: %ls",lobby->account_code[0]?lobby->account_code:L"...");
        else if(is_error)lstrcpyW(name_str,L"Connection Issue");
        else lstrcpyW(name_str,L"Guest Octagon");
        text(dc,font_small,name_str,name_r,white,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);

        RECT meta_r={text_left,card.top+47,text_right,card.top+64};
        wchar_t meta_str[80];
        if(is_linked){
            const wchar_t *rname=lobby->account_rank[0]?lobby->account_rank:L"Provisional";
            swprintf(meta_str,80,L"%ls · %d RP · Parsectagon Ladder",rname,lobby->account_rating);
        }else if(is_pending){
            lstrcpyW(meta_str,L"Approve link in your browser");
        }else if(is_error){
            lstrcpynW(meta_str,lobby->account_error[0]?lobby->account_error:L"Check network connection",80);
        }else{
            lstrcpyW(meta_str,L"Open Settings to link Parsectagon account");
        }
        text(dc,font_stat_label,meta_str,meta_r,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);

        RECT pill={card.right-116,card.top+14,card.right-10,card.bottom-14};
        COLORREF pill_bg=RGB(22,25,34);
        COLORREF pill_bd=is_linked?rank_col:RGB(55,60,75);
        rounded_box(dc,pill,6,pill_bg,pill_bd);

        wchar_t rank_display[32];
        if(is_linked){
            lstrcpynW(rank_display,lobby->account_rank[0]?lobby->account_rank:L"PROVISIONAL",32);
            for(int c=0;rank_display[c];++c){
                if(rank_display[c]>='a'&&rank_display[c]<='z')rank_display[c]-=32;
            }
        }else{
            lstrcpyW(rank_display,is_pending?L"WAITING":is_error?L"RETRY":L"UNLINKED");
        }
        RECT pill_txt={pill.left+4,pill.top+7,pill.right-4,pill.bottom-7};
        text(dc,font_stat_label,rank_display,pill_txt,is_linked?rank_col:RGB(180,185,195),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    }else{
        int text_left=avatar.right+10;
        int text_right=card.right-8;

        RECT name_r={text_left,card.top+9,text_right,card.top+36};
        const wchar_t *name_str=is_linked?(lobby->account_name[0]?lobby->account_name:L"Fighter"):is_pending?L"Approval pending":L"Guest Octagon";
        text(dc,font_small,name_str,name_r,white,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);

        RECT meta_r={text_left,card.top+37,text_right,card.top+57};
        wchar_t meta_str[80];
        if(is_linked){
            const wchar_t *rname=lobby->account_rank[0]?lobby->account_rank:L"Provisional";
            const wchar_t *icon=wcsstr(rname,L"Champ")?L"🏆 ":wcsstr(rname,L"Diam")?L"💎 ":wcsstr(rname,L"Plat")?L"⚡ ":wcsstr(rname,L"Gold")?L"🎖 ":wcsstr(rname,L"Silv")?L"🛡 ":wcsstr(rname,L"Bronz")?L"🥉 ":L"⚡ ";
            swprintf(meta_str,80,L"%ls%ls · %d RP",icon,rname,lobby->account_rating);
        }else if(is_pending){
            lstrcpyW(meta_str,L"Browser code ready");
        }else{
            lstrcpyW(meta_str,L"Not linked · Settings");
        }
        text(dc,font_stat_label,meta_str,meta_r,is_linked?rank_col:muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    }
}
static void draw_lobby_home(HDC dc,RECT canvas,const MenuState *state,const LobbySnapshot *lobby){
    const COLORREF white=RGB(245,246,248),muted=RGB(160,165,176),red=RGB(228,69,75),border=RGB(52,56,66),surface=RGB(14,16,21);
    const COLORREF gold=RGB(234,196,123),gold_border=RGB(180,140,55);
    HBRUSH black=CreateSolidBrush(RGB(7,8,11));FillRect(dc,&canvas,black);DeleteObject(black);
    lobby_brand_draw(dc);
    RECT line={36,75,canvas.right-36,76};HBRUSH rule=CreateSolidBrush(RGB(50,54,64));FillRect(dc,&line,rule);DeleteObject(rule);

    RECT account={canvas.right-480,8,canvas.right-36,70};
    draw_fighter_card(dc,account,lobby,0);

    RECT kicker={36,88,canvas.right-450,112},title={36,112,canvas.right-450,158},hint={36,158,canvas.right-36,188};
    text(dc,font_small,L"PARSECTAGON  ·  ONLINE MATCHMAKING",kicker,red,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    text(dc,font_title,L"Step into the octagon.",title,white,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    text(dc,font_small,L"Peer-to-peer fights powered by Parsec. Select a division or tune stream latency presets.",hint,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

    const wchar_t *tags[]={L"CASUAL DIVISION  ·  QUICK PLAY",L"COMPETITIVE DIVISION  ·  RANKED RP"};
    const wchar_t *names[]={L"CASUAL OCTAGON",L"CHAMPIONSHIP RANKED"};
    const wchar_t *descriptions[]={
        L"Exhibition bouts and open sparring. No rank points at risk — pure fight fun.",
        L"Official sanctioned bouts with linked Parsectagon fighters. Earn or risk RP on the ladder."
    };
    for(int n=0;n<2;++n){
        int top=n?488:214;
        RECT card={36,top,canvas.right-36,top+254};
        COLORREF card_border=n?gold_border:border;
        rounded_box(dc,card,10,surface,card_border);

        RECT tag_rect={card.left+28,top+12,card.right-28,top+32};
        text(dc,font_stat_label,tags[n],tag_rect,n?gold:red,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

        RECT label={card.left+28,top+32,card.right-28,top+80},description={card.left+28,top+80,card.right-28,top+112};
        text(dc,font_title,names[n],label,n?RGB(255,225,160):white,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_small,descriptions[n],description,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

        for(int action_index=0;action_index<2;++action_index){
            int index=n*2+action_index;
            RECT button=lobby_home_item_rect(state,index);
            int selected=state->selection==index;
            COLORREF btn_bg=selected?(n?RGB(140,105,32):RGB(150,34,40)):RGB(24,27,34);
            COLORREF btn_bd=selected?(n?gold:red):RGB(56,60,72);
            rounded_box(dc,button,8,btn_bg,btn_bd);
            RECT caption={button.left+16,button.top+8,button.right-16,button.bottom-8};
            const wchar_t *btn_text=n ? (action_index?L"⚡  BROWSE RANKED ROOMS":L"🏆  HOST RANKED MATCH")
                                      : (action_index?L"⚡  BROWSE CASUAL ROOMS":L"⚔  HOST CASUAL FIGHT");
            text(dc,font_main,btn_text,caption,white,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }
    }

    const wchar_t *last[]={L"🌐  BROWSE ALL ROOMS",L"⚡  STREAM PRESETS",L"⚙  SETTINGS",L"✕  RETURN TO GAME"};
    for(int i=4;i<8;++i){
        RECT button=lobby_home_item_rect(state,i);
        int selected=state->selection==i;
        COLORREF btn_bg=selected?RGB(120,30,36):surface;
        COLORREF btn_bd=selected?red:border;
        rounded_box(dc,button,7,btn_bg,btn_bd);
        RECT caption={button.left+8,button.top+6,button.right-8,button.bottom-6};
        text(dc,font_small,last[i-4],caption,selected?white:RGB(210,214,222),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    }

    int ps=menu_display_icons(state),fy=884;
    dpad_icon(dc,44,fy,ps);
    RECT select_r={80,fy+4,180,fy+28};text(dc,font_small,L"Navigate",select_r,RGB(187,196,209),DT_LEFT|DT_SINGLELINE);
    button_icon(dc,190,fy,0,ps);
    RECT confirm_r={226,fy+4,340,fy+28};text(dc,font_small,L"Select / Open",confirm_r,RGB(187,196,209),DT_LEFT|DT_SINGLELINE);
    button_icon(dc,350,fy,1,ps);
    RECT back_r={386,fy+4,510,fy+28};text(dc,font_small,L"Return to Game",back_r,RGB(187,196,209),DT_LEFT|DT_SINGLELINE);
    RECT kb_r={canvas.right-280,fy+4,canvas.right-36,fy+28};text(dc,font_stat_label,L"KEYBOARD: ARROWS / ENTER / ESC",kb_r,RGB(140,145,158),DT_RIGHT|DT_SINGLELINE);
}

static void draw_stream_presets(HDC dc,RECT canvas,const MenuState *state){
    const COLORREF white=RGB(245,246,248),muted=RGB(160,165,176),red=RGB(228,69,75),border=RGB(52,56,66),surface=RGB(14,16,21);
    const COLORREF gold=RGB(234,196,123);
    HBRUSH black=CreateSolidBrush(RGB(7,8,11));FillRect(dc,&canvas,black);DeleteObject(black);
    lobby_brand_draw(dc);
    RECT line={36,75,canvas.right-36,76};HBRUSH rule=CreateSolidBrush(RGB(50,54,64));FillRect(dc,&line,rule);DeleteObject(rule);

    RECT kicker={36,88,canvas.right-36,112},title={36,112,canvas.right-36,158},hint={36,158,canvas.right-36,198};
    text(dc,font_small,L"PARSEC HOST OPTIMIZATION  ·  STREAM PROFILES",kicker,red,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    text(dc,font_title,L"Tune Parsec for Lowest Input Lag.",title,white,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    text(dc,font_small,L"Applies optimal bitrate, resolution, and V-Sync overrides directly to %APPDATA%\\Parsec\\config.txt.",hint,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

    struct { const wchar_t *name,*spec,*desc; } presets[] = {
        { L"ESPORTS 1080p60 (Ultra-Low Latency)", L"1080p @ 60 FPS  ·  20 Mbps  ·  HEVC (H.265)  ·  V-Sync OFF", L"Recommended for competitive fights. Minimizes frame encoding and network transit lag." },
        { L"BALANCED 1440p60 (High Quality)", L"1440p @ 60 FPS  ·  28 Mbps  ·  HEVC (H.265)  ·  V-Sync OFF", L"Pristine visuals on high-speed cable and fiber connections with strong hardware encoders." },
        { L"LAN / FIBER 4K60 (Maximum Bitrate)", L"4K UHD @ 60 FPS  ·  48 Mbps  ·  HEVC (H.265)  ·  V-Sync OFF", L"Maximum fidelity for local gigabit network or ultra-fast gigabit fiber connections." },
        { L"RESTORE PREVIOUS SETTINGS", L"Revert to backup (config.txt.bak)", L"Restores the original Parsec configuration that was backed up prior to applying presets." },
        { L"RETURN TO PARSECTAGON HOME", L"Back to Online Menu", L"Return to the division selection screen." }
    };

    for(int i=0;i<5;++i){
        RECT box=stream_presets_item_rect(state,i);
        int selected=state->selection==i;
        COLORREF bg=selected?RGB(130,30,36):surface;
        COLORREF bd=selected?red:border;
        rounded_box(dc,box,9,bg,bd);

        if(i<4){
            RECT title_r={box.left+22,box.top+10,box.right-22,box.top+38};
            RECT spec_r={box.left+22,box.top+38,box.right-22,box.top+66};
            RECT desc_r={box.left+22,box.top+66,box.right-22,box.top+96};
            text(dc,font_main,presets[i].name,title_r,selected?RGB(255,230,230):white,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
            text(dc,font_small,presets[i].spec,spec_r,selected?gold:RGB(220,185,110),DT_LEFT|DT_VCENTER|DT_SINGLELINE);
            text(dc,font_stat_label,presets[i].desc,desc_r,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        } else {
            RECT cap_r={box.left+20,box.top+8,box.right-20,box.bottom-8};
            text(dc,font_small,presets[i].name,cap_r,selected?white:muted,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }
    }

    int ps=menu_display_icons(state),fy=884;
    button_icon(dc,44,fy,0,ps);
    RECT apply_r={80,fy+4,260,fy+28};text(dc,font_small,L"Apply Preset to Parsec",apply_r,RGB(187,196,209),DT_LEFT|DT_SINGLELINE);
    button_icon(dc,270,fy,1,ps);
    RECT back_r={306,fy+4,430,fy+28};text(dc,font_small,L"Return to Home",back_r,RGB(187,196,209),DT_LEFT|DT_SINGLELINE);
    RECT kb_r={canvas.right-280,fy+4,canvas.right-36,fy+28};text(dc,font_stat_label,L"KEYBOARD: ARROWS / ENTER / ESC",kb_r,RGB(140,145,158),DT_RIGHT|DT_SINGLELINE);
}

static void draw_host_fight(HDC dc,RECT canvas,const MenuState *state,const LobbySnapshot *lobby){
    (void)lobby;
    const COLORREF white=RGB(245,246,248),muted=RGB(160,165,176),red=RGB(228,69,75),border=RGB(52,56,66),surface=RGB(14,16,21);
    const COLORREF gold=RGB(234,196,123);
    HBRUSH black=CreateSolidBrush(RGB(7,8,11));FillRect(dc,&canvas,black);DeleteObject(black);
    lobby_brand_draw(dc);
    RECT line={36,75,canvas.right-36,76};HBRUSH rule=CreateSolidBrush(RGB(50,54,64));FillRect(dc,&line,rule);DeleteObject(rule);

    RECT kicker={36,88,canvas.right-36,112},title={36,112,canvas.right-36,156},hint={36,156,canvas.right-36,188};
    text(dc,font_small,state->host_mode?L"COMPETITIVE DIVISION  ·  RANKED HOST":L"CASUAL DIVISION  ·  OPEN SPARRING",kicker,state->host_mode?gold:red,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    text(dc,font_title,state->host_mode?L"Host Ranked Championship Match":L"Host Casual Exhibition Match",title,white,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    text(dc,font_small,L"Configure your match and publish directly to Parsectagon without opening a browser.",hint,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

    const wchar_t *regions[]={L"South America (BR)",L"North America (US/CA)",L"Europe (EU)"};
    const wchar_t *presets[]={L"Esports 1080p60 (Ultra-Low Latency)",L"Balanced 1440p60 (High Quality)",L"LAN / Fiber 4K60 (Maximum Bitrate)"};
    const wchar_t *rounds[]={L"3 Rounds (Exhibition)",L"5 Rounds (Championship Title)"};
    const wchar_t *notes[]={
        L"Open sparring session  ·  Good connection only",
        L"Title fight  ·  Best of 3 matches",
        L"Sanctioned competitive ranked fight"
    };

    const wchar_t *setting_names[]={L"MATCH DIVISION",L"SERVER / REGION",L"STREAMING PRESET",L"FIGHT DURATION",L"ROOM NOTES"};
    const wchar_t *setting_values[]={
        state->host_mode?L"Ranked Championship":L"Casual Exhibition",
        regions[state->host_region%3],
        presets[state->host_preset%3],
        rounds[state->host_rounds%2],
        notes[state->host_note_index%3]
    };
    const wchar_t *setting_hints[]={
        state->host_mode?L"Ranked RP is contested on the global ladder":L"Casual play  ·  No RP at stake",
        L"Shown on the room card so players can check ping",
        L"Overwrites %APPDATA%\\Parsec\\config.txt for optimal input lag",
        state->host_rounds?L"5 championship rounds":L"3 standard rounds",
        L"Visible to players before requesting to join"
    };

    for(int i=0;i<5;++i){
        RECT box=host_fight_item_rect(state,i);
        int selected=state->selection==i;
        COLORREF bg=selected?RGB(28,32,42):surface;
        COLORREF bd=selected?(state->host_mode?gold:red):border;
        rounded_box(dc,box,8,bg,bd);

        RECT tag_r={box.left+20,box.top+8,box.right-20,box.top+26};
        text(dc,font_stat_label,setting_names[i],tag_r,selected?(state->host_mode?gold:red):muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

        RECT val_r={box.left+20,box.top+26,box.right-60,box.top+50};
        text(dc,font_main,setting_values[i],val_r,selected?white:RGB(225,228,235),DT_LEFT|DT_VCENTER|DT_SINGLELINE);

        RECT hint_r={box.left+20,box.top+50,box.right-20,box.top+68};
        text(dc,font_stat_label,setting_hints[i],hint_r,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

        if(selected){
            arrow_mark(dc,box.right-30,(box.top+box.bottom)/2-2,1,state->host_mode?gold:red);
            arrow_mark(dc,box.right-50,(box.top+box.bottom)/2-2,3,state->host_mode?gold:red);
        }
    }

    RECT pub_box=host_fight_item_rect(state,5);
    int pub_sel=state->selection==5;
    COLORREF pub_bg=pub_sel?(state->host_mode?RGB(160,120,35):RGB(165,36,42)):(state->host_mode?RGB(110,80,22):RGB(120,28,32));
    COLORREF pub_bd=pub_sel?(state->host_mode?RGB(255,225,140):RGB(255,100,105)):(state->host_mode?gold:red);
    rounded_box(dc,pub_box,8,pub_bg,pub_bd);
    RECT pub_caption={pub_box.left+20,pub_box.top+12,pub_box.right-20,pub_box.bottom-12};
    text(dc,font_main,state->host_mode?L"🏆  PUBLISH RANKED ROOM & OPEN FIGHT":L"⚔  PUBLISH CASUAL ROOM & OPEN FIGHT",pub_caption,white,DT_CENTER|DT_VCENTER|DT_SINGLELINE);

    RECT can_box=host_fight_item_rect(state,6);
    int can_sel=state->selection==6;
    rounded_box(dc,can_box,7,can_sel?RGB(50,54,66):surface,can_sel?RGB(140,146,160):border);
    RECT can_caption={can_box.left+20,can_box.top+8,can_box.right-20,can_box.bottom-8};
    text(dc,font_small,L"✕  CANCEL / RETURN TO OCTAGON",can_caption,can_sel?white:muted,DT_CENTER|DT_VCENTER|DT_SINGLELINE);

    int ps=menu_display_icons(state),fy=884;
    dpad_icon(dc,44,fy,ps);
    RECT nav_r={80,fy+4,200,fy+28};text(dc,font_small,L"Adjust Option",nav_r,RGB(187,196,209),DT_LEFT|DT_SINGLELINE);
    button_icon(dc,210,fy,0,ps);
    RECT act_r={246,fy+4,360,fy+28};text(dc,font_small,L"Select / Publish",act_r,RGB(187,196,209),DT_LEFT|DT_SINGLELINE);
    button_icon(dc,370,fy,1,ps);
    RECT bck_r={406,fy+4,520,fy+28};text(dc,font_small,L"Cancel / Back",bck_r,RGB(187,196,209),DT_LEFT|DT_SINGLELINE);
    RECT kb_r={canvas.right-280,fy+4,canvas.right-36,fy+28};text(dc,font_stat_label,L"KEYBOARD: ARROWS / ENTER / ESC",kb_r,RGB(140,145,158),DT_RIGHT|DT_SINGLELINE);
}
static void draw_lobby_dashboard(HDC dc,RECT canvas,const MenuState *state,const LobbySnapshot *lobby,int total_rooms,const wchar_t *message,int conflict){
    const COLORREF background=RGB(0,0,0),surface=RGB(18,19,23),border=RGB(48,51,58);
    const COLORREF accent=RGB(228,69,75),accent_border=RGB(245,87,93),text_color=RGB(241,242,245),muted=RGB(167,169,177),green=RGB(97,197,139);
    int right=canvas.right-36,wide=state->online_takeover,span=right-36;
    HBRUSH page_brush=CreateSolidBrush(background);FillRect(dc,&canvas,page_brush);DeleteObject(page_brush);
    lobby_brand_draw(dc);
    RECT fighter_card={right-432,8,right-206,70};
    draw_fighter_card(dc,fighter_card,lobby,1);
    RECT top_line={36,75,right,76};HBRUSH divider=CreateSolidBrush(border);FillRect(dc,&top_line,divider);DeleteObject(divider);
    int first=menu_first_row(state),shown=lobby->room_count-(first-4);if(shown<0)shown=0;if(shown>lobby_visible_rooms(state))shown=lobby_visible_rooms(state);
    RECT website=lobby_item_rect(state,0,first);
    rounded_box(dc,website,9,state->selection==0?RGB(241,82,88):accent,accent_border);
    RECT web_label={website.left+14,website.top+6,website.right-23,website.bottom-5};
    text(dc,font_small,total_rooms?L"OPEN LOBBY SITE":L"HOST A FIGHT",web_label,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    arrow_mark(dc,website.right-17,(website.top+website.bottom)/2,1,text_color);
    RECT eyebrow={36,84,right-300,112},hero={36,107,right-110,154},intro={37,150,right-100,181};
    text(dc,font_small,L"FIND YOUR NEXT FIGHT",eyebrow,RGB(239,85,90),DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    text(dc,font_title,L"Step into the octagon.",hero,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    text(dc,font_small,lobby->preview_room_count?L"Live hosts accept join requests. Preview rooms show sample details only.":L"Browse live rooms here. Sign in and request to join in your browser.",intro,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    lobby_octagon(dc,right-56,126,34,RGB(98,41,46));lobby_octagon(dc,right-56,126,26,RGB(125,49,54));
    const wchar_t *metric_labels[]={L"ONLINE FIGHTERS",L"LOOKING FOR FIGHT",L"OPEN ROOMS"};int values[]={lobby->online,lobby->looking,lobby->open_rooms};
    COLORREF metric_surfaces[]={surface,surface,surface};
    COLORREF metric_borders[]={border,border,border};
    COLORREF metric_accents[]={text_color,text_color,text_color};
    COLORREF metric_text[]={muted,muted,muted};
    for(int n=0;n<3;++n){int left=36+n*(span+12)/3,box_right=n==2?right:left+(span-24)/3;RECT box={left,184,box_right,242};
        rounded_box(dc,box,10,metric_surfaces[n],metric_borders[n]);
        RECT value={left+14,188,left+99,223},label={left+14,216,box_right-15,239};wchar_t number[24];
        if(lobby->connected)swprintf(number,24,L"%d",values[n]);else wcscpy(number,L"—");
        text(dc,font_main,number,value,lobby->connected?metric_accents[n]:text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_small,metric_labels[n],label,metric_text[n],DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    }
    const wchar_t *regions[]={L"All regions",L"Europe",L"North America",L"South America"};
    const wchar_t *ranks[]={L"All ranks",L"Provisional",L"Bronze",L"Silver",L"Gold",L"Platinum",L"Diamond",L"Champion"};
    const wchar_t *modes[]={L"Ranked + casual",L"Ranked only",L"Casual only"};
    const wchar_t *filter_labels[]={L"REGION",L"HOST RANK",L"FIGHT TYPE"};
    int selections[]={state->lobby_region,state->lobby_rank,state->lobby_mode};
    const wchar_t *choices[]={regions[selections[0]>=0&&selections[0]<4?selections[0]:0],ranks[selections[1]>=0&&selections[1]<8?selections[1]:0],modes[selections[2]>=0&&selections[2]<3?selections[2]:0]};
    COLORREF filter_surfaces[]={surface,surface,surface};
    COLORREF filter_borders[]={border,border,border};
    COLORREF filter_accents[]={muted,muted,muted};
    for(int n=0;n<3;++n){RECT filter=lobby_item_rect(state,n+1,first);int focused=state->selection==n+1;
        rounded_box(dc,filter,8,focused?RGB(53,32,35):filter_surfaces[n],focused?accent_border:filter_borders[n]);
        RECT label={filter.left+12,filter.top+1,filter.right-12,filter.top+26},value={filter.left+12,filter.top+25,filter.right-26,filter.bottom};
        text(dc,font_small,filter_labels[n],label,focused?accent:filter_accents[n],DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_small,choices[n],value,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        arrow_mark(dc,filter.right-14,filter.top+36,1,focused?accent:filter_accents[n]);
    }
    RECT heading={36,301,360,328};text(dc,font_small,L"FIGHT ROOMS",heading,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    if(lobby->connected){RECT live={right-311,301,right-149,328};COLORREF marker_color=lobby->preview_room_count?RGB(238,193,114):green;
        HBRUSH dot=CreateSolidBrush(marker_color);RECT mark={live.left,live.top+11,live.left+7,live.top+18};FillRect(dc,&mark,dot);DeleteObject(dot);
        wchar_t marker_text[48];if(lobby->preview_room_count)swprintf(marker_text,48,L"%d PREVIEW%ls",lobby->preview_room_count,lobby->preview_room_count==1?L"":L"S");else wcscpy(marker_text,L"LIVE");
        RECT word={live.left+14,live.top,live.right,live.bottom};text(dc,font_small,marker_text,word,marker_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    }
    if(lobby->room_count){wchar_t count[64];swprintf(count,64,L"%d–%d of %d",first-3,first+shown-4,lobby->room_count);
        RECT count_box={right-144,301,right,328};text(dc,font_small,count,count_box,muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
    if(!lobby->connected){RECT box={36,328,right,488};rounded_box(dc,box,12,surface,RGB(145,83,72));
        lobby_octagon(dc,104,407,37,RGB(181,106,75));
        RECT lead={165,346,right-31,383},detail={165,384,right-31,422},hint={165,423,right-31,457};
        text(dc,font_main,L"Lobby connection unavailable",lead,RGB(245,190,88),DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_small,lobby->error[0]?lobby->error:L"Connecting to the lobby server...",detail,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        text(dc,font_small,L"The menu stays usable. Refresh when the server is ready.",hint,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    }else if(!lobby->room_count){
        int filtered=total_rooms>0;RECT empty={36,328,right,488},guide={wide?right-346:509,341,right-15,475};
        rounded_box(dc,empty,12,surface,border);rounded_box(dc,guide,10,RGB(35,33,38),RGB(52,49,57));
        lobby_octagon(dc,112,408,46,RGB(94,43,47));lobby_octagon(dc,112,408,36,accent);
        RECT six_mark={99,385,125,431};text(dc,font_title,L"6",six_mark,text_color,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        RECT label={185,343,guide.left-24,371},lead={185,372,guide.left-24,410},detail={185,412,guide.left-24,449};
        text(dc,font_small,filtered?L"ADJUST YOUR SEARCH":L"THE BOARD IS CLEAR",label,RGB(239,85,90),DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_main,filtered?L"No matching rooms":L"No open rooms yet",lead,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_small,filtered?L"Try another region, rank or type.":L"Be the first to host a match.",detail,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        RECT host_title={guide.left+18,350,guide.right-16,384},step1={guide.left+18,388,guide.right-16,421},step2={guide.left+18,426,guide.right-16,459};
        text(dc,font_main,filtered?L"Rooms are live":L"Host a fight",host_title,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_small,filtered?L"Change a filter above":L"1  Open the lobby website",step1,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_small,filtered?L"to see more opponents.":L"2  Sign in and create a room",step2,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    }else{
        for(int i=first;i<first+shown;++i){const LobbyRoom *room=&lobby->rooms[i-4];RECT card=lobby_item_rect(state,i,first);int focused=state->selection==i;
            lobby_draw_room_card(dc,card,room,focused,muted,text_color);
        }
        if(lobby_grid_columns(state)==2&&(shown&1)){RECT side=lobby_item_rect(state,first+shown-1,first);int card_width=side.right-side.left;side.left=side.right+14;side.right=side.left+card_width;rounded_box(dc,side,12,RGB(35,33,38),RGB(52,49,57));
            lobby_octagon(dc,side.right-42,side.top+43,19,RGB(125,49,54));
            RECT lead={side.left+18,side.top+13,side.right-75,side.top+43},step={side.left+18,side.top+48,side.right-18,side.top+78},hint={side.left+18,side.top+78,side.right-18,side.top+108};
            text(dc,font_main,L"Find your next fight",lead,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
            text(dc,font_small,L"Select a room to open its page.",step,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
            text(dc,font_small,L"Sign in there to request to join.",hint,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        }
    }
    int actions_top=lobby_cards_bottom(state)+16;
    for(int i=lobby->room_count+4;i<=lobby->room_count+7;++i){RECT button=lobby_item_rect(state,i,first);int focused=state->selection==i;
        rounded_box(dc,button,9,focused?RGB(52,35,38):surface,focused?RGB(124,56,61):border);
        RECT label={button.left+13,button.top+6,button.right-14,button.bottom-5};
        text(dc,font_small,i==lobby->room_count+4?L"Refresh rooms":i==lobby->room_count+5?L"Export fight report":i==lobby->room_count+6?L"Account":L"Back",label,focused?text_color:muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    }
    int hint_y=actions_top+50;
    controller_artwork_draw(dc,36,hint_y,26,26,2,menu_display_icons(state));
    RECT stick_r={68,hint_y-1,160,hint_y+28};
    text(dc,font_small,L"Stick: focus",stick_r,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    controller_artwork_draw(dc,168,hint_y,26,26,0,menu_display_icons(state));
    RECT dpad_r={200,hint_y-1,300,hint_y+28};
    text(dc,font_small,L"D-pad: filter",dpad_r,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    controller_artwork_draw(dc,312,hint_y,26,26,PAD_A,menu_display_icons(state));
    RECT confirm={345,hint_y-1,460,hint_y+28};
    text(dc,font_small,L"Select / open",confirm,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    controller_artwork_draw(dc,472,hint_y,26,26,PAD_B,menu_display_icons(state));
    RECT back={505,hint_y-1,580,hint_y+28};
    text(dc,font_small,L"Back",back,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    RECT footer_line={36,canvas.bottom-55,right,canvas.bottom-54};HBRUSH line_brush=CreateSolidBrush(border);FillRect(dc,&footer_line,line_brush);DeleteObject(line_brush);
    RECT source={36,canvas.bottom-44,right-206,canvas.bottom-10},age_rect={right-202,canvas.bottom-44,right,canvas.bottom-10};wchar_t server[320],age[64];
    if(message[0])lstrcpynW(server,message,320);
    else if(conflict)wcscpy(server,L"Game Bar is using the controller. F10 and mouse remain available.");
    else if(lobby->connected&&lobby->preview_room_count)swprintf(server,320,L"Connected to %ls  ·  %d staged previews",lobby->url[0]?lobby->url:L"https://parsectagon.cc",lobby->preview_room_count);
    else swprintf(server,320,lobby->connected?L"Connected to %ls":L"Server: %ls",lobby->url[0]?lobby->url:L"https://parsectagon.cc");
    text(dc,font_small,server,source,message[0]?accent:muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    lobby_age_label(lobby,GetTickCount64(),age,64);
    text(dc,font_small,age,age_rect,lobby->connected?green:muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
}
static void draw_favorite_tab_row(HDC dc, RECT label_rect, RECT control_rect, int i, int focused, const MenuState *state, const OverlayTheme *theme, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    if (i == state->favorite_count) {
        text(dc, font_main, state->favorite_count == 0 ? L"+ Add / Search features..." : L"Manage / Search favorites...", label_rect, focused ? RGB(255, 255, 255) : theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        wchar_t chip[32];
        swprintf(chip, 32, state->favorite_count ? L"Edit (%d/%d)" : L"Search", state->favorite_count, MENU_MAX_FAVORITES);
        value_chip(dc, control_rect, chip, focused, 0);
        return;
    }
    const FavoriteCatalogItem *it = fav_catalog_item(state->favorites[i]);
    if (!it) return;
    text(dc, font_main, it->label, label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (it->id == FAV_STAMINA || it->id == FAV_NO_DAMAGE) {
        int which = it->id == FAV_STAMINA ? LIVE_STAMINA : LIVE_HEALTH;
        if (cheat_states[which] == LIVE_LAUNCHER) value_chip(dc, control_rect, L"PORTHEON", focused, 0);
        else if (cheat_states[which] == LIVE_GAME) value_chip(dc, control_rect, L"Game setting", focused, 0);
        else if (cheat_states[which] == LIVE_WAIT && cheat_enabled[which]) value_chip(dc, control_rect, L"Pending", focused, 0);
        else toggle_switch(dc, control_rect, cheat_enabled[which], focused);
    } else if (it->id == FAV_NEXT_HIT_KO) {
        toggle_switch(dc, control_rect, ko_state == 1, focused);
    } else if (it->id == FAV_PHOTO_ENTER) {
        toggle_switch(dc, control_rect, state->photo_active, focused);
    } else if (it->id == FAV_PHOTO_FREEZE) {
        toggle_switch(dc, control_rect, state->photo_frozen, focused);
    } else if (it->id == FAV_SCREENSHOT) {
        value_chip(dc, control_rect, L"Save PNG", focused, 0);
    } else if (it->id == FAV_FIGHT_REPORT) {
        value_chip(dc, control_rect, L"View", focused, 0);
    } else if (it->id == FAV_FPV_CAMERA) {
        static const wchar_t *fpv_names[] = { L"Off", L"Fighter 1", L"Fighter 2", L"Ref-Cam", L"Ringside" };
        value_chip(dc, control_rect, fpv_names[(state->fpv_mode >= 0 && state->fpv_mode < 5) ? state->fpv_mode : 0], focused, 1);
    } else if (it->id == FAV_RESTART || it->id == FAV_QUIT) {
        value_chip(dc, control_rect, L"Confirm", focused, 0);
    } else {
        value_chip(dc, control_rect, L"Open", focused, 0);
    }
}
static void draw_focus_bar(HDC dc, RECT r, COLORREF col) {
    RECT bar = { r.left + 2, r.top + 6, r.left + 6, r.bottom - 6 };
    HBRUSH b = CreateSolidBrush(col);
    FillRect(dc, &bar, b);
    DeleteObject(b);
}
static void draw_inline_subtabs(HDC dc, RECT bar, const wchar_t *const *names, int count, int active, int ui_box, int is_pill_ui, const OverlayTheme *theme, int ps) {
    int tw = count >= 5 ? 104 : 124;
    int tgap = 6;
    int total = count * tw + (count - 1) * tgap;
    int sx = (bar.left + bar.right - total) / 2;
    int cy = (bar.top + bar.bottom) / 2;
    controller_artwork_draw(dc, sx - 34, cy - 10, 28, 20, PAD_LT, ps);
    for (int i = 0; i < count; ++i) {
        RECT tb = { sx + i * (tw + tgap), bar.top + 2, sx + (i + 1) * tw + i * tgap, bar.bottom - 2 };
        int act = (i == active);
        if (act) row_surface(dc, tb, ui_box, is_pill_ui ? 13 : 6, theme->accent, theme->focus_border);
        else row_surface(dc, tb, ui_box, is_pill_ui ? 13 : 6, RGB(18, 22, 32), theme->border);
        text(dc, font_small, names[i], tb, act ? RGB(255, 255, 255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    controller_artwork_draw(dc, sx + total + 6, cy - 10, 28, 20, PAD_RT, ps);
}
static void draw_inline_cheats_body(HDC dc, RECT drawer, int body_top, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const CareerSnapshot *career_state, const int *cheat_states, const int *cheat_enabled, int ko_state, int ui_box, int is_pill_ui) {
    int ps = menu_display_icons(state);
#ifndef UFC4_OVERLAY
    static const wchar_t *sub_names[5] = { L"Live Fight", L"Career", L"Stand-Up", L"Grappling", L"Health" };
    int sub = (state->cheats_subtab >= 0 && state->cheats_subtab < 5) ? state->cheats_subtab : 0;
    RECT subbar = { drawer.left + 14, body_top, drawer.right - 14, body_top + 30 };
    draw_inline_subtabs(dc, subbar, sub_names, 5, sub, ui_box, is_pill_ui, theme, ps);
    int content_top = subbar.bottom + 10;
#else
    int sub = 0;
    int content_top = body_top + 4;
#endif
    if (sub == 0) {
        int col_gap = 12, row_gap = 10, item_h = 46;
        int cw = (drawer.right - drawer.left - 32 - col_gap) / 2;
        int ctrl_w = 148;
#ifdef UFC4_OVERLAY
        const wchar_t *cht_items[5] = { L"Player 1 Infinite Stamina", L"Player 1 No Damage (HP)", L"Next Hit KO", L"Unlock DLC & vanity items", L"Savegame backups..." };
        int cnt = 5;
#else
        const wchar_t *cht_items[4] = { L"Player 1 Infinite Stamina", L"Player 1 No Damage (HP)", L"Next Hit KO", L"Savegame backups..." };
        int cnt = 4;
#endif
        for (int i = 0; i < cnt; ++i) {
            int row_i = i / 2, col_i = i % 2;
            int rx = drawer.left + 16 + col_i * (cw + col_gap);
            int y = content_top + row_i * (item_h + row_gap);
            RECT row_rect = { rx, y, rx + cw, y + item_h };
            int focused = (i == state->selection);
            COLORREF stripe = i == 0 ? RGB(245, 190, 55) : i == 1 ? RGB(239, 68, 68) : i == 2 ? RGB(168, 85, 247) : RGB(56, 189, 248);
            row_surface(dc, row_rect, ui_box, is_pill_ui ? 13 : 6, focused ? RGB(32, 40, 56) : RGB(14, 18, 25), focused ? theme->focus_border : theme->border);
            draw_focus_bar(dc, row_rect, stripe);
            RECT label_rect = { row_rect.left + 18, row_rect.top, row_rect.right - ctrl_w - 14, row_rect.bottom };
            RECT control_rect = { row_rect.right - ctrl_w - 10, row_rect.top + 8, row_rect.right - 10, row_rect.bottom - 8 };
            text(dc, font_main, cht_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            if (i == 0 || i == 1) {
                int which = i == 0 ? LIVE_STAMINA : LIVE_HEALTH;
                if (cheat_states[which] == LIVE_LAUNCHER) value_chip(dc, control_rect, L"PORTHEON", focused, 0);
                else if (cheat_states[which] == LIVE_GAME) value_chip(dc, control_rect, L"Game setting", focused, 0);
                else if (cheat_states[which] == LIVE_WAIT && cheat_enabled[which]) value_chip(dc, control_rect, L"Pending", focused, 0);
                else toggle_switch(dc, control_rect, cheat_enabled[which], focused);
            } else if (i == 2) {
                toggle_switch(dc, control_rect, ko_state == 1, focused);
#ifdef UFC4_OVERLAY
            } else if (i == 3) {
                toggle_switch(dc, control_rect, state->unlock_dlc, focused);
#endif
            } else {
                value_chip(dc, control_rect, L"Open", focused, 0);
            }
        }
        return;
    }
#ifndef UFC4_OVERLAY
    int col_gap = 10, row_gap = 10, card_h = 62;
    int cw = (drawer.right - drawer.left - 32 - col_gap * 2) / 3;
    if (sub == 1) {
        static const wchar_t *c_titles[9] = {
            L"Add Money", L"Add Skill Points", L"Longevity Protection",
            L"Training Multiplier", L"Move XP Multiplier", L"Max Learned Moves",
            L"Sparring Grades (A)", L"Training Camp Days", L"Fighter Fitness"
        };
        for (int idx = 0; idx < 9; ++idx) {
            int row_i = idx / 3, col_i = idx % 3;
            int cx = drawer.left + 16 + col_i * (cw + col_gap);
            int cy = content_top + row_i * (card_h + row_gap);
            RECT cr = { cx, cy, cx + cw, cy + card_h };
            int foc = (state->selection == idx);
            row_surface(dc, cr, ui_box, is_pill_ui ? 12 : 6, foc ? RGB(32, 40, 56) : RGB(14, 18, 25), foc ? theme->focus_border : theme->border);
            if (foc) draw_focus_bar(dc, cr, theme->accent);
            RECT lr = { cr.left + 12, cr.top + 6, cr.right - 12, cr.top + 28 };
            text(dc, font_small, c_titles[idx], lr, foc ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            wchar_t vbuf[48] = { 0 }; int pct = -1; COLORREF bar_col = theme->accent;
            if (idx == 0 || idx == 1) {
                wchar_t amt[32]; format_number(menu_career_amount(state, idx), amt);
                swprintf(vbuf, 48, idx == 0 ? L"< +$%ls >" : L"< +%ls SP >", amt);
                pct = (state->career_amount_index[idx] + 1) * 100 / (idx == 0 ? 5 : 9);
                bar_col = RGB(34, 197, 94);
            } else if (idx == 2) {
                RECT tr = { cr.right - 68, cr.top + 32, cr.right - 12, cr.bottom - 8 };
                toggle_switch(dc, tr, career_state && career_state->longevity_requested, foc);
                RECT sr = { cr.left + 12, cr.top + 32, cr.right - 74, cr.bottom - 8 };
                text(dc, font_small, (career_state && career_state->longevity_requested) ? L"Protected" : L"Normal", sr, (career_state && career_state->longevity_requested) ? RGB(120, 240, 160) : theme->muted, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            } else if (idx == 3 || idx == 4) {
                int mult = idx == 3 ? menu_training_multiplier(state) : menu_move_xp_multiplier(state);
                swprintf(vbuf, 48, mult == 1 ? L"1x (Off)" : L"%dx", mult);
                pct = (idx == 3 ? state->training_multiplier_index : state->move_xp_multiplier_index) * 33;
                if (mult == 10) pct = 100;
                bar_col = mult > 1 ? RGB(96, 165, 250) : theme->muted;
            } else if (idx == 5) {
                swprintf(vbuf, 48, L"< %ls >", move_group_label(state->move_group_index));
                pct = 100; bar_col = RGB(168, 85, 247);
            } else if (idx == 6) {
                wcscpy(vbuf, (career_state && career_state->sparring_grades_ready) ? L"Set All A" : L"Open Camp");
                pct = (career_state && career_state->sparring_grades_ready) ? 100 : 0; bar_col = RGB(250, 204, 21);
            } else if (idx == 7) {
                if (career_state && career_state->training_ready) { swprintf(vbuf, 48, L"%u/7 Days", (unsigned)career_state->training_days); pct = (int)(career_state->training_days * 100 / 7); }
                else { wcscpy(vbuf, L"Refill 7"); pct = 0; }
                bar_col = RGB(56, 189, 248);
            } else if (idx == 8) {
                if (career_state && career_state->fitness_ready) { unsigned fpct = (unsigned)(career_state->fitness / 100); swprintf(vbuf, 48, L"%u%%", fpct); pct = (int)(fpct > 100 ? 100 : fpct); }
                else { wcscpy(vbuf, L"Restore"); pct = 0; }
                bar_col = RGB(34, 197, 94);
            }
            if (idx != 2) {
                RECT vr = { cr.left + 12, cr.top + 30, cr.left + 116, cr.bottom - 6 };
                text(dc, font_small, vbuf, vr, foc ? RGB(255, 255, 255) : bar_col, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                if (pct >= 0) {
                    int tr_l = cr.left + 118, tr_r = cr.right - 14, tr_cy = cr.top + 43;
                    RECT track = { tr_l, tr_cy - 3, tr_r, tr_cy + 3 };
                    HBRUSH tb = CreateSolidBrush(RGB(32, 38, 52)); FillRect(dc, &track, tb); DeleteObject(tb);
                    int fill_w = (tr_r - tr_l) * (pct > 100 ? 100 : pct) / 100;
                    if (fill_w > 0) { RECT fill_r = { tr_l, tr_cy - 3, tr_l + fill_w, tr_cy + 3 }; HBRUSH fb = CreateSolidBrush(bar_col); FillRect(dc, &fill_r, fb); DeleteObject(fb); }
                    int bx = tr_l + fill_w, rad = foc ? 6 : 4;
                    HBRUSH bb = CreateSolidBrush(RGB(255, 255, 255)); HPEN bp = CreatePen(PS_SOLID, foc ? 2 : 1, foc ? theme->accent : bar_col);
                    HGDIOBJ ob2 = SelectObject(dc, bb), op2 = SelectObject(dc, bp); Ellipse(dc, bx - rad, tr_cy - rad, bx + rad, tr_cy + rad);
                    SelectObject(dc, ob2); SelectObject(dc, op2); DeleteObject(bb); DeleteObject(bp);
                }
            }
        }
        return;
    }
    static const wchar_t *short_stat_names[CAREER_STAT_COUNT] = {
        L"Punch Speed", L"Punch Power", L"Accuracy", L"Blocking", L"Head Movement", L"Footwork", L"Switch Stance", L"Kick Speed", L"Kick Power",
        L"Takedowns", L"Takedown Defense", L"Top Control", L"Bottom Control", L"Sub Offense", L"Sub Defense", L"Ground Striking", L"Clinch Striking", L"Clinch Control", L"Clinch Throws",
        L"Cardio", L"Chin", L"Body", L"Legs", L"Recovery", L"Cut Resistance"
    };
    int cat = sub - 1;
    int cat_start = menu_stat_cat_start(cat), cat_cnt = menu_stat_cat_count(cat);
    int act_w = (drawer.right - drawer.left - 32 - col_gap) / 2;
    const wchar_t *act_labels[2] = { L"Max All Stats (100)", L"Boost All Stats (+5)" };
    for (int a = 0; a < 2; ++a) {
        RECT ar = { drawer.left + 16 + a * (act_w + col_gap), content_top, drawer.left + 16 + (a + 1) * act_w + a * col_gap, content_top + 34 };
        int foc = (state->selection == a);
        row_surface(dc, ar, ui_box, is_pill_ui ? 12 : 6, foc ? theme->accent : RGB(22, 28, 40), foc ? theme->focus_border : theme->border);
        text(dc, font_small, act_labels[a], ar, foc ? RGB(255, 255, 255) : theme->text, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    int grid_top = content_top + 44;
    for (int idx = 0; idx < cat_cnt; ++idx) {
        int si = cat_start + idx, row_i = idx / 3, col_i = idx % 3;
        int cx = drawer.left + 16 + col_i * (cw + col_gap), cy = grid_top + row_i * (card_h + row_gap);
        RECT cr = { cx, cy, cx + cw, cy + card_h };
        int foc = (state->selection == 2 + idx);
        row_surface(dc, cr, ui_box, is_pill_ui ? 12 : 6, foc ? RGB(32, 40, 56) : RGB(14, 18, 25), foc ? theme->focus_border : theme->border);
        if (foc) draw_focus_bar(dc, cr, theme->accent);
        RECT lr = { cr.left + 12, cr.top + 6, cr.right - 12, cr.top + 28 };
        text(dc, font_small, short_stat_names[si], lr, foc ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        int has_val = (career_state && career_state->stats_ready && si < CAREER_STAT_COUNT);
        unsigned val = has_val ? (unsigned)career_state->stats[si] : 0;
        wchar_t vbuf[16]; if (has_val) swprintf(vbuf, 16, L"%u", val); else wcscpy(vbuf, L"--");
        RECT vr = { cr.left + 12, cr.top + 30, cr.left + 48, cr.bottom - 6 };
        COLORREF val_col = !has_val ? theme->muted : (val >= 95 ? RGB(34, 197, 94) : (val >= 88 ? RGB(96, 165, 250) : theme->accent));
        text(dc, font_main, vbuf, vr, foc ? RGB(255, 255, 255) : val_col, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        int tr_l = cr.left + 52, tr_r = cr.right - 16, tr_cy = cr.top + 43;
        RECT track = { tr_l, tr_cy - 3, tr_r, tr_cy + 3 };
        HBRUSH tb = CreateSolidBrush(RGB(32, 38, 52)); FillRect(dc, &track, tb); DeleteObject(tb);
        if (has_val) {
            int clamped = (int)(val > 100 ? 100 : val);
            int fill_w = (tr_r - tr_l) * clamped / 100;
            RECT fill_r = { tr_l, tr_cy - 3, tr_l + fill_w, tr_cy + 3 };
            HBRUSH fb = CreateSolidBrush(val_col); FillRect(dc, &fill_r, fb); DeleteObject(fb);
            int bx = tr_l + fill_w, rad = foc ? 7 : 5;
            HBRUSH bb = CreateSolidBrush(RGB(255, 255, 255)); HPEN bp = CreatePen(PS_SOLID, foc ? 2 : 1, foc ? theme->accent : val_col);
            HGDIOBJ ob2 = SelectObject(dc, bb), op2 = SelectObject(dc, bp); Ellipse(dc, bx - rad, tr_cy - rad, bx + rad, tr_cy + rad);
            SelectObject(dc, ob2); SelectObject(dc, op2); DeleteObject(bb); DeleteObject(bp);
        }
    }
#endif
    (void)bindings;
}
static void draw_inline_settings_body(HDC dc, RECT drawer, int body_top, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, int conflict, int ui_box, int is_pill_ui) {
    static const wchar_t *stabs[4] = { L"Appearance", L"Controls", L"Game & Replay", L"System & Tools" };
    static const wchar_t *setting_labels[]={L"Overlay button icons",L"Opening shortcut",L"UI scale",L"Launch " OVERLAY_GAME_NAME L" after PC restart",L"Xbox / Guide button",L"Windows Game Bar shortcut",L"Launcher setup...",L"Controller access",L"Screenshots folder",L"Reset overlay settings...",L"Patch in-game controller icons...",L"Check for updates...",L"Export support report...",L"Keybinds...",L"Theme...",L"Back",L"Font size",L"Box style",L"Window size",L"Visual auto-confirm fallback",L"Skip intros",L"Suppress online notices",L"Include overlay in screenshots",L"Skip title & network warnings...",L"Mute when unfocused",L"Replay after decisions",L"Experimental...",L"Instant Replay in fights",L"Fix career avatar...",L"Image readback always on",L"Master preset",L"Menu layout",L"Backdrop style",L"Replace Online tab with Parsectagon",L"Open Favorites tab first",L"Parsectagon website...",L"Discord community...",L"GitHub repository...",L"Unlock DLC & vanity items",L"UI style",L"Background",L"Background opacity",L"Background preset",L"Auto-detect input icons",L"Assist prompt speed",L"Blood & Gore level",L"No doctor stoppages",L"Hide game HUD",L"Fight speed",L"Ref stoppage",L"Fight ruleset",L"AI fight style",L"Camera FOV",L"Hide referee",L"Assist timing test preset",L"Custom assist speed",L"Assist event duration cap",L"Remove gloves (new fights)"};
    int stab = (state->settings_subtab >= 0 && state->settings_subtab < 4) ? state->settings_subtab : 0;
    int spage = topbar_settings_page(state);
    int cnt = topbar_settings_count(state);
    RECT subbar = { drawer.left + 14, body_top, drawer.right - 14, body_top + 30 };
    draw_inline_subtabs(dc, subbar, stabs, 4, stab, ui_box, is_pill_ui, theme, menu_display_icons(state));

    int col_gap = 12, row_h = (cnt > 14) ? 34 : 40, row_gap = (cnt > 14) ? 5 : 6;
    int cw = (drawer.right - drawer.left - 32 - col_gap) / 2;
    int ctrl_w = 152;
    int cur_y = subbar.bottom + 8, sec_col = 0, input_top = 0;
    wchar_t hud_desc[160];
    const wchar_t *foc_desc = L"Stick / D-Pad Up-Down to move · D-Pad ◄► to adjust · LT/RT for sub-tabs.";

    for (int i = 0; i < cnt; ++i) {
        int id = menu_setting_id(spage, i);
        const wchar_t *sec = NULL;
        if (stab == 0) {
            if (i == 0) sec = L"INTERFACE & THEME";
            else if (i == 4) sec = L"BACKGROUND & FOCUS";
            else if (i == 7) sec = L"INPUT & BEHAVIOR";
        } else if (stab == 1) {
            if (i == 0) sec = L"CONTROLLER & BINDINGS";
        } else if (stab == 2) {
            if (i == 0) sec = L"LAUNCHER & STARTUP";
            else if (menu_setting_id(PAGE_GAME_SETTINGS,i) == SETTING_AUDIO_FOCUS) sec = L"AUDIO, REPLAYS & ONLINE";
        } else {
            if (i == 0) sec = L"SCREENSHOTS & UPDATES";
            else if (i == 4) sec = L"COMMUNITY & RESET";
        }
        if (sec) {
            if (sec_col == 1) { cur_y += row_h + row_gap; sec_col = 0; }
            if (i > 0) cur_y += 3;
            RECT sl = { drawer.left + 18, cur_y, drawer.left + 250, cur_y + 18 };
            text(dc, font_stat_label, sec, sl, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            RECT line_r = { drawer.left + 210, cur_y + 9, drawer.right - 18, cur_y + 10 };
            HBRUSH lb = CreateSolidBrush(theme->border); FillRect(dc, &line_r, lb); DeleteObject(lb);
            cur_y += 20;
        }
        int col = sec_col,row_y=cur_y;
        if(stab==0&&i>=7){
            if(i==7)input_top=cur_y;
            int grid_row;settings_grid_pos(stab,i,&grid_row,&col);
            row_y=input_top+(grid_row-4)*(row_h+row_gap);
        }
        int rx = drawer.left + 16 + col * (cw + col_gap);
        RECT row_r = { rx, row_y, rx + cw, row_y + row_h };
        int focused = (i == state->selection);
        row_surface(dc, row_r, ui_box, is_pill_ui ? 12 : 6, focused ? RGB(32, 40, 56) : RGB(14, 18, 25), focused ? theme->focus_border : theme->border);
        if (focused) draw_focus_bar(dc, row_r, theme->accent);
        RECT label_r = { row_r.left + 14, row_r.top, row_r.right - ctrl_w - 8, row_r.bottom };
        RECT control_r = { row_r.right - ctrl_w - 8, row_r.top + 5, row_r.right - 8, row_r.bottom - 5 };
        text(dc, font_small, setting_labels[id], label_r, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        const wchar_t *val = NULL; int toggle = -1, arrows = 0; wchar_t tmp[48];
        switch (id) {
            case SETTING_UI_STYLE: val = menu_is_modern_ui(state->layout_style) ? L"Modern" : L"Classic"; arrows = 1; if (focused) foc_desc = L"Modern uses sleek top-edge pills and cards. Classic keeps the original boxed layouts."; break;
            case SETTING_LAYOUT_STYLE: val = layout_style_names[state->layout_style]; arrows = 1; if (focused) foc_desc = L"Choose a layout within the selected UI Style."; break;
            case SETTING_THEME: val = theme_choices[bindings->theme_choice]; if (focused) foc_desc = L"Open color theme presets or load custom #RRGGBB colors."; break;
            case SETTING_SCALE: swprintf(tmp, 48, L"%d%%", menu_scale(state)); val = tmp; arrows = 1; if (focused) foc_desc = L"Scale the overlay size from 50% to 300%. Press A to reset to default."; break;
            case SETTING_SCRIM_MODE: { static const wchar_t *m[] = { L"Off", L"Full Screen", L"Top Half" }; val = m[state->scrim_mode >= 0 && state->scrim_mode <= 2 ? state->scrim_mode : 1]; arrows = 1; if (focused) foc_desc = L"Dim the game behind the overlay (Full Screen, feathered Top Half, or Off)."; break; }
            case SETTING_SCRIM_PRESET: { static const wchar_t *p[] = { L"Octagon Arena", L"Fight Night", L"Championship Gold", L"Carbon Mesh", L"Pure Black" }; val = p[state->scrim_preset >= 0 && state->scrim_preset < 5 ? state->scrim_preset : 0]; arrows = 1; if (focused) foc_desc = L"Choose a GPU-rendered arena spotlight & cage mesh background style."; break; }
            case SETTING_SCRIM_OPACITY: if (focused) foc_desc = L"Adjust background dim intensity from 0% to 85% in 5% steps (D-Pad ◄►)."; break;
            case SETTING_ICONS: val = state->playstation_icons == OVERLAY_ICONS_XBOX ? L"Xbox" : state->playstation_icons == OVERLAY_ICONS_KEYBOARD ? L"Keyboard" : L"PlayStation"; arrows = 1; if (focused) foc_desc = L"Switch button prompt icons shown inside the overlay."; break;
            case SETTING_FAVORITES_FIRST: toggle = state->open_favorites_first; if (focused) foc_desc = L"Open on your pinned favorites. Off keeps the tab you last used."; break;
            case SETTING_KEYBINDS: val = L"Open"; if (focused) foc_desc = L"Customize keyboard hotkeys and controller button combos."; break;
            case SETTING_AUTO_ICONS: toggle = state->auto_icons; if (focused) foc_desc = L"Follow the last input device. Turn Off to lock the manual overlay icon style."; break;
            case SETTING_GUIDE: toggle = menu_guide_enabled(state); if (focused) foc_desc = L"Allow the Xbox / Guide button to open and close the overlay."; break;
            case SETTING_GAMEBAR: toggle = !conflict; if (focused) foc_desc = L"Toggle Windows Game Bar shortcut conflict prevention."; break;
            case SETTING_ACCESS: val = state->first_player_only ? L"Player 1 Only" : L"All Pads"; arrows = 1; if (focused) foc_desc = L"Restrict overlay navigation to Player 1 or allow all connected controllers."; break;
            case SETTING_AUTO_LAUNCH: toggle = menu_auto_launch(state); if (focused) foc_desc = L"Automatically relaunch the game after a PC restart."; break;
            case SETTING_SKIP_SPLASHES: toggle = state->skip_splashes; if (focused) foc_desc = L"Skip intro splash screens on startup."; break;
            case SETTING_SUPPRESS_ONLINE_NOTICES: toggle = state->suppress_online_notices; if (focused) foc_desc = L"Hide offline/server connection warning popups."; break;
            case SETTING_AUDIO_FOCUS: toggle = state->mute_background; if (focused) foc_desc = L"Automatically mute game audio when UFC 6 is not the active window."; break;
            case SETTING_DECISION_REPLAY: toggle = state->decision_replays; if (focused) foc_desc = L"Offer post-fight replays after decision wins."; break;
            case SETTING_INSTANT_REPLAY: toggle = state->instant_replay; if (focused) foc_desc = L"Enable Instant Replay inside the in-game pause menu for new offline fights."; break;
            case SETTING_REMOVE_GLOVES:toggle=state->remove_gloves;if(focused)foc_desc=remove_gloves_description(state->remove_gloves);break;
            case SETTING_ASSIST_TEST_PRESET: case SETTING_ASSIST_SPEED_PERCENT: case SETTING_ASSIST_DURATION_PERCENT: case SETTING_NO_SLOWMO_ASSISTS: val=assist_setting_value(state,id,tmp,48);arrows=1;if(focused)foc_desc=assist_setting_description(id);break;
            case SETTING_BLOOD_GORE: { static const wchar_t *gl[] = { L"Off (Clean)", L"Low", L"Normal", L"Heavy", L"Brutal" }; val = gl[(state->blood_gore_level >= 0 && state->blood_gore_level <= 4) ? state->blood_gore_level : 2]; arrows = 1; if (focused) foc_desc = L"Scale blood spray, cuts, bruising, cloth soak, drip transfer and octagon canvas splatter live in fights."; break; }
            case SETTING_NO_DOCTOR_STOPPAGE: toggle = state->no_doctor_stoppage; if (focused) foc_desc = L"Prevent doctor checks and cut stoppages even with heavy facial cuts (great with Heavy/Brutal gore)."; break;
            case SETTING_HIDE_GAME_HUD: toggle = state->hide_game_hud; if (focused) foc_desc = hide_hud_description(hud_desc, 160); break;
            case SETTING_FIGHT_SPEED: { static const wchar_t *fs[] = { L"0.50x Slow-Mo", L"0.75x Tactical", L"1.0x Normal", L"1.25x Fast", L"1.50x Turbo" }; val = fs[(state->fight_speed >= 0 && state->fight_speed <= 4) ? state->fight_speed : 2]; arrows = 1; if (focused) foc_desc = L"Scale live fight simulation speed from 0.50x slow-mo up to 1.50x turbo (auto-restores on menus/pause)."; break; }
            case SETTING_REF_STOPPAGE: { static const wchar_t *rs[] = { L"Normal", L"Late (Yamasaki)", L"Disabled (No Stop)" }; val = rs[(state->ref_stoppage_mode >= 0 && state->ref_stoppage_mode <= 2) ? state->ref_stoppage_mode : 0]; arrows = 1; if (focused) foc_desc = L"Mario Yamasaki mode: delay ref stoppages for extra follow-up shots, or disable ref stoppages completely."; break; }
            case SETTING_FIGHT_RULESET: { static const wchar_t *fr[] = { L"Normal", L"Bare-Knuckle", L"Glass Cannon", L"Iron Chin", L"Rampage Slams" }; val = fr[(state->fight_ruleset >= 0 && state->fight_ruleset <= 4) ? state->fight_ruleset : 0]; arrows = 1; if (focused) foc_desc = L"Bare-Knuckle also enables glove removal for new fights. Use Remove gloves to override it; wait at the main menu until ready."; break; }
            case SETTING_AI_STYLE: { static const wchar_t *ai[] = { L"Normal", L"Stand & Bang", L"Brawler", L"Dagestani", L"Sub Hunter" }; val = ai[(state->ai_fight_style >= 0 && state->ai_fight_style <= 4) ? state->ai_fight_style : 0]; arrows = 1; if (focused) foc_desc = L"Override CPU fight tendencies live: Stand & Bang (no takedowns), Brawler, Dagestani wrestling or Sub Hunter."; break; }
            case SETTING_BROADCAST_FOV: { static const wchar_t *bf[] = { L"Default", L"Cinematic (-8\x00B0)", L"Wide (+10\x00B0)", L"Ultra-Wide (+20\x00B0)", L"Max (+30\x00B0)" }; val = bf[(state->broadcast_fov >= 0 && state->broadcast_fov <= 4) ? state->broadcast_fov : 0]; arrows = 1; if (focused) foc_desc = L"Widen or tighten the live fight camera FOV across all broadcast/gameplay angles."; break; }
            case SETTING_HIDE_REFEREE: toggle = state->hide_referee; if (focused) foc_desc = L"Turn the referee invisible during fights so he never blocks FPV, Ref-Cam or Photo Mode shots."; break;
            case SETTING_REPLACE_ONLINE: toggle = state->replace_online_tab; if (focused) foc_desc = L"Replace the in-game Online tab with the Parsectagon multiplayer lobby."; break;
            case SETTING_AVATAR_REPAIR: val = state->avatar_mode==AVATAR_READBACK_REPAIR?L"Finish repair":L"Open"; if(focused)foc_desc=L"Rebuild the Saved Careers portrait using temporary image readback."; break;
            case SETTING_GAME_ICONS: val = L"Launch"; if (focused) foc_desc = L"Launch the Controller Icons Mod tool to customize in-game button icons."; break;
            case SETTING_SCREENSHOT_UI: toggle = state->screenshot_include_ui; if (focused) foc_desc = L"Include the overlay itself when saving screenshots."; break;
            default: val = L"Open"; break;
        }
        if (id == SETTING_SCRIM_OPACITY) {
            int opv = (state->scrim_opacity >= 0 && state->scrim_opacity <= 85) ? state->scrim_opacity : 20;
            wchar_t opb[16]; swprintf(opb, 16, L"%d%%", opv);
            RECT vr = { control_r.left, control_r.top, control_r.left + 40, control_r.bottom };
            text(dc, font_small, opb, vr, focused ? RGB(255, 255, 255) : theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            int tr_l = control_r.left + 42, tr_r = control_r.right - 8, tr_cy = (control_r.top + control_r.bottom) / 2;
            RECT track = { tr_l, tr_cy - 3, tr_r, tr_cy + 3 }; HBRUSH tb = CreateSolidBrush(RGB(32, 38, 52)); FillRect(dc, &track, tb); DeleteObject(tb);
            int fw = (tr_r - tr_l) * opv / 85;
            if (fw > 0) { RECT fr = { tr_l, tr_cy - 3, tr_l + fw, tr_cy + 3 }; HBRUSH fb = CreateSolidBrush(theme->accent); FillRect(dc, &fr, fb); DeleteObject(fb); }
            int bx = tr_l + fw, rad = focused ? 6 : 4;
            HBRUSH bb = CreateSolidBrush(RGB(255, 255, 255)); HPEN bp = CreatePen(PS_SOLID, focused ? 2 : 1, theme->accent);
            HGDIOBJ ob2 = SelectObject(dc, bb), op2 = SelectObject(dc, bp); Ellipse(dc, bx - rad, tr_cy - rad, bx + rad, tr_cy + rad);
            SelectObject(dc, ob2); SelectObject(dc, op2); DeleteObject(bb); DeleteObject(bp);
        } else if (toggle >= 0) {
            toggle_switch(dc, control_r, toggle, focused);
        } else {
            value_chip(dc, control_r, val ? val : L"Open", focused, arrows);
        }
        if (sec_col == 1 || i == cnt - 1) { cur_y += row_h + row_gap; sec_col = 0; } else { sec_col = 1; }
    }
    RECT info_r = { drawer.left + 16, drawer.bottom - 68, drawer.right - 16, drawer.bottom - 42 };
    row_surface(dc, info_r, ui_box, is_pill_ui ? 10 : 6, RGB(12, 16, 24), theme->border);
    RECT info_t = { info_r.left + 12, info_r.top, info_r.right - 12, info_r.bottom };
    wchar_t tuned_desc[320];text(dc, font_small, tuning_description(menu_setting_id(spage,state->selection), foc_desc, tuned_desc, 320), info_t, RGB(220, 228, 240), DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}
static void draw_modern_tab_rows_ex(HDC dc, RECT panel, int start_y, int item_h, int gap, int columns, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int style = bindings->box_style;
    if(state->topbar_tab==TOPBAR_PHOTO){
        static const wchar_t *const tabs[]={L"Photo Mode",L"FPV Camera"};
        RECT subbar={panel.left+14,start_y,panel.right-14,start_y+30};
        draw_inline_subtabs(dc,subbar,tabs,2,state->photo_subtab==1,style,style==3,theme,menu_display_icons(state));
        start_y+=40;
    }
    int item_count = topbar_tab_rows_for(state);
    int rows_needed = columns == 2 ? (item_count + 1) / 2 : item_count;
    if (rows_needed > 8) { item_h = 28; gap = 4; }
    else if (rows_needed > 6) { item_h = 34; gap = 5; }
    if(state->topbar_tab==TOPBAR_PHOTO&&item_h<40)item_h=40;
    int col_gap = 10;
    int avail_w = (panel.right - panel.left) - 32;
    int col_w = columns == 2 ? (avail_w - col_gap) / 2 : avail_w;
    int ctrl_w = col_w < 420 ? 116 : (col_w < 460 ? 132 : 156);
    for (int i = 0; i < item_count; ++i) {
        int row_i = columns == 2 ? (i / 2) : i;
        int col_i = columns == 2 ? (i % 2) : 0;
        int rx = panel.left + 16 + col_i * (col_w + col_gap);
        int y = start_y + row_i * (item_h + gap);
        RECT row_rect = { rx, y, rx + col_w, y + item_h };
        int focused = (i == state->selection);
        COLORREF fill = focused ? RGB(32, 40, 56) : RGB(14, 18, 25);
        COLORREF stroke = focused ? theme->focus_border : theme->border;
        row_surface(dc, row_rect, style, style == 3 ? 14 : 6, fill, stroke);
        if (focused) draw_focus_bar(dc, row_rect, theme->accent);

        RECT label_rect = { row_rect.left + 16, row_rect.top, row_rect.right - ctrl_w - 14, row_rect.bottom };
        RECT control_rect = { row_rect.right - ctrl_w - 10, row_rect.top + 6, row_rect.right - 10, row_rect.bottom - 6 };

        if (state->topbar_tab == TOPBAR_QUICK) {
            if (i < 5) {
                const wchar_t *act_items[] = { L"Resume game", L"Take screenshot", L"Restart game...", L"Quit game...", L"Post-fight report..." };
                text(dc, font_main, act_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                if (i == 0) value_chip(dc, control_rect, L"Back to Octagon", focused, 0);
                else if (i == 1) value_chip(dc, control_rect, L"Save PNG", focused, 0);
                else if (i == 4) value_chip(dc, control_rect, L"View", focused, 0);
                else value_chip(dc, control_rect, L"Confirm", focused, 0);
            } else {
                draw_favorite_tab_row(dc, label_rect, control_rect, i - 5, focused, state, theme, cheat_states, cheat_enabled, ko_state);
            }
        } else if (state->topbar_tab == TOPBAR_LOBBY) {
            const wchar_t *lob_items[] = { L"Parsectagon Lobby Home", L"Browse fight rooms", L"Parsec Stream Quality Presets", L"Host a fight room" };
            text(dc, font_main, lob_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            if (i == 0) value_chip(dc, control_rect, L"Lobby Home", focused, 0);
            else if (i == 1) value_chip(dc, control_rect, L"Browse Rooms", focused, 0);
            else if (i == 2) value_chip(dc, control_rect, L"Presets", focused, 0);
            else value_chip(dc, control_rect, L"Host Fight", focused, 0);
        } else if (state->topbar_tab == TOPBAR_CHEATS) {
#ifdef UFC4_OVERLAY
            const wchar_t *cht_items[] = { L"Player 1 Infinite Stamina", L"Player 1 No Damage (HP)", L"Next Hit KO", L"Unlock DLC & vanity items", L"Savegame backups..." };
#else
            const wchar_t *cht_items[] = { L"Player 1 Infinite Stamina", L"Player 1 No Damage (HP)", L"Next Hit KO", L"Savegame backups...", L"Career & Fighter Cheats" };
#endif
            text(dc, font_main, cht_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            if (i == 0 || i == 1) {
                int which = i == 0 ? LIVE_STAMINA : LIVE_HEALTH;
                if (cheat_states[which] == LIVE_LAUNCHER) value_chip(dc, control_rect, L"PORTHEON", focused, 0);
                else if (cheat_states[which] == LIVE_GAME) value_chip(dc, control_rect, L"Game setting", focused, 0);
                else if (cheat_states[which] == LIVE_WAIT && cheat_enabled[which]) value_chip(dc, control_rect, L"Pending", focused, 0);
                else toggle_switch(dc, control_rect, cheat_enabled[which], focused);
            }
            else if (i == 2) toggle_switch(dc, control_rect, ko_state == 1, focused);
#ifdef UFC4_OVERLAY
            else if (i == 3) toggle_switch(dc, control_rect, state->unlock_dlc, focused);
#endif
            else value_chip(dc, control_rect, L"Open", focused, 0);
        } else if (state->topbar_tab == TOPBAR_PHOTO) {
            int photo_item=topbar_photo_item(state,i);
            const wchar_t *pht_items[] = { L"Freecam Photo Mode", L"Freeze Fight Action", L"Visual Effects & Filters...", L"Custom Watermark & Brand...", L"FPV / POV Camera (Beta)", L"FPV Auto-Trigger", L"FPV Hide Player Head", L"FPV Pitch Angle", L"FPV Eye Height", L"FPV Forward / Back", L"FPV Field of View", L"FPV Grapple Auto-Exit", L"Photo HUD Style", L"FPV HUD Position", L"HUD Glass Opacity", L"FPV Head Feel", L"FPV Show Cage" };
            static const wchar_t *fpv_names[] = { L"Off", L"Fighter 1", L"Fighter 2", L"Ref-Cam", L"Ringside" };
            static const wchar_t *auto_names[] = { L"Off (Manual)", L"Replays Only", L"Live Fight", L"Fight + Replays" };
            static const wchar_t *photo_hud_names[] = { L"Glass Right", L"Glass Bottom-R", L"Glass Left", L"Bottom Pill", L"Classic" };
            static const wchar_t *fpv_hud_names[] = { L"Right", L"Bottom Right", L"Left", L"Bottom Left" };
            static const wchar_t *feel_names[] = { L"Gimbal", L"Natural", L"Helmet Cam" };
            wchar_t tune_buf[32];
            int fov_v = (state->fpv_fov_deg >= 60 && state->fpv_fov_deg <= 110) ? state->fpv_fov_deg : 90;
            int grp_v = (state->fpv_grapple_cm < 0) ? 0 : (state->fpv_grapple_cm == 0 ? 65 : state->fpv_grapple_cm);
            text(dc, font_main, pht_items[photo_item], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            if (photo_item == 0) toggle_switch(dc, control_rect, state->photo_active, focused);
            else if (photo_item == 1) toggle_switch(dc, control_rect, state->photo_frozen, focused);
            else if (photo_item == 2) value_chip(dc, control_rect, L"10 FX Sliders", focused, 0);
            else if (photo_item == 3) value_chip(dc, control_rect, L"PORTHEON ID", focused, 0);
            else if (photo_item == 4) value_chip(dc, control_rect, fpv_names[(state->fpv_mode >= 0 && state->fpv_mode < 5) ? state->fpv_mode : 0], focused, 1);
            else if (photo_item == 5) value_chip(dc, control_rect, auto_names[state->fpv_auto_trigger & 3], focused, 1);
            else if (photo_item == 6) toggle_switch(dc, control_rect, state->fpv_hide_head != 0, focused);
            else if (photo_item == 7) { swprintf(tune_buf, 32, L"%+d\x00B0", state->fpv_pitch_deg); value_chip(dc, control_rect, tune_buf, focused, 1); }
            else if (photo_item == 8) { swprintf(tune_buf, 32, L"%+.2f m", state->fpv_height_offset_cm * 0.01f); value_chip(dc, control_rect, tune_buf, focused, 1); }
            else if (photo_item == 9) { swprintf(tune_buf, 32, L"%+.2f m", 0.24f + state->fpv_fwd_offset_cm * 0.01f); value_chip(dc, control_rect, tune_buf, focused, 1); }
            else if (photo_item == 10) { swprintf(tune_buf, 32, L"%d\x00B0", fov_v); value_chip(dc, control_rect, tune_buf, focused, 1); }
            else if (photo_item == 11) { if (grp_v == 0) value_chip(dc, control_rect, L"Off", focused, 1); else { swprintf(tune_buf, 32, L"%.2f m", grp_v * 0.01f); value_chip(dc, control_rect, tune_buf, focused, 1); } }
            else if (photo_item == 12) value_chip(dc, control_rect, photo_hud_names[(state->photo_hud_style >= 0 && state->photo_hud_style < 5) ? state->photo_hud_style : 0], focused, 1);
            else if (photo_item == 13) value_chip(dc, control_rect, fpv_hud_names[(state->fpv_hud_style >= 0 && state->fpv_hud_style < 4) ? state->fpv_hud_style : 0], focused, 1);
            else if (photo_item == 15) value_chip(dc, control_rect, feel_names[(state->fpv_head_feel >= 0 && state->fpv_head_feel < 3) ? state->fpv_head_feel : 0], focused, 1);
            else if (photo_item == 16) toggle_switch(dc, control_rect, state->fpv_show_cage != 0, focused);
            else { swprintf(tune_buf, 32, L"%d%%", menu_hud_opacity(state)); value_chip(dc, control_rect, tune_buf, focused, 1); }
        } else if (state->topbar_tab == TOPBAR_SETTINGS) {
            const wchar_t *sett_items[] = { L"Layout", L"Appearance & theme...", L"Controls & keybinds...", L"All settings..." };
            text(dc, font_main, sett_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            if (i == 0) value_chip(dc, control_rect, layout_style_names[state->layout_style], focused, 1);
            else if (i == 1) value_chip(dc, control_rect, theme_choices[bindings->theme_choice], focused, 0);
            else if (i == 2) value_chip(dc, control_rect, L"Keybinds", focused, 0);
            else value_chip(dc, control_rect, L"Open", focused, 0);
        }
    }
}

static void draw_modern_footer(HDC dc, RECT footer, const MenuState *state, const OverlayTheme *theme, int style, int ps, const wchar_t *message, int compact) {
    row_surface(dc, footer, style, style == 3 ? 16 : 6, theme->surface, theme->border);
    int icon_sz = 20;
    int icon_y = footer.top + (footer.bottom - footer.top - icon_sz) / 2;
    int x = footer.left + 12;
    COLORREF leg = RGB(238, 242, 248);
    if (state->page == PAGE_FAVORITE_SEARCH) {
        const struct { uint32_t bit; const wchar_t *label; int w; } tips[] = {
            { PAD_A, L"Enter", 70 },
            { PAD_X, L"Del", 54 },
            { PAD_Y, L"Space", 68 },
            { PAD_LB, L"Clear", 86 },
            { PAD_B, L"Back", 58 }
        };
        for (int ti = 0; ti < 5 && x + tips[ti].w < footer.right - 8; ++ti) {
            if (tips[ti].bit == PAD_LB) {
                int by = footer.top + (footer.bottom - footer.top - 16) / 2;
                controller_artwork_draw(dc, x, by, 20, 16, PAD_LB, ps);
                controller_artwork_draw(dc, x + 22, by, 20, 16, PAD_RB, ps);
                RECT lr = { x + 46, footer.top, x + tips[ti].w, footer.bottom };
                text(dc, font_small, tips[ti].label, lr, leg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                x += tips[ti].w + 4;
            } else {
                controller_artwork_draw(dc, x, icon_y, icon_sz, icon_sz, tips[ti].bit, ps);
                RECT lr = { x + 24, footer.top, x + tips[ti].w, footer.bottom };
                text(dc, font_small, tips[ti].label, lr, leg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                x += tips[ti].w + 4;
            }
        }
        if (message && message[0] && footer.right - x > 90) {
            RECT hint = { x + 6, footer.top, footer.right - 12, footer.bottom };
            text(dc, font_small, message, hint, theme->accent, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }
        return;
    }
    controller_artwork_draw(dc, x, icon_y, icon_sz, icon_sz, 0, ps);
    RECT nav_r = { x + 26, footer.top, x + 76, footer.bottom };
    text(dc, font_small, L"Nav", nav_r, leg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    x += 78;
    controller_artwork_draw(dc, x, icon_y, icon_sz, icon_sz, PAD_A, ps);
    RECT a_r = { x + 25, footer.top, x + 80, footer.bottom };
    text(dc, font_small, L"Select", a_r, leg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    x += 82;
    controller_artwork_draw(dc, x, icon_y, icon_sz, icon_sz, PAD_B, ps);
    RECT b_r = { x + 25, footer.top, x + 76, footer.bottom };
    text(dc, font_small, L"Close", b_r, leg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    x += 78;
    if (!compact && footer.right - x > 140) {
        int bump_y = footer.top + (footer.bottom - footer.top - 16) / 2;
        controller_artwork_draw(dc, x, bump_y, 20, 16, PAD_LB, ps);
        controller_artwork_draw(dc, x + 22, bump_y, 20, 16, PAD_RB, ps);
        RECT tab_r = { x + 46, footer.top, x + 86, footer.bottom };
        text(dc, font_small, L"Tabs", tab_r, leg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        x += 88;
    }
    if (!compact && state->page == PAGE_MAIN && menu_is_top_edge_layout(state) && (state->topbar_tab == TOPBAR_CHEATS || state->topbar_tab == TOPBAR_SETTINGS) && footer.right - x > 160) {
        int trig_y = footer.top + (footer.bottom - footer.top - 16) / 2;
        controller_artwork_draw(dc, x, trig_y, 22, 16, PAD_LT, ps);
        controller_artwork_draw(dc, x + 24, trig_y, 22, 16, PAD_RT, ps);
        RECT str = { x + 50, footer.top, x + 114, footer.bottom };
        text(dc, font_small, L"Sub-tabs", str, leg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        x += 116;
    }
    if (state->page == PAGE_MAIN && state->layout_style != LAYOUT_CLASSIC && footer.right - x > 140) {
        if (state->topbar_tab == TOPBAR_PHOTO && state->photo_subtab == 1) {
            controller_artwork_draw(dc, x, icon_y, icon_sz, icon_sz, PAD_X, ps);
            RECT sr = { x + 24, footer.top, x + 104, footer.bottom };
            text(dc, font_small, L"Live HUD", sr, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            x += 106;
        } else {
            controller_artwork_draw(dc, x, icon_y, icon_sz, icon_sz, PAD_Y, ps);
            RECT sr = { x + 24, footer.top, x + 78, footer.bottom };
            text(dc, font_small, L"Search", sr, leg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            x += 80;
        }
    }
    if (footer.right - x > 90) {
        RECT hint = { x + 6, footer.top, footer.right - 12, footer.bottom };
        wchar_t buf[128];
        if (message && message[0]) lstrcpynW(buf, message, 128);
        else if (state->page == PAGE_MAIN && menu_is_top_edge_layout(state) && (state->topbar_tab == TOPBAR_CHEATS || state->topbar_tab == TOPBAR_SETTINGS || state->topbar_tab == TOPBAR_PHOTO))
            wcscpy(buf, L"D-Pad ◄►: Change");
        else swprintf(buf, 128, L"%ls", layout_style_names[state->layout_style]);
        text(dc, font_small, buf, hint, (message && message[0]) ? theme->accent : leg, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
}

static void draw_modern_tab_rows(HDC dc, RECT panel, int start_y, int item_h, int gap, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    draw_modern_tab_rows_ex(dc, panel, start_y, item_h, gap, 1, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
}

static void draw_sideblade_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, int conflict, int owner_player, int has_owner, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state), style = bindings->box_style;
    const wchar_t *tabs[] = { L"Quick", L"Lobby", L"Cheats", L"Photo", L"Settings" };
    const wchar_t *headers[] = { L"QUICK ACTIONS & FAVORITES", L"ONLINE LOBBY", L"LIVE CHEATS", L"PHOTO MODE", L"SETTINGS" };

    RECT rail = { 14, 14, 168, r.bottom - 14 };
    row_surface(dc, rail, style, style == 3 ? 16 : 8, theme->surface, theme->border);
    lobby_brand_mark_draw(dc, rail.left + 12, rail.top + 12);
    RECT b1 = { rail.left + 42, rail.top + 10, rail.right - 10, rail.top + 38 };
    text(dc, font_stat_label, L"PARSECTAGON", b1, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { rail.left + 10, rail.top + 56 + slot * 50, rail.right - 10, rail.top + 96 + slot * 50 };
        int act = (t == state->topbar_tab);
        if (act) row_surface(dc, tb, style, style == 3 ? 12 : 6, theme->accent, theme->focus_border);
        text(dc, font_main, tabs[t], tb, act ? RGB(255,255,255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }
    wchar_t owner[32];
    if (owner_player > 0) swprintf(owner, 32, L"P%d Active", owner_player);
    else wcscpy(owner, has_owner ? L"P1 Active" : L"Waiting");
    RECT ow = { rail.left + 12, rail.bottom - 38, rail.right - 12, rail.bottom - 12 };
    text(dc, font_small, owner, ow, RGB(120, 240, 160), DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    RECT panel = { rail.right + 12, 14, r.right - 14, r.bottom - 58 };
    row_surface(dc, panel, style, style == 3 ? 16 : 8, theme->surface, theme->border);
    RECT ht = { panel.left + 18, panel.top + 12, panel.right - 90, panel.top + 38 };
    text(dc, font_stat_label, headers[state->topbar_tab], ht, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    controller_artwork_draw(dc, panel.right - 76, panel.top + 12, 26, 22, PAD_LB, ps);
    controller_artwork_draw(dc, panel.right - 44, panel.top + 12, 26, 22, PAD_RB, ps);

    draw_modern_tab_rows(dc, panel, panel.top + 50, 44, 8, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    RECT foot = { panel.left, panel.bottom + 8, panel.right, r.bottom - 14 };
    draw_modern_footer(dc, foot, state, theme, style, ps, message && message[0] ? message : (conflict ? L"Game Bar active" : NULL), 1);
}

static void draw_bottomdock_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, int conflict, int owner_player, int has_owner, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state), style = bindings->box_style;
    const wchar_t *tabs[] = { L"Quick", L"Lobby", L"Cheats", L"Photo", L"Settings" };
    const wchar_t *headers[] = { L"QUICK ACTIONS & FAVORITES", L"PARSECTAGON LOBBY", L"LIVE CHEATS & LAB", L"PHOTO MODE", L"APPEARANCE & SYSTEM" };

    int item_count = topbar_tab_rows_for(state);
    int drawer_w = 640, drawer_h = 44 + item_count * 46 + 44;
    int dock_y = r.bottom - 62;
    RECT drawer = { (r.right - drawer_w) / 2, dock_y - drawer_h - 10, (r.right + drawer_w) / 2, dock_y - 10 };
    row_surface(dc, drawer, style, style == 3 ? 18 : 10, theme->surface, theme->border);
    RECT ht = { drawer.left + 20, drawer.top + 8, drawer.right - 20, drawer.top + 34 };
    text(dc, font_stat_label, headers[state->topbar_tab], ht, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT hr = { drawer.left + 20, drawer.top + 8, drawer.right - 20, drawer.top + 34 };
    text(dc, font_small, (message && message[0]) ? message : (conflict ? L"Game Bar active" : master_preset_names[state->master_preset]), hr, theme->muted, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    draw_modern_tab_rows(dc, drawer, drawer.top + 40, 40, 6, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    RECT foot = { drawer.left + 16, drawer.bottom - 40, drawer.right - 16, drawer.bottom - 8 };
    draw_modern_footer(dc, foot, state, theme, style, ps, NULL, 0);

    RECT dock = { 24, dock_y, r.right - 24, r.bottom - 14 };
    row_surface(dc, dock, style, style == 3 ? 22 : 10, theme->surface, theme->border);
    lobby_brand_mark_draw(dc, dock.left + 14, dock.top + 11);
    RECT bn = { dock.left + 44, dock.top, dock.left + 150, dock.bottom };
    text(dc, font_stat_label, OVERLAY_GAME_NAME, bn, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    int visible_tabs = 3 + UFC6_ENABLE_LOBBY + UFC6_ENABLE_PHOTO;
    int tab_x = dock.left + 146, tab_w = 102;
    controller_artwork_draw(dc, tab_x - 34, dock.top + 12, 28, 22, PAD_LB, ps);
    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { tab_x + slot * (tab_w + 6), dock.top + 9, tab_x + (slot + 1) * tab_w + slot * 6, dock.bottom - 9 };
        int act = (t == state->topbar_tab);
        if (act) row_surface(dc, tb, style, style == 3 ? 14 : 6, theme->accent, theme->focus_border);
        text(dc, font_small, tabs[t], tb, act ? RGB(255,255,255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }
    controller_artwork_draw(dc, tab_x + visible_tabs * (tab_w + 6) + 4, dock.top + 12, 28, 22, PAD_RB, ps);
    wchar_t ow[32];
    if (owner_player > 0) swprintf(ow, 32, L"P%d", owner_player); else wcscpy(ow, has_owner ? L"P1" : L"--");
    RECT ob = { dock.right - 74, dock.top + 10, dock.right - 14, dock.bottom - 10 };
    row_surface(dc, ob, style, style == 3 ? 10 : 5, RGB(18, 42, 28), RGB(40, 110, 60));
    text(dc, font_small, ow, ob, RGB(120, 240, 160), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static void draw_bento_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, int conflict, int owner_player, int has_owner, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state), style = bindings->box_style;
    const wchar_t *tabs[] = { L"Quick Actions", L"Fight Lobby", L"Live Cheats", L"Photo Mode", L"UI & Settings" };
    const wchar_t *headers[] = { L"QUICK ACTIONS & FAVORITES", L"ONLINE MATCHMAKING", L"CHEATS & SPARRING", L"CAMERA & FX", L"OVERLAY PRESETS" };

    RECT shell = { 16, 16, r.right - 16, r.bottom - 16 };
    row_surface(dc, shell, style, style == 3 ? 20 : 12, theme->surface, theme->border);

    RECT left = { shell.left + 14, shell.top + 14, shell.left + 234, shell.bottom - 14 };
    lobby_brand_mark_draw(dc, left.left + 4, left.top + 4);
    RECT bn = { left.left + 36, left.top + 2, left.right, left.top + 28 };
    text(dc, font_stat_label, L"PARSECTAGON", bn, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { left.left, left.top + 44 + slot * 44, left.right, left.top + 82 + slot * 44 };
        int act = (t == state->topbar_tab);
        row_surface(dc, tb, style, style == 3 ? 12 : 6, act ? theme->accent : RGB(18, 22, 31), act ? theme->focus_border : theme->border);
        text(dc, font_small, tabs[t], tb, act ? RGB(255,255,255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }

    RECT stat1 = { left.left, left.bottom - 72, left.left + 106, left.bottom - 14 };
    RECT stat2 = { left.left + 114, left.bottom - 72, left.right, left.bottom - 14 };
    row_surface(dc, stat1, style, 6, RGB(14, 18, 25), theme->border);
    row_surface(dc, stat2, style, 6, RGB(14, 18, 25), theme->border);
    wchar_t ow[32];
    if (owner_player > 0) swprintf(ow, 32, L"P%d Pad", owner_player); else wcscpy(ow, has_owner ? L"P1 Pad" : L"Waiting");
    text(dc, font_small, ow, stat1, RGB(120, 240, 160), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    text(dc, font_small, conflict ? L"GameBar" : L"Vulkan", stat2, theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    RECT right = { left.right + 14, shell.top + 14, shell.right - 14, shell.bottom - 58 };
    RECT ht = { right.left + 16, right.top + 4, right.right - 90, right.top + 32 };
    text(dc, font_stat_label, headers[state->topbar_tab], ht, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    controller_artwork_draw(dc, right.right - 76, right.top + 6, 26, 22, PAD_LB, ps);
    controller_artwork_draw(dc, right.right - 44, right.top + 6, 26, 22, PAD_RB, ps);

    draw_modern_tab_rows(dc, right, right.top + 42, 46, 10, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    RECT foot = { right.left + 12, shell.bottom - 50, right.right - 12, shell.bottom - 14 };
    draw_modern_footer(dc, foot, state, theme, style, ps, message, 0);
}

static void draw_broadcast_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, int conflict, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state), style = bindings->box_style;
    const wchar_t *tabs[] = { L"QUICK", L"LOBBY", L"CHEATS", L"PHOTO", L"UI" };
    RECT card = { 14, 14, r.right - 14, r.bottom - 14 };
    row_surface(dc, card, style, style == 3 ? 12 : 4, theme->surface, theme->border);
    RECT bar = { card.left, card.top + 4, card.left + 5, card.bottom - 4 };
    HBRUSH ab = CreateSolidBrush(theme->accent); FillRect(dc, &bar, ab); DeleteObject(ab);

    lobby_brand_mark_draw(dc, card.left + 16, card.top + 12);
    RECT bn = { card.left + 48, card.top + 10, card.right - 90, card.top + 34 };
    text(dc, font_stat_label, L"PARSECTAGON LIVE", bn, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    controller_artwork_draw(dc, card.right - 76, card.top + 11, 24, 20, PAD_LB, ps);
    controller_artwork_draw(dc, card.right - 46, card.top + 11, 24, 20, PAD_RB, ps);

    int tx = card.left + 16, tw = 96;
    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { tx + slot * (tw + 6), card.top + 44, tx + (slot + 1) * tw + slot * 6, card.top + 72 };
        int act = (t == state->topbar_tab);
        row_surface(dc, tb, style, 4, act ? theme->accent : RGB(18, 22, 31), act ? theme->focus_border : theme->border);
        text(dc, font_small, tabs[t], tb, act ? RGB(255,255,255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }

    draw_modern_tab_rows(dc, card, card.top + 84, 42, 6, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    RECT foot = { card.left + 14, card.bottom - 46, card.right - 14, card.bottom - 12 };
    draw_modern_footer(dc, foot, state, theme, style, ps, message && message[0] ? message : (conflict ? L"Game Bar" : NULL), 1);
}

static void draw_octagon_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, int conflict, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state);
    const wchar_t *tabs[] = { L"Quick", L"Lobby", L"Cheats", L"Photo", L"Settings" };
    const wchar_t *headers[] = { L"QUICK ACTIONS & FAVORITES", L"FIGHT LOBBY", L"LIVE CHEATS", L"PHOTO & FX", L"UI & SETTINGS" };

    RECT hub = { 20, 68, 250, r.bottom - 68 };
    row_surface(dc, hub, 4, 24, theme->surface, theme->accent);
    lobby_brand_mark_draw(dc, hub.left + 22, hub.top + 22);
    RECT bn = { hub.left + 52, hub.top + 20, hub.right - 16, hub.top + 44 };
    text(dc, font_stat_label, L"PARSECTAGON", bn, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { hub.left + 24, hub.top + 56 + slot * 34, hub.right - 24, hub.top + 86 + slot * 34 };
        int act = (t == state->topbar_tab);
        if (act) row_surface(dc, tb, 4, 8, theme->accent, theme->focus_border);
        text(dc, font_small, tabs[t], tb, act ? RGB(255,255,255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }
    controller_artwork_draw(dc, hub.left + 74, hub.bottom - 38, 26, 22, PAD_LB, ps);
    controller_artwork_draw(dc, hub.left + 128, hub.bottom - 38, 26, 22, PAD_RB, ps);

    RECT panel = { hub.right + 16, 20, r.right - 20, r.bottom - 64 };
    row_surface(dc, panel, 4, 16, theme->surface, theme->border);
    RECT ht = { panel.left + 20, panel.top + 12, panel.right - 20, panel.top + 38 };
    text(dc, font_stat_label, headers[state->topbar_tab], ht, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    draw_modern_tab_rows(dc, panel, panel.top + 48, 44, 8, state, bindings, theme, cheat_states, cheat_enabled, ko_state);

    RECT foot = { panel.left, panel.bottom + 8, panel.right, r.bottom - 18 };
    draw_modern_footer(dc, foot, state, theme, 4, ps, message && message[0] ? message : (conflict ? L"Game Bar active" : NULL), 0);
}

static void draw_apex_drop_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const CareerSnapshot *career_state, int conflict, int owner_player, int has_owner, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state), style = bindings->box_style;
    const wchar_t *tabs[] = { L"Quick", L"Lobby", L"Cheats", L"Photo", L"Settings" };
    RECT shell = { 10, 6, r.right - 10, r.bottom - 8 };
    row_surface(dc, shell, style, style == 3 ? 16 : 10, theme->surface, theme->border);
    RECT accent_bar = { shell.left + 2, shell.top, shell.right - 2, shell.top + 3 };
    HBRUSH ab = CreateSolidBrush(theme->accent); FillRect(dc, &accent_bar, ab); DeleteObject(ab);

    lobby_brand_mark_draw(dc, shell.left + 16, shell.top + 14);
    RECT bn = { shell.left + 48, shell.top + 12, shell.left + 190, shell.top + 38 };
    text(dc, font_stat_label, L"PARSECTAGON", bn, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    int visible_tabs = 3 + UFC6_ENABLE_LOBBY + UFC6_ENABLE_PHOTO;
    int tab_w = 104;
    int total_tw = visible_tabs * tab_w + (visible_tabs - 1) * 6;
    int tab_x = (shell.left + shell.right - total_tw) / 2;
    controller_artwork_draw(dc, tab_x - 34, shell.top + 14, 28, 22, PAD_LB, ps);
    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { tab_x + slot * (tab_w + 6), shell.top + 12, tab_x + (slot + 1) * tab_w + slot * 6, shell.top + 40 };
        int act = (t == state->topbar_tab);
        if (act) row_surface(dc, tb, style, style == 3 ? 12 : 6, theme->accent, theme->focus_border);
        text(dc, font_small, tabs[t], tb, act ? RGB(255, 255, 255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }
    controller_artwork_draw(dc, tab_x + total_tw + 6, shell.top + 14, 28, 22, PAD_RB, ps);

    wchar_t tel[64];
    if (career_state && career_state->ready) swprintf(tel, 64, L"$%lu · %lu SP", (unsigned long)career_state->balance[0], (unsigned long)career_state->balance[1]);
    else if (owner_player > 0) swprintf(tel, 64, L"P%d Active", owner_player);
    else wcscpy(tel, has_owner ? L"P1 Active" : L"Ready");
    RECT tr = { shell.right - 188, shell.top + 12, shell.right - 16, shell.top + 40 };
    row_surface(dc, tr, style, style == 3 ? 12 : 6, RGB(18, 34, 26), RGB(40, 100, 65));
    text(dc, font_small, tel, tr, RGB(120, 240, 160), DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    RECT div = { shell.left + 14, shell.top + 50, shell.right - 14, shell.top + 51 };
    HBRUSH db = CreateSolidBrush(theme->border); FillRect(dc, &div, db); DeleteObject(db);

    if (state->topbar_tab == TOPBAR_CHEATS)
        draw_inline_cheats_body(dc, shell, shell.top + 58, state, bindings, theme, career_state, cheat_states, cheat_enabled, ko_state, style, 0);
    else if (state->topbar_tab == TOPBAR_SETTINGS)
        draw_inline_settings_body(dc, shell, shell.top + 58, state, bindings, theme, conflict, style, 0);
    else
        draw_modern_tab_rows_ex(dc, shell, shell.top + 60, 42, 8, 2, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    RECT foot = { shell.left + 12, shell.bottom - 38, shell.right - 12, shell.bottom - 8 };
    draw_modern_footer(dc, foot, state, theme, style, ps, message && message[0] ? message : (conflict ? L"Game Bar active" : NULL), 0);
}

static void draw_corner_flyout_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const CareerSnapshot *career_state, int conflict, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state), style = bindings->box_style;
    const wchar_t *tabs[] = { L"QUICK", L"LOBBY", L"CHEATS", L"PHOTO", L"UI" };
    RECT card = { 8, 6, r.right - 8, r.bottom - 8 };
    row_surface(dc, card, style, style == 3 ? 14 : 8, theme->surface, theme->border);
    RECT edge = { card.right - 4, card.top + 4, card.right, card.bottom - 4 };
    HBRUSH ab = CreateSolidBrush(theme->accent); FillRect(dc, &edge, ab); DeleteObject(ab);

    lobby_brand_mark_draw(dc, card.left + 14, card.top + 11);
    RECT bn = { card.left + 44, card.top + 9, card.right - 120, card.top + 35 };
    text(dc, font_stat_label, L"PARSECTAGON", bn, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    if (career_state && career_state->ready) {
        wchar_t tel[48]; swprintf(tel, 48, L"$%lu · %lu SP", (unsigned long)career_state->balance[0], (unsigned long)career_state->balance[1]);
        RECT tr = { card.right - 150, card.top + 10, card.right - 16, card.top + 34 };
        text(dc, font_small, tel, tr, RGB(120, 240, 160), DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    }

    int visible_tabs = 3 + UFC6_ENABLE_LOBBY + UFC6_ENABLE_PHOTO;
    int tx = card.left + 14, tw = (card.right - card.left - 34 - (visible_tabs - 1) * 4) / visible_tabs;
    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { tx + slot * (tw + 4), card.top + 42, tx + (slot + 1) * tw + slot * 4, card.top + 68 };
        int act = (t == state->topbar_tab);
        row_surface(dc, tb, style, 6, act ? theme->accent : RGB(18, 22, 31), act ? theme->focus_border : theme->border);
        text(dc, font_small, tabs[t], tb, act ? RGB(255, 255, 255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }

    if (state->topbar_tab == TOPBAR_CHEATS)
        draw_inline_cheats_body(dc, card, card.top + 76, state, bindings, theme, career_state, cheat_states, cheat_enabled, ko_state, style, 0);
    else if (state->topbar_tab == TOPBAR_SETTINGS)
        draw_inline_settings_body(dc, card, card.top + 76, state, bindings, theme, conflict, style, 0);
    else
        draw_modern_tab_rows_ex(dc, card, card.top + 78, 38, 6, 1, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    RECT foot = { card.left + 12, card.bottom - 38, card.right - 14, card.bottom - 8 };
    draw_modern_footer(dc, foot, state, theme, style, ps, message && message[0] ? message : (conflict ? L"Game Bar" : NULL), 1);
}

static void draw_top_bento_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const CareerSnapshot *career_state, int conflict, int owner_player, int has_owner, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state), style = bindings->box_style;
    const wchar_t *tabs[] = { L"Quick", L"Lobby", L"Cheats", L"Photo", L"Settings" };
    RECT shell = { 10, 6, r.right - 10, r.bottom - 8 };
    row_surface(dc, shell, style, style == 3 ? 18 : 12, theme->surface, theme->border);

    lobby_brand_mark_draw(dc, shell.left + 16, shell.top + 12);
    RECT bn = { shell.left + 48, shell.top + 10, shell.left + 210, shell.top + 36 };
    text(dc, font_stat_label, L"COMMAND DECK", bn, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    int visible_tabs = 3 + UFC6_ENABLE_LOBBY + UFC6_ENABLE_PHOTO;
    int tab_w = 96;
    int total_tw = visible_tabs * tab_w + (visible_tabs - 1) * 5;
    int tab_x = (shell.left + shell.right - total_tw) / 2;
    controller_artwork_draw(dc, tab_x - 32, shell.top + 12, 26, 22, PAD_LB, ps);
    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { tab_x + slot * (tab_w + 5), shell.top + 10, tab_x + (slot + 1) * tab_w + slot * 5, shell.top + 36 };
        int act = (t == state->topbar_tab);
        if (act) row_surface(dc, tb, style, style == 3 ? 12 : 6, theme->accent, theme->focus_border);
        text(dc, font_small, tabs[t], tb, act ? RGB(255, 255, 255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }
    controller_artwork_draw(dc, tab_x + total_tw + 4, shell.top + 12, 26, 22, PAD_RB, ps);

    if (state->topbar_tab == TOPBAR_CHEATS) {
        draw_inline_cheats_body(dc, shell, shell.top + 48, state, bindings, theme, career_state, cheat_states, cheat_enabled, ko_state, style, 0);
        RECT foot = { shell.left + 14, shell.bottom - 38, shell.right - 14, shell.bottom - 8 };
        draw_modern_footer(dc, foot, state, theme, style, ps, message && message[0] ? message : (conflict ? L"Game Bar active" : NULL), 0);
        return;
    }
    if (state->topbar_tab == TOPBAR_SETTINGS) {
        draw_inline_settings_body(dc, shell, shell.top + 48, state, bindings, theme, conflict, style, 0);
        RECT foot = { shell.left + 14, shell.bottom - 38, shell.right - 14, shell.bottom - 8 };
        draw_modern_footer(dc, foot, state, theme, style, ps, message && message[0] ? message : (conflict ? L"Game Bar active" : NULL), 0);
        return;
    }

    /* Left Bento Telemetry Card */
    RECT left = { shell.left + 14, shell.top + 48, shell.left + 244, shell.bottom - 48 };
    row_surface(dc, left, style, 8, RGB(14, 18, 25), theme->border);
    RECT lh = { left.left + 14, left.top + 10, left.right - 14, left.top + 30 };
    text(dc, font_stat_label, L"LIVE STATUS", lh, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    const wchar_t *st_lbls[4] = {
        cheat_enabled[LIVE_STAMINA] ? L"Stamina: Infinite" : L"Stamina: Normal",
        cheat_enabled[LIVE_HEALTH] ? L"Damage: Blocked" : L"Damage: Normal",
        (career_state && career_state->longevity_enabled) ? L"Longevity: Protected" : L"Longevity: Normal",
        owner_player > 0 ? L"Controller: P1 Ready" : (has_owner ? L"Controller: Ready" : L"Controller: Waiting")
    };
    for (int k = 0; k < 4; ++k) {
        RECT sr = { left.left + 12, left.top + 38 + k * 38, left.right - 12, left.top + 68 + k * 38 };
        int on = (k == 0 && cheat_enabled[LIVE_STAMINA]) || (k == 1 && cheat_enabled[LIVE_HEALTH]) || (k == 2 && career_state && career_state->longevity_enabled);
        row_surface(dc, sr, style, 6, on ? RGB(18, 42, 28) : RGB(20, 24, 34), on ? RGB(46, 130, 78) : theme->border);
        text(dc, font_small, st_lbls[k], sr, on ? RGB(120, 240, 160) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    if (career_state && career_state->ready) {
        wchar_t funds[64]; swprintf(funds, 64, L"$%lu · %lu SP", (unsigned long)career_state->balance[0], (unsigned long)career_state->balance[1]);
        RECT fr = { left.left + 12, left.bottom - 42, left.right - 12, left.bottom - 12 };
        row_surface(dc, fr, style, 6, RGB(22, 28, 40), theme->accent);
        text(dc, font_small, funds, fr, RGB(255, 255, 255), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    RECT right = { left.right + 12, shell.top + 48, shell.right - 14, shell.bottom - 48 };
    draw_modern_tab_rows_ex(dc, right, right.top + 4, 38, 6, 1, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    RECT foot = { shell.left + 14, shell.bottom - 40, shell.right - 14, shell.bottom - 8 };
    draw_modern_footer(dc, foot, state, theme, style, ps, message && message[0] ? message : (conflict ? L"Game Bar active" : NULL), 0);
}

static void draw_dynamic_pill_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const CareerSnapshot *career_state, int conflict, int owner_player, int has_owner, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state);
    const wchar_t *tabs[] = { L"Quick", L"Lobby", L"Cheats", L"Photo", L"Settings" };
    const wchar_t *headers[] = { L"QUICK ACTIONS & FAVORITES", L"PARSECTAGON LOBBY", L"CHEATS & CAREER LAB", L"PHOTO & CAMERA", L"OVERLAY SETTINGS" };

    /* Top-Center Dynamic Island Pill */
    int pill_w = r.right - 40;
    if (pill_w > 900) pill_w = 900;
    int pill_left = (r.right - pill_w) / 2;
    RECT pill = { pill_left, 4, pill_left + pill_w, 50 };
    row_surface(dc, pill, 3, 23, theme->surface, theme->border);

    /* Crimson live dot + Brand */
    HBRUSH dotb = CreateSolidBrush(theme->accent);
    HPEN dotp = CreatePen(PS_SOLID, 1, theme->accent);
    HGDIOBJ ob = SelectObject(dc, dotb), op = SelectObject(dc, dotp);
    Ellipse(dc, pill.left + 16, pill.top + 18, pill.left + 26, pill.top + 28);
    SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(dotb); DeleteObject(dotp);
    RECT bn = { pill.left + 32, pill.top, pill.left + 160, pill.bottom };
    text(dc, font_stat_label, L"PARSECTAGON", bn, RGB(255, 255, 255), DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    int visible_tabs = 3 + UFC6_ENABLE_LOBBY + UFC6_ENABLE_PHOTO;
    int tab_w = 94, tab_gap = 6;
    int total_tw = visible_tabs * tab_w + (visible_tabs - 1) * tab_gap;
    int tab_x = (pill.left + pill.right - total_tw) / 2;
    controller_artwork_draw(dc, tab_x - 32, pill.top + 12, 26, 22, PAD_LB, ps);
    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { tab_x + slot * (tab_w + tab_gap), pill.top + 9, tab_x + (slot + 1) * tab_w + slot * tab_gap, pill.bottom - 9 };
        int act = (t == state->topbar_tab);
        if (act) row_surface(dc, tb, 3, 14, theme->accent, theme->focus_border);
        text(dc, font_small, tabs[t], tb, act ? RGB(255, 255, 255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }
    controller_artwork_draw(dc, tab_x + total_tw + 6, pill.top + 12, 26, 22, PAD_RB, ps);

    /* Right status chip inside pill */
    wchar_t chip[32];
    if (cheat_enabled[LIVE_STAMINA]) wcscpy(chip, L"STAM ∞");
    else if (career_state && career_state->ready) swprintf(chip, 32, L"%lu SP", (unsigned long)career_state->balance[1]);
    else if (owner_player > 0) swprintf(chip, 32, L"P%d", owner_player);
    else wcscpy(chip, has_owner ? L"P1" : L"LIVE");
    RECT cr = { pill.right - 92, pill.top + 10, pill.right - 14, pill.bottom - 10 };
    row_surface(dc, cr, 3, 12, RGB(18, 42, 28), RGB(46, 130, 78));
    text(dc, font_small, chip, cr, RGB(120, 240, 160), DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    /* Expanded Rounded Glass Drawer below Pill */
    RECT drawer = { 16, 58, r.right - 16, r.bottom - 8 };
    row_surface(dc, drawer, 3, 18, theme->surface, theme->border);
    if (state->topbar_tab == TOPBAR_CHEATS) {
        draw_inline_cheats_body(dc, drawer, drawer.top + 10, state, bindings, theme, career_state, cheat_states, cheat_enabled, ko_state, 3, 1);
    } else if (state->topbar_tab == TOPBAR_SETTINGS) {
        draw_inline_settings_body(dc, drawer, drawer.top + 10, state, bindings, theme, conflict, 3, 1);
    } else if (state->topbar_tab == TOPBAR_PHOTO) {
        draw_modern_tab_rows_ex(dc, drawer, drawer.top + 10, 40, 7, 2, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    } else {
        RECT dh = { drawer.left + 18, drawer.top + 10, drawer.right - 180, drawer.top + 34 };
        text(dc, font_stat_label, headers[state->topbar_tab], dh, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        if (career_state && career_state->ready) {
            wchar_t funds[64]; swprintf(funds, 64, L"Career: $%lu · %lu SP", (unsigned long)career_state->balance[0], (unsigned long)career_state->balance[1]);
            RECT fr = { drawer.right - 260, drawer.top + 10, drawer.right - 18, drawer.top + 34 };
            text(dc, font_small, funds, fr, RGB(120, 240, 160), DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        }
        draw_modern_tab_rows_ex(dc, drawer, drawer.top + 38, 40, 7, 2, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    }
    RECT foot = { drawer.left + 14, drawer.bottom - 36, drawer.right - 14, drawer.bottom - 8 };
    draw_modern_footer(dc, foot, state, theme, 3, ps, message && message[0] ? message : (conflict ? L"Game Bar active" : NULL), 0);
}

static void draw_topbar_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const CareerSnapshot *career_state, const LobbySnapshot *lobby, const int *cheat_states, const int *cheat_enabled, int ko_state, int conflict, int owner_player, int has_owner, const wchar_t *message){
    (void)lobby;(void)cheat_states;
    if (state->layout_style == LAYOUT_APEX_DROP) { draw_apex_drop_menu(dc, r, state, bindings, theme, career_state, conflict, owner_player, has_owner, message, cheat_states, cheat_enabled, ko_state); return; }
    if (state->layout_style == LAYOUT_CORNER_FLYOUT) { draw_corner_flyout_menu(dc, r, state, bindings, theme, career_state, conflict, message, cheat_states, cheat_enabled, ko_state); return; }
    if (state->layout_style == LAYOUT_TOP_BENTO) { draw_top_bento_menu(dc, r, state, bindings, theme, career_state, conflict, owner_player, has_owner, message, cheat_states, cheat_enabled, ko_state); return; }
    if (state->layout_style == LAYOUT_DYNAMIC_PILL) { draw_dynamic_pill_menu(dc, r, state, bindings, theme, career_state, conflict, owner_player, has_owner, message, cheat_states, cheat_enabled, ko_state); return; }
    if (state->layout_style == LAYOUT_SIDEBLADE) { draw_sideblade_menu(dc, r, state, bindings, theme, conflict, owner_player, has_owner, message, cheat_states, cheat_enabled, ko_state); return; }
    if (state->layout_style == LAYOUT_BOTTOMDOCK) { draw_bottomdock_menu(dc, r, state, bindings, theme, conflict, owner_player, has_owner, message, cheat_states, cheat_enabled, ko_state); return; }
    if (state->layout_style == LAYOUT_BENTO) { draw_bento_menu(dc, r, state, bindings, theme, conflict, owner_player, has_owner, message, cheat_states, cheat_enabled, ko_state); return; }
    if (state->layout_style == LAYOUT_BROADCAST) { draw_broadcast_menu(dc, r, state, bindings, theme, conflict, message, cheat_states, cheat_enabled, ko_state); return; }
    if (state->layout_style == LAYOUT_OCTAGON) { draw_octagon_menu(dc, r, state, bindings, theme, conflict, message, cheat_states, cheat_enabled, ko_state); return; }
    int is_island = state->layout_style == LAYOUT_ISLAND;
    int ps = menu_display_icons(state);
    int style = bindings->box_style;
    COLORREF bg_color = bindings->backdrop_style == BACKDROP_OPAQUE ? theme->background : RGB(8, 10, 14);
    HBRUSH bg = CreateSolidBrush(bg_color);
    FillRect(dc, &r, bg);
    DeleteObject(bg);

    int bar_width = is_island ? 740 : 960;
    int bar_left = (r.right - bar_width) / 2;
    int bar_right = bar_left + bar_width;
    RECT bar = { bar_left, 12, bar_right, 62 };
    row_surface(dc, bar, style, style == 3 ? 25 : 8, theme->surface, theme->border);

    lobby_brand_mark_draw(dc, bar.left + 14, bar.top + 13);
    RECT brand_name = { bar.left + 44, bar.top + 7, bar.left + 190, bar.bottom - 7 };
    text(dc, font_stat_label, L"PARSECTAGON", brand_name, theme->accent, DT_LEFT | DT_TOP | DT_SINGLELINE);
    RECT brand_sub = { bar.left + 44, bar.top + 20, bar.left + 190, bar.bottom - 6 };
    text(dc, font_small, OVERLAY_BRAND_SUB, brand_sub, theme->text, DT_LEFT | DT_TOP | DT_SINGLELINE);

    int visible_tabs = 3 + UFC6_ENABLE_LOBBY + UFC6_ENABLE_PHOTO;
    const wchar_t *tab_names[] = { L"Quick ▾", L"Lobby ▾", L"Cheats ▾", L"Photo ▾", L"Settings ▾" };
    int tab_start_x = bar.left + (is_island ? 202 : 210);
    int tab_w = is_island ? 80 : 98;
    controller_artwork_draw(dc, tab_start_x - 36, bar.top + 13, 30, 24, PAD_LB, ps);

    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tab_box = { tab_start_x + slot * (tab_w + 4), bar.top + 11, tab_start_x + (slot + 1) * tab_w + slot * 4, bar.bottom - 11 };
        int active = (t == state->topbar_tab);
        if (active) {
            row_surface(dc, tab_box, style, style == 3 ? 14 : 5, theme->accent, theme->focus_border);
            text(dc, font_small, tab_names[t], tab_box, RGB(255, 255, 255), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        } else {
            text(dc, font_small, tab_names[t], tab_box, theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        ++slot;
    }

    int rb_x = tab_start_x + visible_tabs * (tab_w + 4) + 6;
    controller_artwork_draw(dc, rb_x, bar.top + 13, 30, 24, PAD_RB, ps);

    wchar_t owner_label[64];
    if (owner_player > 0) swprintf(owner_label, 64, L"P%d 🎮", owner_player);
    else wcscpy(owner_label, has_owner ? L"P1 🎮" : L"Waiting 🎮");
    if (!is_island) {
        RECT owner_box = { bar.right - 180, bar.top + 12, bar.right - 90, bar.bottom - 12 };
        row_surface(dc, owner_box, style, style == 3 ? 12 : 5, RGB(18, 42, 28), RGB(40, 110, 60));
        text(dc, font_small, owner_label, owner_box, RGB(120, 240, 160), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    int flyout_w = is_island ? 600 : 680;
    int flyout_left = (r.right - flyout_w) / 2;
    int flyout_right = flyout_left + flyout_w;
    int item_count = topbar_tab_rows_for(state);
    int item_h = item_count > 8 ? 28 : (item_count > 6 ? 34 : 42);
    int row_gap = item_count > 8 ? 4 : (item_count > 6 ? 5 : 8);
    if(state->topbar_tab==TOPBAR_PHOTO&&item_h<40)item_h=40;
    int header_h = 40;
    int flyout_h = header_h + item_count * (item_h + row_gap) + 14 + (state->topbar_tab==TOPBAR_PHOTO?40:0);
    RECT flyout = { flyout_left, 74, flyout_right, 74 + flyout_h };
    row_surface(dc, flyout, style, style == 3 ? 20 : 10, theme->surface, theme->border);

    const wchar_t *flyout_headers[] = {
        L"QUICK ACTIONS & FAVORITES",
        L"PARSECTAGON ONLINE MATCHMAKING",
        L"LIVE CHEATS & SPARRING LAB",
        L"PHOTO MODE & CAMERA CONTROLS",
        L"OVERLAY APPEARANCE & SYSTEM"
    };
    RECT header_text = { flyout.left + 24, flyout.top + 10, flyout.right - 24, flyout.top + 34 };
    text(dc, font_stat_label, flyout_headers[state->topbar_tab], header_text, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT header_hint = { flyout.left + 24, flyout.top + 10, flyout.right - 24, flyout.top + 34 };
    text(dc, font_small, conflict ? L"Game Bar active" : L"D-Pad / Stick Navigate", header_hint, conflict ? RGB(255, 196, 94) : theme->muted, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    int start_y = flyout.top + header_h;
    if(state->topbar_tab==TOPBAR_PHOTO){
        static const wchar_t *const tabs[]={L"Photo Mode",L"FPV Camera"};
        RECT subbar={flyout.left+14,start_y,flyout.right-14,start_y+30};
        draw_inline_subtabs(dc,subbar,tabs,2,state->photo_subtab==1,style,style==3,theme,ps);
        start_y+=40;
    }
    for (int i = 0; i < item_count; ++i) {
        int y = start_y + i * (item_h + row_gap);
        RECT row_rect = { flyout.left + 16, y, flyout.right - 16, y + item_h };
        int focused = (i == state->selection);
        COLORREF fill = focused ? theme->focus : RGB(14, 18, 25);
        COLORREF stroke = focused ? theme->focus_border : theme->border;
        row_surface(dc, row_rect, style, style == 3 ? 14 : 6, fill, stroke);

        RECT label_rect = { row_rect.left + 18, row_rect.top, row_rect.right - 180, row_rect.bottom };
        RECT control_rect = { row_rect.right - 170, row_rect.top + 6, row_rect.right - 14, row_rect.bottom - 6 };

        if (state->topbar_tab == TOPBAR_QUICK) {
            if (i < 5) {
                const wchar_t *act_items[] = { L"Resume game", L"Take screenshot", L"Restart game...", L"Quit game...", L"Post-fight report..." };
                text(dc, font_main, act_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                if (i == 0) value_chip(dc, control_rect, L"Back to Octagon", focused, 0);
                else if (i == 1) value_chip(dc, control_rect, L"Save PNG", focused, 0);
                else if (i == 2) value_chip(dc, control_rect, L"Confirm", focused, 0);
                else if (i == 3) value_chip(dc, control_rect, L"Confirm", focused, 0);
                else if (i == 4) value_chip(dc, control_rect, L"View", focused, 0);
            } else {
                draw_favorite_tab_row(dc, label_rect, control_rect, i - 5, focused, state, theme, cheat_states, cheat_enabled, ko_state);
            }
        } else if (state->topbar_tab == TOPBAR_LOBBY) {
            const wchar_t *lob_items[] = { L"Parsectagon Lobby Home", L"Browse fight rooms", L"Parsec Stream Quality Presets", L"Host a fight room" };
            text(dc, font_main, lob_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            if (i == 0) value_chip(dc, control_rect, L"Lobby Home", focused, 0);
            else if (i == 1) value_chip(dc, control_rect, L"Browse Rooms", focused, 0);
            else if (i == 2) value_chip(dc, control_rect, L"Presets", focused, 0);
            else if (i == 3) value_chip(dc, control_rect, L"Host Fight", focused, 0);
        } else if (state->topbar_tab == TOPBAR_CHEATS) {
            const wchar_t *cht_items[] = { L"Player 1 Infinite Stamina", L"Player 1 No Damage", L"Next Hit KO (25s)", L"Career & Fighter Cheats...", L"Savegame backups..." };
            text(dc, font_main, cht_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            if (i == 0 || i == 1) {
                int which = i == 0 ? LIVE_STAMINA : LIVE_HEALTH;
                if (cheat_states[which] == LIVE_LAUNCHER) value_chip(dc, control_rect, L"PORTHEON", focused, 0);
                else if (cheat_states[which] == LIVE_GAME) value_chip(dc, control_rect, L"Game setting", focused, 0);
                else if (cheat_states[which] == LIVE_WAIT && cheat_enabled[which]) value_chip(dc, control_rect, L"Pending", focused, 0);
                else toggle_switch(dc, control_rect, cheat_enabled[which], focused);
            }
            else if (i == 2) toggle_switch(dc, control_rect, ko_state == 1, focused);
            else if (i == 3 || i == 4) value_chip(dc, control_rect, L"Open", focused, 0);
        } else if (state->topbar_tab == TOPBAR_PHOTO) {
            int photo_item=topbar_photo_item(state,i);
            const wchar_t *pht_items[] = { L"📷  Enter Freecam Photo Mode", L"❄  Freeze Fight Action", L"🎨  Visual Effects & Filters...", L"🏷  Custom Watermark & Brand...", L"👁  FPV / POV Camera (Beta)", L"⚡  FPV Auto-Trigger", L"👤  FPV Hide Player Head", L"↕  FPV Pitch Angle", L"📏  FPV Eye Height", L"↔  FPV Forward / Back", L"🔭  FPV Field of View", L"🤼  FPV Grapple Auto-Exit", L"🖼  Photo HUD Style", L"🖥  FPV HUD Position", L"💎  HUD Glass Opacity", L"🎥  FPV Head Feel", L"🏟  FPV Show Cage" };
            static const wchar_t *fpv_names[] = { L"Off", L"Fighter 1", L"Fighter 2", L"Ref-Cam", L"Ringside" };
            static const wchar_t *auto_names[] = { L"Off (Manual)", L"Replays Only", L"Live Fight", L"Fight + Replays" };
            static const wchar_t *photo_hud_names[] = { L"Glass Right", L"Glass Bottom-R", L"Glass Left", L"Bottom Pill", L"Classic" };
            static const wchar_t *fpv_hud_names[] = { L"Right", L"Bottom Right", L"Left", L"Bottom Left" };
            static const wchar_t *feel_names[] = { L"Gimbal", L"Natural", L"Helmet Cam" };
            wchar_t tune_buf[32];
            int fov_v = (state->fpv_fov_deg >= 60 && state->fpv_fov_deg <= 110) ? state->fpv_fov_deg : 90;
            int grp_v = (state->fpv_grapple_cm < 0) ? 0 : (state->fpv_grapple_cm == 0 ? 65 : state->fpv_grapple_cm);
            text(dc, font_main, pht_items[photo_item], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            if (photo_item == 0) toggle_switch(dc, control_rect, state->photo_active, focused);
            else if (photo_item == 1) toggle_switch(dc, control_rect, state->photo_frozen, focused);
            else if (photo_item == 2) value_chip(dc, control_rect, L"10 FX Sliders", focused, 0);
            else if (photo_item == 3) value_chip(dc, control_rect, L"PORTHEON ID", focused, 0);
            else if (photo_item == 4) value_chip(dc, control_rect, fpv_names[(state->fpv_mode >= 0 && state->fpv_mode < 5) ? state->fpv_mode : 0], focused, 1);
            else if (photo_item == 5) value_chip(dc, control_rect, auto_names[state->fpv_auto_trigger & 3], focused, 1);
            else if (photo_item == 6) toggle_switch(dc, control_rect, state->fpv_hide_head != 0, focused);
            else if (photo_item == 7) { swprintf(tune_buf, 32, L"%+d\x00B0", state->fpv_pitch_deg); value_chip(dc, control_rect, tune_buf, focused, 1); }
            else if (photo_item == 8) { swprintf(tune_buf, 32, L"%+.2f m", state->fpv_height_offset_cm * 0.01f); value_chip(dc, control_rect, tune_buf, focused, 1); }
            else if (photo_item == 9) { swprintf(tune_buf, 32, L"%+.2f m", 0.24f + state->fpv_fwd_offset_cm * 0.01f); value_chip(dc, control_rect, tune_buf, focused, 1); }
            else if (photo_item == 10) { swprintf(tune_buf, 32, L"%d\x00B0", fov_v); value_chip(dc, control_rect, tune_buf, focused, 1); }
            else if (photo_item == 11) { if (grp_v == 0) value_chip(dc, control_rect, L"Off", focused, 1); else { swprintf(tune_buf, 32, L"%.2f m", grp_v * 0.01f); value_chip(dc, control_rect, tune_buf, focused, 1); } }
            else if (photo_item == 12) value_chip(dc, control_rect, photo_hud_names[(state->photo_hud_style >= 0 && state->photo_hud_style < 5) ? state->photo_hud_style : 0], focused, 1);
            else if (photo_item == 13) value_chip(dc, control_rect, fpv_hud_names[(state->fpv_hud_style >= 0 && state->fpv_hud_style < 4) ? state->fpv_hud_style : 0], focused, 1);
            else if (photo_item == 15) value_chip(dc, control_rect, feel_names[(state->fpv_head_feel >= 0 && state->fpv_head_feel < 3) ? state->fpv_head_feel : 0], focused, 1);
            else if (photo_item == 16) toggle_switch(dc, control_rect, state->fpv_show_cage != 0, focused);
            else if (photo_item == 14) { swprintf(tune_buf, 32, L"%d%%", menu_hud_opacity(state)); value_chip(dc, control_rect, tune_buf, focused, 1); }
        } else if (state->topbar_tab == TOPBAR_SETTINGS) {
            const wchar_t *sett_items[] = { L"Layout", L"Appearance & theme...", L"Controls & keybinds...", L"All settings..." };
            text(dc, font_main, sett_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            if (i == 0) value_chip(dc, control_rect, layout_style_names[state->layout_style], focused, 1);
            else if (i == 1) value_chip(dc, control_rect, theme_choices[bindings->theme_choice], focused, 0);
            else if (i == 2) value_chip(dc, control_rect, L"Keybinds", focused, 0);
            else if (i == 3) value_chip(dc, control_rect, L"Open", focused, 0);
        }
    }

    int foot_y = flyout.bottom + 10;
    RECT footer = { flyout_left, foot_y, flyout_right, foot_y + 36 };
    row_surface(dc, footer, style, style == 3 ? 18 : 6, theme->surface, theme->border);

    controller_artwork_draw(dc, footer.left + 16, footer.top + 7, 22, 22, 0, ps);
    RECT nav_r = { footer.left + 44, footer.top, footer.left + 114, footer.bottom };
    text(dc, font_small, L"Navigate", nav_r, theme->muted, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    controller_artwork_draw(dc, footer.left + 124, footer.top + 7, 22, 22, PAD_A, ps);
    RECT a_r = { footer.left + 151, footer.top, footer.left + 214, footer.bottom };
    text(dc, font_small, L"Confirm", a_r, theme->muted, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    controller_artwork_draw(dc, footer.left + 224, footer.top + 7, 22, 22, PAD_B, ps);
    RECT b_r = { footer.left + 251, footer.top, footer.left + 306, footer.bottom };
    text(dc, font_small, L"Close", b_r, theme->muted, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    controller_artwork_draw(dc, footer.left + 318, footer.top + 9, 22, 18, PAD_LB, ps);
    controller_artwork_draw(dc, footer.left + 345, footer.top + 9, 22, 18, PAD_RB, ps);
    RECT tab_hint_r = { footer.left + 373, footer.top, footer.left + 418, footer.bottom };
    text(dc, font_small, L"Tabs", tab_hint_r, theme->muted, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    if (!is_island || (message && message[0])) {
        RECT preset_hint = { footer.left + 450, footer.top, footer.right - 16, footer.bottom };
        wchar_t status_buf[128];
        if (message && message[0]) lstrcpynW(status_buf, message, 128);
        else swprintf(status_buf, 128, L"Preset: %ls", master_preset_names[state->master_preset]);
        text(dc, font_small, status_buf, preset_hint, theme->accent, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
}

static void draw_fight_report_page(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const FightReportSummary *rep, int conflict, const wchar_t *message) {
    int ps = menu_display_icons(state), style = bindings->box_style;
    RECT panel = { 24, 16, r.right - 24, r.bottom - 16 };
    row_surface(dc, panel, style, style == 3 ? 22 : 12, theme->surface, theme->border);

    RECT eyebrow = { 50, 28, r.right - 260, 54 }, heading = { 50, 50, r.right - 260, 98 };
    text(dc, font_stat_label, L"PARSECTAGON OVERLAY  /  POST-FIGHT REPORT", eyebrow, theme->accent, DT_LEFT | DT_SINGLELINE);
    text(dc, font_title, L"Latest fight report", heading, theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    const wchar_t *state_label = L"Saved locally";
    COLORREF state_fill = RGB(24, 30, 42), state_border = theme->border, state_fg = theme->muted;
    if (!rep->available) { state_label = L"No report"; }
    else if (rep->upload_state == REPORT_UPLOAD_SUBMITTED) { state_label = L"Submitted"; state_fill = RGB(18, 46, 30); state_border = RGB(45, 130, 75); state_fg = RGB(120, 240, 160); }
    else if (rep->upload_state == REPORT_UPLOAD_WAITING) { state_label = L"Waiting to upload"; state_fill = RGB(20, 36, 62); state_border = RGB(60, 120, 210); state_fg = RGB(140, 195, 255); }
    else if (rep->upload_state == REPORT_UPLOAD_NEEDS_REVIEW) { state_label = L"Needs review"; state_fill = RGB(56, 26, 26); state_border = RGB(185, 70, 70); state_fg = RGB(255, 145, 145); }
    RECT badge = { r.right - 242, 46, r.right - 48, 82 };
    row_surface(dc, badge, style, style == 3 ? 14 : 6, state_fill, state_border);
    text(dc, font_small, state_label, badge, state_fg, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    const wchar_t *meta_titles[] = { L"WINNER", L"METHOD", L"ROUND", L"CAPTURED" };
    wchar_t round_buf[48], meta_vals[4][64];
    lstrcpynW(meta_vals[0], rep->available ? rep->winner : L"None", 64);
    lstrcpynW(meta_vals[1], rep->available ? rep->method : L"—", 64);
    if (rep->available && rep->round > 0) swprintf(round_buf, 48, L"R%d (%d:%02d)", rep->round, rep->clock_seconds / 60, rep->clock_seconds % 60);
    else wcscpy(round_buf, L"—");
    lstrcpynW(meta_vals[2], round_buf, 64);
    lstrcpynW(meta_vals[3], rep->available ? rep->capture_time : L"—", 64);

    int card_w = (r.right - 96 - 24) / 4;
    for (int c = 0; c < 4; ++c) {
        int x0 = 48 + c * (card_w + 8);
        RECT box = { x0, 102, x0 + card_w, 164 };
        row_surface(dc, box, style, style == 3 ? 12 : 6, RGB(15, 20, 28), theme->border);
        RECT t = { box.left + 12, box.top + 6, box.right - 12, box.top + 30 };
        RECT v = { box.left + 12, box.top + 30, box.right - 12, box.bottom - 6 };
        text(dc, font_small, meta_titles[c], t, theme->muted, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        text(dc, font_small, meta_vals[c], v, theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    RECT stats_box = { 48, 174, r.right - 48, 320 };
    row_surface(dc, stats_box, style, style == 3 ? 14 : 8, RGB(15, 20, 28), theme->border);
    RECT stats_hdr = { stats_box.left + 16, stats_box.top + 8, stats_box.right - 16, stats_box.top + 34 };
    if (!rep->available) {
        text(dc, font_stat_label, L"FIGHT STATS", stats_hdr, theme->accent, DT_LEFT | DT_SINGLELINE);
        RECT empty = { stats_box.left + 16, stats_box.top + 42, stats_box.right - 16, stats_box.bottom - 14 };
        text(dc, font_main, L"Finish a fight or choose Capture fight report now to record results.", empty, theme->muted, DT_LEFT | DT_WORDBREAK);
    } else if (rep->has_stats) {
        text(dc, font_stat_label, L"AVAILABLE FIGHT STATS  (RED  vs  BLUE)", stats_hdr, theme->accent, DT_LEFT | DT_SINGLELINE);
        wchar_t lines[3][128];
        swprintf(lines[0], 128, L"Knockdowns: %d vs %d   |   Stuns: %d vs %d", rep->red_kd, rep->blue_kd, rep->red_stuns, rep->blue_stuns);
        swprintf(lines[1], 128, L"Sig. Strikes: %d/%d vs %d/%d   |   Total: %d/%d vs %d/%d", rep->red_sig_l, rep->red_sig_a, rep->blue_sig_l, rep->blue_sig_a, rep->red_tot_l, rep->red_tot_a, rep->blue_tot_l, rep->blue_tot_a);
        swprintf(lines[2], 128, L"Takedowns: %d/%d vs %d/%d   |   Control: %ds vs %ds", rep->red_td_l, rep->red_td_a, rep->blue_td_l, rep->blue_td_a, rep->red_ctrl, rep->blue_ctrl);
        for (int s = 0; s < 3; ++s) {
            RECT lr = { stats_box.left + 16, stats_box.top + 38 + s * 32, stats_box.right - 16, stats_box.top + 68 + s * 32 };
            text(dc, font_small, lines[s], lr, theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }
    } else {
        text(dc, font_stat_label, L"RESULT SUMMARY", stats_hdr, theme->accent, DT_LEFT | DT_SINGLELINE);
        RECT note = { stats_box.left + 16, stats_box.top + 38, stats_box.right - 16, stats_box.top + 76 };
        text(dc, font_small, rep->upload_error[0] ? rep->upload_error : L"Result saved. Full fight statistics were not captured for this report.", note, rep->upload_state == REPORT_UPLOAD_NEEDS_REVIEW ? RGB(255, 165, 120) : theme->muted, DT_LEFT | DT_VCENTER | DT_WORDBREAK);
    }

    const wchar_t *retry_label = rep->upload_state == REPORT_UPLOAD_NEEDS_REVIEW ? L"Retry failed upload" : rep->upload_state == REPORT_UPLOAD_SUBMITTED ? L"Re-upload report" : L"Upload report";
    const wchar_t *actions[] = { retry_label, L"Capture fight report now", L"Refresh status", L"Back" };
    const wchar_t *chips[] = { rep->upload_state == REPORT_UPLOAD_NEEDS_REVIEW ? L"Retry" : L"Send", L"Capture", L"Reload", L"Return" };
    for (int i = 0; i < 4; ++i) {
        int top = 332 + i * 50, focused = (i == state->selection);
        RECT row = { 48, top, r.right - 48, top + 42 };
        row_surface(dc, row, style, style == 3 ? 18 : 7, focused ? theme->focus : RGB(15, 20, 28), focused ? theme->focus_border : theme->border);
        if (focused) { RECT marker = { row.left + 1, top + 7, row.left + 4, top + 35 }; HBRUSH b = CreateSolidBrush(theme->accent); FillRect(dc, &marker, b); DeleteObject(b); }
        RECT lb = { row.left + 18, top + 2, row.right - 180, top + 40 }, cb = { row.right - 166, top + 6, row.right - 14, top + 36 };
        text(dc, font_main, actions[i], lb, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        value_chip(dc, cb, chips[i], focused, 0);
    }

    RECT foot = { 48, r.bottom - 58, r.right - 48, r.bottom - 24 };
    draw_modern_footer(dc, foot, state, theme, style, ps, (message && message[0]) ? message : (rep->upload_error[0] ? rep->upload_error : (conflict ? L"Game Bar active" : L"")), 1);
}

static void draw_menu(HDC dc, RECT r) {
    EnterCriticalSection(&lock);paint_theme=current_theme;OverlayPreferences bindings=preferences;frame_font_index=(preferences.font_size-16)/2;LeaveCriticalSection(&lock);
    HBRUSH bg = CreateSolidBrush(paint_theme.background);
    FillRect(dc, &r, bg); DeleteObject(bg);
    SetBkMode(dc, TRANSPARENT);
    CareerSnapshot career_state;MenuState state;FightReportSummary report_snapshot;int save_failed,conflict,owner_player=0,has_owner=0;int ko_state;int cheat_states[LIVE_COUNT],cheat_enabled[LIVE_COUNT];wchar_t message[120],filename[128];
    EnterCriticalSection(&lock);
    ko_state=ko_status;memcpy(cheat_states,live_status,sizeof(cheat_states));memcpy(cheat_enabled,live_enabled,sizeof(cheat_enabled));
    career_state=career;state=menu;report_snapshot=latest_report;LobbySnapshot lobby=lobby_display;int lobby_total=lobby_view.room_count;save_failed=settings_save_failed;conflict=gamebar_conflict;
    lstrcpynW(filename,last_screenshot_name,128);
    if(raw_navigation&&raw_owner>=0){has_owner=1;owner_player=raw_owner+1;}
    else if(menu_device>=0&&devices[menu_device].used){has_owner=1;owner_player=native_player(&devices[menu_device]);}
    lstrcpynW(message,(!screenshot_capturing()&&GetTickCount64()<status_until)?status_text:L"",120);
    if(state.page==PAGE_LOBBY&&!message[0]&&fight_report_last_status[0])
        lstrcpynW(message,fight_report_last_status,120);
    LeaveCriticalSection(&lock);
    if(state.page==PAGE_FIGHT_REPORT){draw_fight_report_page(dc,r,&state,&bindings,&paint_theme,&report_snapshot,conflict,message);return;}
    if(state.page==PAGE_LOBBY_HOME){draw_lobby_home(dc,r,&state,&lobby);return;}
    if(state.page==PAGE_STREAM_PRESETS){draw_stream_presets(dc,r,&state);return;}
    if(state.page==PAGE_HOST_FIGHT){draw_host_fight(dc,r,&state,&lobby);return;}
    if(state.page==PAGE_LOBBY){draw_lobby_dashboard(dc,r,&state,&lobby,lobby_total,message,conflict);return;}
    if(state.page==PAGE_MAIN&&state.layout_style!=LAYOUT_CLASSIC){draw_topbar_menu(dc,r,&state,&bindings,&paint_theme,&career_state,&lobby,cheat_states,cheat_enabled,ko_state,conflict,owner_player,has_owner,message);return;}
    int extra=(int)menu_canvas_height(&state)-(int)MENU_BASE_HEIGHT;
    int selection=state.selection,ps=menu_display_icons(&state);wchar_t icon_reason[512];int icon_state;
#ifdef QUIT_MENU_TEST
    if(test_mode){icon_state=test_game_icons;wcscpy(icon_reason,L"Test game icons; no game files are changed.");}else
#endif
    icon_state=game_icons_status(icon_reason,512);
    wchar_t startup_reason[512];int startup_state;
#ifdef QUIT_MENU_TEST
    if(test_mode){startup_state=GAME_ICONS_PS;lstrcpyW(startup_reason,L"Test startup page; no game assets changed.");}else
#endif
    startup_state=startup_assets_status(startup_reason,512);
    RECT title = {36, 10, r.right - 36, 57};
    int own_header=menu_modern_settings_page(&state); /* These pages draw their own title below. */
    if(!own_header)text(dc,font_title,state.page==PAGE_LOBBY_ACCOUNT?L"Parsectagon account":state.page==PAGE_LOBBY?L"Parsectagon":state.page==PAGE_AVATAR_REPAIR?L"Fix career avatar":state.page==PAGE_AVATAR_ALWAYS?L"Image readback always on":state.page==PAGE_WELCOME?OVERLAY_APP_TITLE:state.page==PAGE_STARTUP?L"Startup screens":state.page==PAGE_STARTUP_CONFIRM?(state.startup_patch_enable?L"Enable startup bypass?":L"Restore startup screens?"):state.page==PAGE_PERFORMANCE?L"Performance":state.page==PAGE_PERFORMANCE_RESTART?L"Save and restart?":state.page==PAGE_PERFORMANCE_DISCARD?L"Discard edits?":state.page==PAGE_PHOTO_EFFECTS?L"Filters & effects":state.page==PAGE_PHOTO_WATERMARK?L"Photo watermark":state.page==PAGE_PHOTO?L"Photo Mode":state.page==PAGE_PHOTO_CONTROLS?L"Photo controls":state.page==PAGE_KEYBINDS?L"Keybinds":state.page==PAGE_BINDING?binding_names[state.binding_action]:state.page==PAGE_THEME?L"Theme":state.page==PAGE_QUIT?L"Quit game?":state.page==PAGE_BACKUPS?L"Savegame backups":state.page==PAGE_GAME_ICONS?L"Game input icons":state.page==PAGE_GAME_ICONS_CONFIRM?(state.game_icons_style==0?L"Apply Xbox icons?":state.game_icons_style==1?L"Apply keyboard icons?":L"Restore PS icons?"):state.page==PAGE_CAREER_ADD?(state.career_kind==CAREER_MOVES?L"Max all learned moves?":state.career_kind==CAREER_GRADES?L"Set all grades to A?":state.career_kind==CAREER_DAYS?L"Refill training days?":state.career_kind==CAREER_FITNESS?L"Restore fitness?":state.career_kind==0?L"Add money?":L"Add skill points?"):state.page==PAGE_CHEATS?L"Cheats":state.page==PAGE_SETTINGS_HOME?L"Settings":state.page==PAGE_APPEARANCE?L"Appearance":state.page==PAGE_CONTROLS?L"Controls":state.page==PAGE_GAME_SETTINGS?L"Game & launcher":state.page==PAGE_EXPERIMENTAL?L"Experimental":state.page==PAGE_TOOLS?L"Files & support":state.page==PAGE_SETTINGS?L"Settings":state.page==PAGE_SCREENSHOT?L"Screenshot saved":state.page==PAGE_RESET?L"Reset settings?":state.page==PAGE_RESTART?L"Restart game?":menu_power_page(&state)?(state.shutdown_countdown?(state.page==PAGE_REBOOT?L"Restarting PC":L"Shutting down PC"):(state.page==PAGE_REBOOT?L"Restart PC?":L"Shut down PC?")):OVERLAY_GAME_NAME,title,RGB(246,247,250),DT_LEFT|DT_SINGLELINE);
    wchar_t owner_label[64];
    if(owner_player>0)swprintf(owner_label,64,L"Player %d",owner_player);
    else wcscpy(owner_label,has_owner?L"Controller":state.first_player_only?L"Waiting for Player 1":L"Waiting for controller");
    RECT owner_rect={330,25,r.right-36,48};if(state.page==PAGE_MAIN||state.page==PAGE_CHEATS||state.page==PAGE_SETTINGS_HOME)text(dc,font_small,owner_label,owner_rect,paint_theme.muted,DT_RIGHT|DT_SINGLELINE);
    RECT sub = {38, 57, r.right - 36, 84};
    wchar_t lobby_detail[128]=L"Browse open rooms, then sign in and request to join in your browser.";
    if(!own_header)text(dc,font_small,conflict?L"Game Bar is using your controller.":state.page==PAGE_LOBBY_ACCOUNT?L"Link in your browser. Only fight reports can be uploaded.":state.page==PAGE_LOBBY?lobby_detail:state.page==PAGE_AVATAR_REPAIR?L"Rebuild a striped Saved Careers portrait.":state.page==PAGE_AVATAR_ALWAYS?L"Experimental: may affect performance. Restart required.":state.page==PAGE_WELCOME?L"Welcome. Review your settings and compatibility.":state.page==PAGE_STARTUP?L"Skip title input and known offline network warnings.":state.page==PAGE_STARTUP_CONFIRM?L"Save progress first. The game will close and relaunch.":state.page==PAGE_PERFORMANCE?L"PORTHEON settings. Restart the game to apply.":state.page==PAGE_PERFORMANCE_RESTART?L"Save these settings and relaunch through PORTHEON.":state.page==PAGE_PERFORMANCE_DISCARD?L"Your performance edits have not been saved.":state.page==PAGE_PHOTO_EFFECTS?L"Live preview in Photo Mode. Left/right adjusts.":state.page==PAGE_PHOTO_WATERMARK?L"Uses your PORTHEON player name. Saved in photos.":state.page==PAGE_PHOTO?L"Free camera, zoom and freeze during a fight.":state.page==PAGE_PHOTO_CONTROLS?L"Close the overlay to control the camera. Esc exits.":state.page==PAGE_KEYBINDS?L"Assign keyboard keys and controller combinations.":state.page==PAGE_BINDING?L"Choose an input to record or clear.":state.page==PAGE_THEME?L"From config follows the launcher theme file.":state.page==PAGE_QUIT?L"Close " OVERLAY_GAME_NAME L" normally through your launcher.":state.page==PAGE_BACKUPS?L"Save in " OVERLAY_GAME_NAME L" first; wait for autosave to finish.":state.page==PAGE_GAME_ICONS?L"Choose game prompts; edit keyboard and controller mappings.":state.page==PAGE_GAME_ICONS_CONFIRM?L"Your game will close and restart through your launcher.":state.page==PAGE_CAREER_ADD?L"Career changes are included in normal game saves.":state.page==PAGE_CHEATS?L"Stamina and health apply to Player 1.":state.page==PAGE_SCREENSHOT?(state.screenshot_overlay?L"Game and overlay saved together.":L"Clean game frame saved. The overlay is excluded."):state.page==PAGE_RESET?L"Restore overlay and launcher defaults?":state.page==PAGE_SETTINGS_HOME?L"Choose a category.":state.page==PAGE_APPEARANCE?L"Theme, size and menu style.":state.page==PAGE_CONTROLS?L"Shortcuts and controller access.":state.page==PAGE_GAME_SETTINGS?L"Launcher, startup screens and game controller icons.":state.page==PAGE_EXPERIMENTAL?L"Experimental game controls and image readback.":state.page==PAGE_TOOLS?L"Screenshots, updates, support and reset.":state.page==PAGE_SETTINGS?L"Customize your overlay":state.page==PAGE_RESTART?L"Close this session and use the saved launcher settings.":menu_power_page(&state)?(state.shutdown_countdown?L"You can still cancel before the countdown ends.":(state.page==PAGE_REBOOT?(menu_auto_launch(&state)?L"Game auto-launch: On. Change in Settings.":L"Game auto-launch: Off. Change in Settings."):L"Close the game and turn off this PC.")):L"What would you like to do?",sub,conflict?RGB(255,196,94):paint_theme.muted,DT_LEFT);
    const wchar_t *welcome_labels[]={L"Continue to overlay"};
    const wchar_t *avatar_repair_labels[]={state.avatar_mode==1?L"Finish repair and restart":state.avatar_mode==2?L"Already enabled":L"Start repair and restart",L"Back"};
    const wchar_t *avatar_always_labels[]={L"Cancel",state.avatar_mode==2?L"Turn Off and restart":L"Turn On and restart"};
    const wchar_t *lobby_account_labels[]={L"Link or change account",L"Unlink this PC",L"Back"};
    const wchar_t *main_labels[]={L"Resume",L"Take screenshot",L"Restart game",L"Cheats",L"Photo Mode",L"Parsectagon",L"Settings",L"Quit game",L"Restart PC",L"Shut down PC"};
    const wchar_t *setting_labels[]={L"Overlay button icons",L"Opening shortcut",L"UI scale",L"Launch " OVERLAY_GAME_NAME L" after PC restart",L"Xbox / Guide button",L"Windows Game Bar shortcut",L"Launcher setup...",L"Controller access",L"Screenshots folder",L"Reset overlay settings...",L"Patch in-game controller icons...",L"Check for updates...",L"Export support report...",L"Keybinds...",L"Theme...",L"Back",L"Font size",L"Box style",L"Window size",L"Visual auto-confirm fallback",L"Skip intros",L"Suppress online notices",L"Include overlay in screenshots",L"Skip title & network warnings...",L"Mute when unfocused",L"Replay after decisions",L"Experimental...",L"Instant Replay in fights",L"Fix career avatar...",L"Image readback always on",L"Master preset",L"Menu layout",L"Backdrop style",L"Replace Online tab with Parsectagon",L"Open Favorites tab first",L"Parsectagon website...",L"Discord community...",L"GitHub repository...",L"Unlock DLC & vanity items",L"UI style",L"Background",L"Background opacity",L"Background preset",L"Auto-detect input icons",L"Assist prompt speed",L"Blood & Gore level",L"No doctor stoppages",L"Hide game HUD",L"Fight speed",L"Ref stoppage",L"Fight ruleset",L"AI fight style",L"Camera FOV",L"Hide referee",L"Assist timing test preset",L"Custom assist speed",L"Assist event duration cap",L"Remove gloves (new fights)"};
    const wchar_t *photo_labels[]={state.photo_active?L"Continue camera":L"Enter Photo Mode",L"Freeze action",L"Hide HUD",L"Keep cage visible",L"Show controls panel",L"Reset camera",L"Take screenshot",L"Exit Photo Mode",L"Controls...",L"Filters & effects...",L"Watermark...",L"Camera speed",L"Back"};
    const wchar_t *effect_labels[]={L"Filter",L"Filter strength",L"Exposure",L"Contrast",L"Saturation",L"Warmth",L"Vignette",L"Film grain",L"Cinematic bars",L"Reset effects",L"Back"};
    const wchar_t *mark_labels[]={L"Show watermark",L"Player name",L"Corner",L"Opacity",L"Size",L"Style",L"Font",L"Text color",L"Back"};
    const wchar_t *photo_control_labels[]={L"Move: left stick / I J K L",L"Look: right stick / arrow keys",L"Height: bumpers / U O",L"Zoom: triggers / Page Up, Down",L"Freeze: confirm button / P",L"Screenshot: left face button",L"Reset: top face button / Home",L"Exit: cancel button / Esc",L"Hide HUD: D-pad up / H",L"Keep cage: D-pad right / C",L"Controls panel: D-pad down / Tab",L"Back"};
    const wchar_t *category_labels[]={L"Appearance...",L"Controls...",L"Game & launcher...",L"Files & support...",L"Performance...",L"Fighter account...",L"Back"};
    const wchar_t *performance_labels[]={L"Crowd & animation",L"Particles & sparks",L"Depth of field",L"Dynamic resolution",L"3D render scale",L"Save for next launch",L"Save & restart game...",L"Back"};
    const wchar_t *performance_restart[]={L"Cancel",L"Save and restart game"},*performance_discard[]={L"Keep editing",L"Discard edits"};
    const wchar_t *screenshot_labels[]={L"Open screenshots folder",L"Back"};
#ifdef UFC4_OVERLAY
    const wchar_t *cheat_labels[]={L"Infinite stamina",L"No damage",L"Next hit KO",L"Unlock DLC & vanity items",L"Back"};
#else
    const wchar_t *cheat_labels[]={L"Infinite stamina",L"No damage",L"Next hit KO",L"Add money",L"Add skill points",L"Restore fitness to 100%",L"Refill training days",L"Never get old",L"Training point rewards",L"All sparring grades: A...",L"Max learned moves: 5★...",L"Move XP multiplier",L"Fighter stats editor...",L"Savegame backups...",L"Back"};
#endif
    const wchar_t *fighter_stat_labels[]={
        L"Max all stats (100)",L"Boost all stats (+5)",
        L"Stand-Up · Punch Speed",L"Stand-Up · Punch Power",L"Stand-Up · Accuracy",L"Stand-Up · Blocking",
        L"Stand-Up · Head Movement",L"Stand-Up · Footwork",L"Stand-Up · Switch Stance",L"Stand-Up · Kick Speed",L"Stand-Up · Kick Power",
        L"Grappling · Takedowns",L"Grappling · Takedown Defense",L"Grappling · Top Control",L"Grappling · Bottom Control",
        L"Grappling · Submission Offense",L"Grappling · Submission Defense",L"Grappling · Ground Striking",
        L"Grappling · Clinch Striking",L"Grappling · Clinch Control",L"Grappling · Clinch Throws",
        L"Health · Cardio",L"Health · Chin",L"Health · Body",L"Health · Legs",L"Health · Recovery",L"Health · Cut Resistance",
        L"Back"
    };
    wchar_t backup_message[512];int backup_state=BACKUP_READY;
#ifdef QUIT_MENU_TEST
    if(test_mode)wcscpy(backup_message,L"Test backup page; save files are never touched.");else
#endif
    backup_state=save_backups_state(backup_message,512);
    const wchar_t *backup_labels[]={backup_state==BACKUP_BUSY?L"Creating backup...":L"Create savegame backup",L"Open backups folder",L"Back"};
    const wchar_t *startup_labels[]={L"Enable bypass",L"Restore startup screens",L"Back"};
    const wchar_t *game_icons_labels[]={L"Xbox game icons",L"Keyboard & mouse icons",L"PlayStation game icons",L"Open Controller Icons Mod...",L"Back"};
    const wchar_t *game_icons_confirm_labels[]={state.game_icons_from_overlay_change?L"Keep game icons":L"Cancel",state.game_icons_from_overlay_change?L"Match and restart game":L"Apply and restart game"};
    const wchar_t *career_labels[]={L"Cancel",state.career_kind==CAREER_GRADES?L"Set all grades to A":state.career_kind==CAREER_DAYS?L"Refill now":state.career_kind==CAREER_FITNESS?L"Restore now":L"Add now"};
    const wchar_t *binding_labels[]={L"Keyboard key...",L"Controller combo...",L"Clear keyboard key",state.binding_action==BIND_OPEN?L"Reset controller combo":L"Clear controller combo",L"Back"};
    const wchar_t *quit_labels[]={L"Cancel",L"Quit game"};
    const wchar_t *reset_labels[]={L"Cancel",L"Reset now"};
    const wchar_t *restart_labels[]={L"Cancel",L"Restart now"};
    const wchar_t *shutdown_labels[]={state.shutdown_countdown?L"Cancel":L"Cancel",state.page==PAGE_REBOOT?L"Hold to restart PC":L"Hold to shut down"};
    if(menu_modern_settings_page(&state)){
        static const wchar_t *titles[]={L"Settings",L"Appearance",L"Controls",L"Game & launcher",L"Files & support",L"Experimental"};
        static const wchar_t *descriptions[]={L"Choose a category",L"Make the overlay comfortable to read",L"Controller, keyboard and shortcut options",L"Startup, game prompts and launcher behavior",L"Screenshots, updates and diagnostics",L"Optional features that may need a game restart"};
        static const wchar_t *category_names[]={L"Appearance",L"Controls",L"Game & launcher",L"Files & support",L"Performance",L"Fighter account",L"Back"};
        static const wchar_t *category_values[]={L"Theme & size",L"Input",L"Startup",L"Files",L"Graphics",L"Parsectagon",L"Return"};
        int section=state.page==PAGE_SETTINGS_HOME?0:state.page==PAGE_APPEARANCE?1:state.page==PAGE_CONTROLS?2:state.page==PAGE_GAME_SETTINGS?3:state.page==PAGE_TOOLS?4:5;
        const wchar_t *page_title=state.page==PAGE_SETTINGS?L"All settings":state.page==PAGE_THEME?L"Theme":state.page==PAGE_KEYBINDS?L"Keybinds":state.page==PAGE_BINDING?binding_names[state.binding_action]:state.page==PAGE_GAME_ICONS?L"Game input icons":state.page==PAGE_STARTUP?L"Startup screens":state.page==PAGE_PERFORMANCE?L"Performance":state.page==PAGE_CHEATS?L"Cheats":state.page==PAGE_FIGHTER_STATS?L"Fighter stats editor":state.page==PAGE_BACKUPS?L"Savegame backups":state.page==PAGE_PHOTO?L"Photo Mode":state.page==PAGE_PHOTO_CONTROLS?L"Photo controls":state.page==PAGE_PHOTO_EFFECTS?L"Filters & effects":state.page==PAGE_PHOTO_WATERMARK?L"Photo watermark":state.page==PAGE_FAVORITE_SEARCH?(state.fav_search_mode?L"Search features":L"Favorites & search"):titles[section];
        const wchar_t *page_description=state.page==PAGE_SETTINGS?L"Browse all overlay and system options":state.page==PAGE_THEME?L"Choose a color preset":state.page==PAGE_KEYBINDS?L"Assign keyboard keys and controller combinations":state.page==PAGE_BINDING?L"Record or clear an input":state.page==PAGE_GAME_ICONS?L"Choose prompts and edit game mappings":state.page==PAGE_STARTUP?L"Manage title and network bypass":state.page==PAGE_PERFORMANCE?L"PORTHEON graphics options; restart to apply":state.page==PAGE_CHEATS?L"Fight and career options for Player 1":state.page==PAGE_FIGHTER_STATS?L"Left/Right: ±1  •  A: +5  •  Saves automatically in Career":state.page==PAGE_BACKUPS?L"Save in " OVERLAY_GAME_NAME L" before backing up":state.page==PAGE_PHOTO?L"Camera, freeze and capture controls":state.page==PAGE_PHOTO_CONTROLS?L"Close the overlay to control the camera":state.page==PAGE_PHOTO_EFFECTS?L"Adjust effects while Photo Mode is active":state.page==PAGE_PHOTO_WATERMARK?L"Style the name used in screenshots":state.page==PAGE_FAVORITE_SEARCH?(state.fav_search_mode?L"Spin carousel with Left/Right, A enters or opens":L"Spin carousel with Left/Right, A enters or pins"):descriptions[section];
        int is_top_ui = menu_is_top_edge_layout(&state);
        int is_pill_ui = (state.layout_style == LAYOUT_DYNAMIC_PILL);
        int ui_box = is_pill_ui ? 3 : bindings.box_style;

        /* Unified 4-Tab Career & Fighter Stats Card Grid: LB [Career] [Stand-Up] [Grappling] [Health] RB */
        if (state.page == PAGE_FIGHTER_STATS && is_top_ui) {
            static const wchar_t *short_stat_names[CAREER_STAT_COUNT] = {
                L"Punch Speed", L"Punch Power", L"Accuracy", L"Blocking", L"Head Movement", L"Footwork", L"Switch Stance", L"Kick Speed", L"Kick Power",
                L"Takedowns", L"Takedown Defense", L"Top Control", L"Bottom Control", L"Sub Offense", L"Sub Defense", L"Ground Striking", L"Clinch Striking", L"Clinch Control", L"Clinch Throws",
                L"Cardio", L"Chin", L"Body", L"Legs", L"Recovery", L"Cut Resistance"
            };
            static const wchar_t *cat_names[4] = { L"Career", L"Stand-Up", L"Grappling", L"Health" };
            int cat = (state.stat_category >= 0 && state.stat_category < 4) ? state.stat_category : 0;
            int cat_start = menu_stat_cat_start(cat);
            int cat_cnt = menu_stat_cat_count(cat);
            int back_idx = (cat == 0) ? 9 : (2 + cat_cnt);

            int pill_w = r.right - 32; if (pill_w > 930) pill_w = 930;
            int pill_l = (r.right - pill_w) / 2;
            RECT pill = { is_pill_ui ? pill_l : 10, 6, is_pill_ui ? (pill_l + pill_w) : (r.right - 10), 52 };
            row_surface(dc, pill, ui_box, is_pill_ui ? 23 : 10, paint_theme.surface, paint_theme.border);
            if (!is_pill_ui) { RECT ab = { pill.left + 2, pill.top, pill.right - 2, pill.top + 3 }; HBRUSH hb = CreateSolidBrush(paint_theme.accent); FillRect(dc, &ab, hb); DeleteObject(hb); }
            HBRUSH dotb = CreateSolidBrush(paint_theme.accent); HPEN dotp = CreatePen(PS_SOLID, 1, paint_theme.accent);
            HGDIOBJ ob = SelectObject(dc, dotb), op = SelectObject(dc, dotp);
            Ellipse(dc, pill.left + 16, pill.top + 18, pill.left + 26, pill.top + 28);
            SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(dotb); DeleteObject(dotp);
            RECT pt = { pill.left + 34, pill.top, pill.left + 146, pill.bottom };
            text(dc, font_stat_label, L"CAREER", pt, RGB(255, 255, 255), DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            /* 4 Centered Category Tabs inside top pill: LB [Career] [Stand-Up] [Grappling] [Health] RB */
            int ctab_w = 104, ctab_gap = 6, total_ctw = 4 * ctab_w + 3 * ctab_gap;
            int ctab_x = (pill.left + pill.right - total_ctw) / 2;
            controller_artwork_draw(dc, ctab_x - 32, pill.top + 12, 26, 22, PAD_LB, ps);
            for (int c = 0; c < 4; ++c) {
                RECT tb = { ctab_x + c * (ctab_w + ctab_gap), pill.top + 9, ctab_x + (c + 1) * ctab_w + c * ctab_gap, pill.bottom - 9 };
                int act = (c == cat);
                if (act) row_surface(dc, tb, ui_box, is_pill_ui ? 14 : 6, paint_theme.accent, paint_theme.focus_border);
                text(dc, font_small, cat_names[c], tb, act ? RGB(255, 255, 255) : paint_theme.muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
            controller_artwork_draw(dc, ctab_x + total_ctw + 6, pill.top + 12, 26, 22, PAD_RB, ps);

            if (career_state.ready) {
                wchar_t funds[64]; swprintf(funds, 64, L"$%lu · %lu SP", (unsigned long)career_state.balance[0], (unsigned long)career_state.balance[1]);
                RECT fr = { pill.right - 178, pill.top + 10, pill.right - 14, pill.bottom - 10 };
                row_surface(dc, fr, ui_box, is_pill_ui ? 12 : 6, RGB(18, 42, 28), RGB(46, 130, 78));
                text(dc, font_small, funds, fr, RGB(120, 240, 160), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }

            RECT drawer = { 16, 60, r.right - 16, r.bottom - 10 };
            row_surface(dc, drawer, ui_box, is_pill_ui ? 18 : 10, paint_theme.surface, paint_theme.border);

            int col_gap = 10, row_gap = 10, card_h = 62;
            int cw = (drawer.right - drawer.left - 32 - col_gap * 2) / 3;

            if (cat == 0) {
                /* Unified Modern Career Cheats Tab: 9 cards in 3x3 grid with bars, switches, steppers & Back pill */
                static const wchar_t *c_titles[9] = {
                    L"Add Money", L"Add Skill Points", L"Longevity Protection",
                    L"Training Multiplier", L"Move XP Multiplier", L"Max Learned Moves",
                    L"Sparring Grades (A)", L"Training Camp Days", L"Fighter Fitness"
                };
                for (int idx = 0; idx < 9; ++idx) {
                    int row_i = idx / 3, col_i = idx % 3;
                    int cx = drawer.left + 16 + col_i * (cw + col_gap);
                    int cy = drawer.top + 14 + row_i * (card_h + row_gap);
                    RECT cr = { cx, cy, cx + cw, cy + card_h };
                    int foc = (state.selection == idx);
                    row_surface(dc, cr, ui_box, is_pill_ui ? 12 : 6, foc ? paint_theme.focus : RGB(14, 18, 25), foc ? paint_theme.focus_border : paint_theme.border);

                    RECT lr = { cr.left + 12, cr.top + 6, cr.right - 12, cr.top + 28 };
                    text(dc, font_small, c_titles[idx], lr, foc ? RGB(255, 255, 255) : paint_theme.text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

                    wchar_t vbuf[48] = { 0 };
                    int pct = -1;
                    COLORREF bar_col = paint_theme.accent;
                    if (idx == 0 || idx == 1) {
                        wchar_t amt[32]; format_number(menu_career_amount(&state, idx), amt);
                        swprintf(vbuf, 48, idx == 0 ? L"< +$%ls >" : L"< +%ls SP >", amt);
                        pct = (state.career_amount_index[idx] + 1) * 100 / (idx == 0 ? 5 : 9);
                        bar_col = RGB(34, 197, 94);
                    } else if (idx == 2) {
                        RECT tr = { cr.right - 68, cr.top + 32, cr.right - 12, cr.bottom - 8 };
                        toggle_switch(dc, tr, career_state.longevity_requested, foc);
                        RECT sr = { cr.left + 12, cr.top + 32, cr.right - 74, cr.bottom - 8 };
                        text(dc, font_small, career_state.longevity_requested ? L"Protected" : L"Normal", sr, career_state.longevity_requested ? RGB(120, 240, 160) : paint_theme.muted, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                    } else if (idx == 3 || idx == 4) {
                        int mult = idx == 3 ? menu_training_multiplier(&state) : menu_move_xp_multiplier(&state);
                        swprintf(vbuf, 48, mult == 1 ? L"1x (Off)" : L"%dx", mult);
                        pct = (idx == 3 ? state.training_multiplier_index : state.move_xp_multiplier_index) * 33;
                        if (mult == 10) pct = 100;
                        bar_col = mult > 1 ? RGB(96, 165, 250) : paint_theme.muted;
                    } else if (idx == 5) {
                        swprintf(vbuf, 48, L"< %ls >", move_group_label(state.move_group_index));
                        pct = 100; bar_col = RGB(168, 85, 247);
                    } else if (idx == 6) {
                        wcscpy(vbuf, career_state.sparring_grades_ready ? L"Set All A" : L"Open Camp");
                        pct = career_state.sparring_grades_ready ? 100 : 0; bar_col = RGB(250, 204, 21);
                    } else if (idx == 7) {
                        if (career_state.training_ready) { swprintf(vbuf, 48, L"%u/7 Days", (unsigned)career_state.training_days); pct = (int)(career_state.training_days * 100 / 7); }
                        else { wcscpy(vbuf, L"Refill 7"); pct = 0; }
                        bar_col = RGB(56, 189, 248);
                    } else if (idx == 8) {
                        if (career_state.fitness_ready) { unsigned fpct = (unsigned)(career_state.fitness / 100); swprintf(vbuf, 48, L"%u%%", fpct); pct = (int)(fpct > 100 ? 100 : fpct); }
                        else { wcscpy(vbuf, L"Restore"); pct = 0; }
                        bar_col = RGB(34, 197, 94);
                    }

                    if (idx != 2) {
                        RECT vr = { cr.left + 12, cr.top + 30, cr.left + 116, cr.bottom - 6 };
                        text(dc, font_small, vbuf, vr, foc ? RGB(255, 255, 255) : bar_col, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                        if (pct >= 0) {
                            int tr_l = cr.left + 118, tr_r = cr.right - 14, tr_cy = cr.top + 43;
                            RECT track = { tr_l, tr_cy - 3, tr_r, tr_cy + 3 };
                            HBRUSH tb = CreateSolidBrush(RGB(32, 38, 52)); FillRect(dc, &track, tb); DeleteObject(tb);
                            int fill_w = (tr_r - tr_l) * (pct > 100 ? 100 : pct) / 100;
                            if (fill_w > 0) {
                                RECT fill_r = { tr_l, tr_cy - 3, tr_l + fill_w, tr_cy + 3 };
                                HBRUSH fb = CreateSolidBrush(bar_col); FillRect(dc, &fill_r, fb); DeleteObject(fb);
                            }
                            int bx = tr_l + fill_w, rad = foc ? 6 : 4;
                            HBRUSH bb = CreateSolidBrush(RGB(255, 255, 255));
                            HPEN bp = CreatePen(PS_SOLID, foc ? 2 : 1, foc ? paint_theme.accent : bar_col);
                            HGDIOBJ ob2 = SelectObject(dc, bb), op2 = SelectObject(dc, bp);
                            Ellipse(dc, bx - rad, tr_cy - rad, bx + rad, tr_cy + rad);
                            SelectObject(dc, ob2); SelectObject(dc, op2); DeleteObject(bb); DeleteObject(bp);
                        }
                    }
                }
                /* Back pill at bottom row */
                RECT br = { drawer.left + 16, drawer.top + 14 + 3 * (card_h + row_gap), drawer.right - 16, drawer.top + 14 + 3 * (card_h + row_gap) + 32 };
                int bfoc = (state.selection == 9);
                row_surface(dc, br, ui_box, is_pill_ui ? 12 : 6, bfoc ? paint_theme.accent : RGB(18, 22, 31), bfoc ? paint_theme.focus_border : paint_theme.border);
                text(dc, font_small, L"Back to Cheats", br, bfoc ? RGB(255, 255, 255) : paint_theme.text, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

                RECT foot = { drawer.left + 14, drawer.bottom - 34, drawer.right - 14, drawer.bottom - 6 };
                draw_modern_footer(dc, foot, &state, &paint_theme, ui_box, ps, message[0] ? message : (conflict ? L"Game Bar active" : L"L-Stick: Move · D-Pad ◄►: Adjust · A: Apply · LB/RB: Tabs"), 0);
                return;
            }

            /* Top Quick Action Pills: Max All (100) | Boost All (+5) | Back */
            int qw = (drawer.right - drawer.left - 48) / 3;
            const wchar_t *qlabels[3] = { L"Max All Stats (100)", L"Boost All Stats (+5)", L"Back to Cheats" };
            int qsel[3] = { 0, 1, back_idx };
            for (int q = 0; q < 3; ++q) {
                int qx = drawer.left + 16 + q * (qw + 8);
                RECT qr = { qx, drawer.top + 12, qx + qw, drawer.top + 42 };
                int foc = (state.selection == qsel[q]);
                row_surface(dc, qr, ui_box, is_pill_ui ? 12 : 6, foc ? paint_theme.accent : RGB(18, 22, 31), foc ? paint_theme.focus_border : paint_theme.border);
                text(dc, font_small, qlabels[q], qr, foc ? RGB(255, 255, 255) : paint_theme.text, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }

            /* 3-column Slider Cards (Number in front + Track Bar + Draggable Thumb Ball) */
            for (int idx = 0; idx < cat_cnt; ++idx) {
                int si = cat_start + idx;
                int row_i = idx / 3, col_i = idx % 3;
                int cx = drawer.left + 16 + col_i * (cw + col_gap);
                int cy = drawer.top + 54 + row_i * (card_h + row_gap);
                RECT cr = { cx, cy, cx + cw, cy + card_h };
                int foc = (state.selection == idx + 2);
                row_surface(dc, cr, ui_box, is_pill_ui ? 12 : 6, foc ? paint_theme.focus : RGB(14, 18, 25), foc ? paint_theme.focus_border : paint_theme.border);

                /* Stat label on top */
                RECT lr = { cr.left + 12, cr.top + 6, cr.right - 12, cr.top + 28 };
                text(dc, font_small, short_stat_names[si], lr, foc ? RGB(255, 255, 255) : paint_theme.text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

                /* Number in front on the left + Slider bar & thumb ball to its right */
                int has_val = career_state.stats_ready && career_state.stats_present[si];
                unsigned val = has_val ? (unsigned)career_state.stats[si] : 0;
                wchar_t vbuf[16];
                if (has_val) swprintf(vbuf, 16, L"%u", val); else wcscpy(vbuf, L"--");
                RECT vr = { cr.left + 10, cr.top + 30, cr.left + 48, cr.bottom - 6 };
                COLORREF val_col = !has_val ? paint_theme.muted : (val >= 95 ? RGB(34, 197, 94) : (val >= 88 ? RGB(96, 165, 250) : paint_theme.accent));
                text(dc, font_main, vbuf, vr, foc ? RGB(255, 255, 255) : val_col, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

                int tr_l = cr.left + 52, tr_r = cr.right - 16;
                int tr_cy = cr.top + 43;
                RECT track = { tr_l, tr_cy - 3, tr_r, tr_cy + 3 };
                HBRUSH tb = CreateSolidBrush(RGB(32, 38, 52)); FillRect(dc, &track, tb); DeleteObject(tb);
                if (has_val) {
                    int clamped = (int)(val > 100 ? 100 : val);
                    int fill_w = (tr_r - tr_l) * clamped / 100;
                    RECT fill_r = { tr_l, tr_cy - 3, tr_l + fill_w, tr_cy + 3 };
                    HBRUSH fb = CreateSolidBrush(val_col); FillRect(dc, &fill_r, fb); DeleteObject(fb);
                    /* Thumb ball */
                    int bx = tr_l + fill_w;
                    int rad = foc ? 7 : 5;
                    HBRUSH bb = CreateSolidBrush(RGB(255, 255, 255));
                    HPEN bp = CreatePen(PS_SOLID, foc ? 2 : 1, foc ? paint_theme.accent : val_col);
                    HGDIOBJ ob2 = SelectObject(dc, bb), op2 = SelectObject(dc, bp);
                    Ellipse(dc, bx - rad, tr_cy - rad, bx + rad, tr_cy + rad);
                    SelectObject(dc, ob2); SelectObject(dc, op2); DeleteObject(bb); DeleteObject(bp);
                }
            }

            RECT foot = { drawer.left + 14, drawer.bottom - 34, drawer.right - 14, drawer.bottom - 6 };
            draw_modern_footer(dc, foot, &state, &paint_theme, ui_box, ps, message[0] ? message : (conflict ? L"Game Bar active" : L"L-Stick: Move · D-Pad ◄►: ±1 · A: +5 · LB/RB: Tabs"), 0);
            return;
        }

        /* Tabbed 2-Column Modern Settings Window with LB/RB Tabs, Section Separators, Pill Switches & Info Bar */
        if (is_top_ui && (state.page == PAGE_APPEARANCE || state.page == PAGE_CONTROLS || state.page == PAGE_GAME_SETTINGS || state.page == PAGE_TOOLS)) {
            static const wchar_t *stabs[4] = { L"Appearance", L"Controls", L"Game & Replay", L"System & Tools" };
            int stab = state.page == PAGE_APPEARANCE ? 0 : state.page == PAGE_CONTROLS ? 1 : state.page == PAGE_GAME_SETTINGS ? 2 : 3;
            int pill_w = r.right - 40; if (pill_w > 920) pill_w = 920;
            int pill_l = (r.right - pill_w) / 2;
            RECT pill = { is_pill_ui ? pill_l : 10, 6, is_pill_ui ? (pill_l + pill_w) : (r.right - 10), 52 };
            row_surface(dc, pill, ui_box, is_pill_ui ? 23 : 10, paint_theme.surface, paint_theme.border);
            if (!is_pill_ui) { RECT ab = { pill.left + 2, pill.top, pill.right - 2, pill.top + 3 }; HBRUSH hb = CreateSolidBrush(paint_theme.accent); FillRect(dc, &ab, hb); DeleteObject(hb); }
            HBRUSH dotb = CreateSolidBrush(paint_theme.accent); HPEN dotp = CreatePen(PS_SOLID, 1, paint_theme.accent);
            HGDIOBJ ob = SelectObject(dc, dotb), op = SelectObject(dc, dotp);
            Ellipse(dc, pill.left + 16, pill.top + 18, pill.left + 26, pill.top + 28);
            SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(dotb); DeleteObject(dotp);
            RECT pt = { pill.left + 34, pill.top, pill.left + 146, pill.bottom };
            text(dc, font_stat_label, L"SETTINGS", pt, RGB(255, 255, 255), DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            int tw = 122, tgap = 6, tot_tw = 4 * tw + 3 * tgap;
            int tx = (pill.left + pill.right - tot_tw) / 2;
            controller_artwork_draw(dc, tx - 30, pill.top + 12, 26, 22, PAD_LB, ps);
            for (int c = 0; c < 4; ++c) {
                RECT tb = { tx + c * (tw + tgap), pill.top + 9, tx + (c + 1) * tw + c * tgap, pill.bottom - 9 };
                int act = (c == stab);
                if (act) row_surface(dc, tb, ui_box, is_pill_ui ? 14 : 6, paint_theme.accent, paint_theme.focus_border);
                text(dc, font_small, stabs[c], tb, act ? RGB(255, 255, 255) : paint_theme.muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
            controller_artwork_draw(dc, tx + tot_tw + 4, pill.top + 12, 26, 22, PAD_RB, ps);

            RECT drawer = { 16, 60, r.right - 16, r.bottom - 10 };
            row_surface(dc, drawer, ui_box, is_pill_ui ? 18 : 10, paint_theme.surface, paint_theme.border);

            int cnt = menu_rows(&state);
            int col_gap = 12, row_h = (cnt > 14) ? 34 : 40, row_gap = (cnt > 14) ? 5 : 7;
            int cw = (drawer.right - drawer.left - 32 - col_gap) / 2;
            int ctrl_w = 152;
            int cur_y = drawer.top + 10, sec_col = 0, input_top = 0;
            wchar_t hud_desc[160];
            const wchar_t *foc_desc = L"Use Left Stick to navigate, D-Pad ◄► to adjust values, LB/RB to switch tabs.";

            for (int i = 0; i < cnt; ++i) {
                int id = menu_setting_id(state.page, i);
                /* Section separators */
                const wchar_t *sec = NULL;
                if (stab == 0) {
                    if (i == 0) sec = L"INTERFACE & THEME";
                    else if (i == 4) sec = L"BACKGROUND & FOCUS";
                    else if (i == 7) sec = L"INPUT & BEHAVIOR";
                } else if (stab == 1) {
                    if (i == 0) sec = L"CONTROLLER & BINDINGS";
                } else if (stab == 2) {
                    if (i == 0) sec = L"LAUNCHER & STARTUP";
                    else if (menu_setting_id(PAGE_GAME_SETTINGS,i) == SETTING_AUDIO_FOCUS) sec = L"AUDIO, REPLAYS & ONLINE";
                } else {
                    if (i == 0) sec = L"SCREENSHOTS & UPDATES";
                    else if (i == 4) sec = L"COMMUNITY & RESET";
                }
                if (sec) {
                    if (sec_col == 1) { cur_y += row_h + row_gap; sec_col = 0; }
                    if (i > 0) cur_y += 4;
                    RECT sl = { drawer.left + 18, cur_y, drawer.left + 250, cur_y + 18 };
                    text(dc, font_stat_label, sec, sl, paint_theme.accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                    RECT line_r = { drawer.left + 210, cur_y + 9, drawer.right - 18, cur_y + 10 };
                    HBRUSH lb = CreateSolidBrush(paint_theme.border); FillRect(dc, &line_r, lb); DeleteObject(lb);
                    cur_y += 22;
                }
                int col = sec_col,row_y=cur_y;
                if(stab==0&&i>=7){
                    if(i==7)input_top=cur_y;
                    int grid_row;settings_grid_pos(stab,i,&grid_row,&col);
                    row_y=input_top+(grid_row-4)*(row_h+row_gap);
                }
                int rx = drawer.left + 16 + col * (cw + col_gap);
                RECT row_r = { rx, row_y, rx + cw, row_y + row_h };
                int focused = (i == state.selection);
                row_surface(dc, row_r, ui_box, is_pill_ui ? 12 : 6, focused ? paint_theme.focus : RGB(14, 18, 25), focused ? paint_theme.focus_border : paint_theme.border);
                RECT label_r = { row_r.left + 12, row_r.top, row_r.right - ctrl_w - 8, row_r.bottom };
                RECT control_r = { row_r.right - ctrl_w - 8, row_r.top + 6, row_r.right - 8, row_r.bottom - 6 };
                text(dc, font_small, setting_labels[id], label_r, focused ? RGB(255, 255, 255) : paint_theme.text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

                const wchar_t *val = NULL; int toggle = -1, arrows = 0; wchar_t tmp[48];
                switch (id) {
                    case SETTING_UI_STYLE: val = menu_is_modern_ui(state.layout_style) ? L"Modern" : L"Classic"; arrows = 1; if (focused) foc_desc = L"Modern uses sleek top-edge pills and cards. Classic keeps the original boxed layouts."; break;
                    case SETTING_LAYOUT_STYLE: val = layout_style_names[state.layout_style]; arrows = 1; if (focused) foc_desc = L"Choose a layout within the selected UI Style."; break;
                    case SETTING_THEME: val = theme_choices[bindings.theme_choice]; if (focused) foc_desc = L"Open color theme presets or load custom #RRGGBB colors."; break;
                    case SETTING_SCALE: swprintf(tmp, 48, L"%d%%", menu_scale(&state)); val = tmp; arrows = 1; if (focused) foc_desc = L"Scale the overlay size from 50% to 300%. Press A to reset to default."; break;
                    case SETTING_SCRIM_MODE: { static const wchar_t *m[] = { L"Off", L"Full Screen", L"Top Half" }; val = m[state.scrim_mode >= 0 && state.scrim_mode <= 2 ? state.scrim_mode : 1]; arrows = 1; if (focused) foc_desc = L"Dim the game behind the overlay (Full Screen, feathered Top Half, or Off)."; break; }
                    case SETTING_SCRIM_PRESET: { static const wchar_t *p[] = { L"Octagon Arena", L"Fight Night", L"Championship Gold", L"Carbon Mesh", L"Pure Black" }; val = p[state.scrim_preset >= 0 && state.scrim_preset < 5 ? state.scrim_preset : 0]; arrows = 1; if (focused) foc_desc = L"Choose a GPU-rendered arena spotlight & cage mesh background style."; break; }
                    case SETTING_SCRIM_OPACITY: if (focused) foc_desc = L"Adjust background dim intensity from 0% to 85% in 5% steps (D-Pad ◄►)."; break;
                    case SETTING_ICONS: val = state.playstation_icons == OVERLAY_ICONS_XBOX ? L"Xbox" : state.playstation_icons == OVERLAY_ICONS_KEYBOARD ? L"Keyboard" : L"PlayStation"; arrows = 1; if (focused) foc_desc = L"Switch button prompt icons shown inside the overlay."; break;
                    case SETTING_FAVORITES_FIRST: toggle = state.open_favorites_first; if (focused) foc_desc = L"Open on your pinned favorites. Off keeps the tab you last used."; break;
                    case SETTING_KEYBINDS: val = L"Open"; if (focused) foc_desc = L"Customize keyboard hotkeys and controller button combos."; break;
                    case SETTING_AUTO_ICONS: toggle = state.auto_icons; if (focused) foc_desc = L"Follow the last input device. Turn Off to lock the manual overlay icon style."; break;
                    case SETTING_GUIDE: toggle = menu_guide_enabled(&state); if (focused) foc_desc = L"Allow the Xbox / Guide button to open and close the overlay."; break;
                    case SETTING_GAMEBAR: toggle = !conflict; if (focused) foc_desc = L"Toggle Windows Game Bar shortcut conflict prevention."; break;
                    case SETTING_ACCESS: val = state.first_player_only ? L"Player 1 Only" : L"All Pads"; arrows = 1; if (focused) foc_desc = L"Restrict overlay navigation to Player 1 or allow all connected controllers."; break;
                    case SETTING_AUTO_LAUNCH: toggle = menu_auto_launch(&state); if (focused) foc_desc = L"Automatically relaunch the game after a PC restart."; break;
                    case SETTING_SKIP_SPLASHES: toggle = state.skip_splashes; if (focused) foc_desc = L"Skip intro splash screens on startup."; break;
                    case SETTING_SUPPRESS_ONLINE_NOTICES: toggle = state.suppress_online_notices; if (focused) foc_desc = L"Hide offline/server connection warning popups."; break;
                    case SETTING_AUDIO_FOCUS: toggle = state.mute_background; if (focused) foc_desc = L"Automatically mute game audio when UFC 6 is not the active window."; break;
                    case SETTING_DECISION_REPLAY: toggle = state.decision_replays; if (focused) foc_desc = L"Offer post-fight replays after decision wins."; break;
                    case SETTING_INSTANT_REPLAY: toggle = state.instant_replay; if (focused) foc_desc = L"Enable Instant Replay inside the in-game pause menu for new offline fights."; break;
                    case SETTING_REMOVE_GLOVES:toggle=state.remove_gloves;if(focused)foc_desc=remove_gloves_description(state.remove_gloves);break;
                    case SETTING_ASSIST_TEST_PRESET: case SETTING_ASSIST_SPEED_PERCENT: case SETTING_ASSIST_DURATION_PERCENT: case SETTING_NO_SLOWMO_ASSISTS: val=assist_setting_value(&state,id,tmp,48);arrows=1;if(focused)foc_desc=assist_setting_description(id);break;
                    case SETTING_BLOOD_GORE: { static const wchar_t *gl[] = { L"Off (Clean)", L"Low", L"Normal", L"Heavy", L"Brutal" }; val = gl[(state.blood_gore_level >= 0 && state.blood_gore_level <= 4) ? state.blood_gore_level : 2]; arrows = 1; if (focused) foc_desc = L"Scale blood spray, cuts, bruising, cloth soak, drip transfer and octagon canvas splatter live in fights."; break; }
                    case SETTING_NO_DOCTOR_STOPPAGE: toggle = state.no_doctor_stoppage; if (focused) foc_desc = L"Prevent doctor checks and cut stoppages even with heavy facial cuts (great with Heavy/Brutal gore)."; break;
                    case SETTING_HIDE_GAME_HUD: toggle = state.hide_game_hud; if (focused) foc_desc = hide_hud_description(hud_desc, 160); break;
                    case SETTING_FIGHT_SPEED: { static const wchar_t *fs[] = { L"0.50x Slow-Mo", L"0.75x Tactical", L"1.0x Normal", L"1.25x Fast", L"1.50x Turbo" }; val = fs[(state.fight_speed >= 0 && state.fight_speed <= 4) ? state.fight_speed : 2]; arrows = 1; if (focused) foc_desc = L"Scale live fight simulation speed from 0.50x slow-mo up to 1.50x turbo (auto-restores on menus/pause)."; break; }
                    case SETTING_REF_STOPPAGE: { static const wchar_t *rs[] = { L"Normal", L"Late (Yamasaki)", L"Disabled (No Stop)" }; val = rs[(state.ref_stoppage_mode >= 0 && state.ref_stoppage_mode <= 2) ? state.ref_stoppage_mode : 0]; arrows = 1; if (focused) foc_desc = L"Mario Yamasaki mode: delay ref stoppages for extra follow-up shots, or disable ref stoppages completely."; break; }
                    case SETTING_FIGHT_RULESET: { static const wchar_t *fr[] = { L"Normal", L"Bare-Knuckle", L"Glass Cannon", L"Iron Chin", L"Rampage Slams" }; val = fr[(state.fight_ruleset >= 0 && state.fight_ruleset <= 4) ? state.fight_ruleset : 0]; arrows = 1; if (focused) foc_desc = L"Bare-Knuckle also enables glove removal for new fights. Use Remove gloves to override it; wait at the main menu until ready."; break; }
                    case SETTING_AI_STYLE: { static const wchar_t *ai[] = { L"Normal", L"Stand & Bang", L"Brawler", L"Dagestani", L"Sub Hunter" }; val = ai[(state.ai_fight_style >= 0 && state.ai_fight_style <= 4) ? state.ai_fight_style : 0]; arrows = 1; if (focused) foc_desc = L"Override CPU fight tendencies live: Stand & Bang (no takedowns), Brawler, Dagestani wrestling or Sub Hunter."; break; }
                    case SETTING_BROADCAST_FOV: { static const wchar_t *bf[] = { L"Default", L"Cinematic (-8\x00B0)", L"Wide (+10\x00B0)", L"Ultra-Wide (+20\x00B0)", L"Max (+30\x00B0)" }; val = bf[(state.broadcast_fov >= 0 && state.broadcast_fov <= 4) ? state.broadcast_fov : 0]; arrows = 1; if (focused) foc_desc = L"Widen or tighten the live fight camera FOV across all broadcast/gameplay angles."; break; }
                    case SETTING_HIDE_REFEREE: toggle = state.hide_referee; if (focused) foc_desc = L"Turn the referee invisible during fights so he never blocks FPV, Ref-Cam or Photo Mode shots."; break;
                    case SETTING_REPLACE_ONLINE: toggle = state.replace_online_tab; if (focused) foc_desc = L"Replace the in-game Online tab with the Parsectagon multiplayer lobby."; break;
                    case SETTING_SCREENSHOT_UI: toggle = state.screenshot_include_ui; if (focused) foc_desc = L"Include the overlay itself when saving screenshots."; break;
                    case SETTING_AVATAR_REPAIR: val = state.avatar_mode==AVATAR_READBACK_REPAIR?L"Finish repair":L"Open"; if(focused)foc_desc=L"Rebuild the Saved Careers portrait using temporary image readback."; break;
                    case SETTING_BACK: val = L"Back"; if (focused) foc_desc = L"Return to the main overlay."; break;
                    default: val = L"Open"; break;
                }
                if (id == SETTING_SCRIM_OPACITY) {
                    int opv = (state.scrim_opacity >= 0 && state.scrim_opacity <= 85) ? state.scrim_opacity : 20;
                    wchar_t opb[16]; swprintf(opb, 16, L"%d%%", opv);
                    RECT vr = { control_r.left, control_r.top, control_r.left + 40, control_r.bottom };
                    text(dc, font_small, opb, vr, focused ? RGB(255, 255, 255) : paint_theme.accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                    int tr_l = control_r.left + 42, tr_r = control_r.right - 8, tr_cy = (control_r.top + control_r.bottom) / 2;
                    RECT track = { tr_l, tr_cy - 3, tr_r, tr_cy + 3 }; HBRUSH tb = CreateSolidBrush(RGB(32, 38, 52)); FillRect(dc, &track, tb); DeleteObject(tb);
                    int fw = (tr_r - tr_l) * opv / 85;
                    if (fw > 0) { RECT fr = { tr_l, tr_cy - 3, tr_l + fw, tr_cy + 3 }; HBRUSH fb = CreateSolidBrush(paint_theme.accent); FillRect(dc, &fr, fb); DeleteObject(fb); }
                    int bx = tr_l + fw, rad = focused ? 6 : 4;
                    HBRUSH bb = CreateSolidBrush(RGB(255, 255, 255)); HPEN bp = CreatePen(PS_SOLID, focused ? 2 : 1, paint_theme.accent);
                    HGDIOBJ ob2 = SelectObject(dc, bb), op2 = SelectObject(dc, bp); Ellipse(dc, bx - rad, tr_cy - rad, bx + rad, tr_cy + rad);
                    SelectObject(dc, ob2); SelectObject(dc, op2); DeleteObject(bb); DeleteObject(bp);
                } else if (toggle >= 0) {
                    toggle_switch(dc, control_r, toggle, focused);
                } else {
                    value_chip(dc, control_r, val ? val : L"Open", focused, arrows);
                }

                if (sec_col == 1 || i == cnt - 1) { cur_y += row_h + row_gap; sec_col = 0; } else { sec_col = 1; }
            }

            /* Info strip right above footer explaining the focused setting */
            RECT info_r = { drawer.left + 16, drawer.bottom - 66, drawer.right - 16, drawer.bottom - 40 };
            row_surface(dc, info_r, ui_box, is_pill_ui ? 10 : 6, RGB(12, 16, 24), paint_theme.border);
            RECT info_t = { info_r.left + 12, info_r.top, info_r.right - 12, info_r.bottom };
            wchar_t tuned_desc[320];text(dc, font_small, tuning_description(menu_setting_id(state.page,state.selection), foc_desc, tuned_desc, 320), info_t, RGB(220, 228, 240), DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

            RECT foot = { drawer.left + 14, drawer.bottom - 34, drawer.right - 14, drawer.bottom - 6 };
            draw_modern_footer(dc, foot, &state, &paint_theme, ui_box, ps, message[0] ? message : (conflict ? L"Game Bar active" : L"L-Stick: Move · D-Pad ◄►: Change · LB/RB: Tabs"), 0);
            return;
        }

        int fav_ids[FAV_CATALOG_COUNT];
        int fav_match_count=state.page==PAGE_FAVORITE_SEARCH?fav_filter_items(state.fav_search_category,state.fav_search_query,fav_ids,FAV_CATALOG_COUNT):0;
        int list_top = 126, row_h = 42, row_step = 48;
        RECT panel={24,16,r.right-24,r.bottom-16};
        int rows=menu_rows(&state),visible=menu_visible_rows(&state),first=menu_first_row(&state);
        if (is_top_ui) {
            int pill_w = r.right - 120; if (pill_w > 840) pill_w = 840;
            int pill_l = (r.right - pill_w) / 2;
            RECT pill = { is_pill_ui ? pill_l : 10, 4, is_pill_ui ? (pill_l + pill_w) : (r.right - 10), 50 };
            row_surface(dc, pill, ui_box, is_pill_ui ? 23 : 10, paint_theme.surface, paint_theme.border);
            if (!is_pill_ui) { RECT ab = { pill.left + 2, pill.top, pill.right - 2, pill.top + 3 }; HBRUSH hb = CreateSolidBrush(paint_theme.accent); FillRect(dc, &ab, hb); DeleteObject(hb); }
            HBRUSH dotb = CreateSolidBrush(paint_theme.accent); HPEN dotp = CreatePen(PS_SOLID, 1, paint_theme.accent);
            HGDIOBJ ob = SelectObject(dc, dotb), op = SelectObject(dc, dotp);
            Ellipse(dc, pill.left + 16, pill.top + 18, pill.left + 26, pill.top + 28);
            SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(dotb); DeleteObject(dotp);
            wchar_t hdr_buf[96]; swprintf(hdr_buf, 96, L"PARSECTAGON  ▸  %ls", page_title);
            RECT pt = { pill.left + 34, pill.top, pill.right - 160, pill.bottom };
            text(dc, font_stat_label, hdr_buf, pt, RGB(255, 255, 255), DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            RECT br = { pill.right - 120, pill.top + 10, pill.right - 14, pill.bottom - 10 };
            row_surface(dc, br, ui_box, is_pill_ui ? 12 : 6, RGB(24, 28, 38), paint_theme.border);
            text(dc, font_small, L"B  Back", br, paint_theme.muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            panel = (RECT){ 16, 58, r.right - 16, r.bottom - 8 };
            row_surface(dc, panel, ui_box, is_pill_ui ? 18 : 10, paint_theme.surface, paint_theme.border);
            list_top = 88; row_h = 36; row_step = 42;
            RECT info={panel.left+18,panel.top+5,rows>visible?panel.right-190:panel.right-18,panel.top+29};
            text(dc,font_small,page_description,info,paint_theme.muted,DT_LEFT|DT_SINGLELINE|DT_END_ELLIPSIS);
            if(rows>visible){
                wchar_t range[48];swprintf(range,48,L"Items %d–%d of %d  ↕",first+1,first+visible,rows);
                RECT range_box={panel.right-186,panel.top+5,panel.right-18,panel.top+29};
                text(dc,font_small,range,range_box,paint_theme.accent,DT_RIGHT|DT_SINGLELINE);
            }
        } else {
            row_surface(dc,panel,bindings.box_style,bindings.box_style==3?22:12,paint_theme.surface,paint_theme.border);
            RECT eyebrow={50,30,r.right-50,54},heading={50,52,r.right-50,96};
            text(dc,font_stat_label,L"PARSECTAGON OVERLAY  /  SETTINGS",eyebrow,paint_theme.accent,DT_LEFT|DT_SINGLELINE);
            text(dc,font_title,page_title,heading,paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
            RECT info={50,96,rows>visible?r.right-220:r.right-50,120};
            text(dc,font_small,page_description,info,paint_theme.muted,DT_LEFT|DT_SINGLELINE|DT_END_ELLIPSIS);
            if(rows>visible){
                wchar_t range[48];swprintf(range,48,L"Items %d–%d of %d  ↕",first+1,first+visible,rows);
                RECT range_box={r.right-216,96,r.right-50,120};
                text(dc,font_small,range,range_box,paint_theme.accent,DT_RIGHT|DT_SINGLELINE);
            }
        }
        for(int idx=0;idx<visible;++idx){
            int i=first+idx,top=list_top+idx*row_step,focused=i==state.selection;
            RECT row={is_top_ui?(panel.left+16):48,top,is_top_ui?(panel.right-16):(r.right-48),top+row_h};
            row_surface(dc,row,ui_box,ui_box==3?14:7,focused?paint_theme.focus:RGB(15,20,28),focused?paint_theme.focus_border:paint_theme.border);
            if(focused){RECT marker={row.left+1,top+6,row.left+4,top+row_h-6};HBRUSH b=CreateSolidBrush(paint_theme.accent);FillRect(dc,&marker,b);DeleteObject(b);}
            int id=menu_setting_page(state.page)?menu_setting_id(state.page,i):-1;
            if(state.page==PAGE_FAVORITE_SEARCH&&i==1){
                wchar_t qlabel[64]={0};
                if(state.fav_search_query[0]){wchar_t q[36]={0};for(int k=0;state.fav_search_query[k]&&k<31;++k)q[k]=(wchar_t)(unsigned char)state.fav_search_query[k];swprintf(qlabel,64,L"\"%ls\"",q);}
                else wcscpy(qlabel,L"Type or spin");
                RECT qbox={row.left+18,top+2,row.left+196,top+40};
                text(dc,font_main,qlabel,qbox,state.fav_search_query[0]?(focused?RGB(255,255,255):paint_theme.text):paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
                int strip_left=row.left+204,strip_right=row.right-16,slots=11,slot_w=(strip_right-strip_left)/slots;
                for(int sidx=0;sidx<slots;++sidx){
                    int offset=sidx-5;
                    int cidx=(state.fav_carousel_index+offset+FAV_CAROUSEL_COUNT)%FAV_CAROUSEL_COUNT;
                    wchar_t ch[2]={(wchar_t)(unsigned char)fav_carousel_char(cidx),0};
                    int sx=strip_left+sidx*slot_w;
                    RECT sb={sx+1,top+5,sx+slot_w-1,top+37};
                    if(offset==0){
                        row_surface(dc,sb,bindings.box_style,bindings.box_style==3?10:6,focused?paint_theme.accent:paint_theme.focus,paint_theme.focus_border);
                        text(dc,font_main,ch,sb,RGB(255,255,255),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
                    }else{
                        COLORREF col=(offset>=-2&&offset<=2)?paint_theme.text:paint_theme.muted;
                        text(dc,font_small,ch,sb,col,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
                    }
                }
                continue;
            }
            wchar_t fav_row_label[96]={0};
            if(state.page==PAGE_FAVORITE_SEARCH){
                if(i==0)wcscpy(fav_row_label,L"Category");
                else if(i==fav_match_count+2)wcscpy(fav_row_label,state.fav_search_mode?L"Back":L"Back to Favorites");
                else{const FavoriteCatalogItem *it=fav_catalog_item(fav_ids[i-2]);if(it)wcscpy(fav_row_label,it->label);}
            }
            const wchar_t *label=state.page==PAGE_FAVORITE_SEARCH?fav_row_label:state.page==PAGE_SETTINGS_HOME?category_names[i]:state.page==PAGE_THEME?theme_choices[i]:state.page==PAGE_KEYBINDS?(i==BIND_COUNT?L"Back":binding_names[i]):state.page==PAGE_BINDING?binding_labels[i]:state.page==PAGE_GAME_ICONS?game_icons_labels[i]:state.page==PAGE_STARTUP?startup_labels[i]:state.page==PAGE_PERFORMANCE?performance_labels[i]:state.page==PAGE_CHEATS?cheat_labels[i]:state.page==PAGE_FIGHTER_STATS?fighter_stat_labels[i]:state.page==PAGE_BACKUPS?backup_labels[i]:state.page==PAGE_PHOTO?photo_labels[i]:state.page==PAGE_PHOTO_CONTROLS?photo_control_labels[i]:state.page==PAGE_PHOTO_EFFECTS?effect_labels[i]:state.page==PAGE_PHOTO_WATERMARK?mark_labels[i]:setting_labels[id];
            RECT label_box={row.left+18,top+2,row.right-270,top+40};
            int dim=ufc4_row_unavailable(state.page,i,id);
            text(dc,font_main,label,label_box,dim?paint_theme.muted:(focused?RGB(255,255,255):paint_theme.text),DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
            RECT control={row.right-258,top+6,row.right-14,top+36};
            if(state.page==PAGE_SETTINGS_HOME){value_chip(dc,control,category_values[i],focused,0);continue;}
            if(id<0){
                wchar_t detail[80]={0};const wchar_t *special=L"Open";int special_toggle=-1,special_arrows=0;
                if(state.page==PAGE_THEME)special=i==6?L"Back":i==bindings.theme_choice?L"Selected":L"Choose";
                else if(state.page==PAGE_KEYBINDS){if(i<BIND_COUNT){binding_chip(dc,control,&bindings.actions[i],focused,ps,i==BIND_OPEN,NULL);continue;}special=L"Back";}
                else if(state.page==PAGE_BINDING){special=state.capturing?L"Recording...":i==4?L"Back":i<2?L"Record":L"Clear";}
                else if(state.page==PAGE_GAME_ICONS)special=i==4?L"Back":i==3?L"Open":(i==0&&icon_state==GAME_ICONS_XBOX)||(i==1&&icon_state==GAME_ICONS_KEYBOARD)||(i==2&&icon_state==GAME_ICONS_PS)?L"Active":L"Choose";
                else if(state.page==PAGE_STARTUP)special=i==2?L"Back":i==0?L"Enable":L"Restore";
                else if(state.page==PAGE_PERFORMANCE){if(i<PERF_SCALE&&state.performance_available){const int flags[]={state.performance.crowd_off,state.performance.particles_off,state.performance.dof_off,state.performance.drs_off};special_toggle=!flags[i];}else if(i==PERF_SCALE){if(state.performance.render_scale)swprintf(detail,80,L"%d%%",state.performance.render_scale);else wcscpy(detail,L"Launcher default");special=detail;special_arrows=1;}else special=i==PERF_BACK?L"Back":L"Save";if(!state.performance_available&&i<PERF_SAVE)special=L"Unavailable";}
                else if(state.page==PAGE_CHEATS){
#ifdef UFC4_OVERLAY
                    if(i<2)special_toggle=cheat_enabled[i];else if(i==2)special=ko_state==1?L"Armed / Cancel":L"Arm";else if(i==3)special_toggle=state.unlock_dlc;else special=L"Back";
#else
                    if(i<2)special_toggle=cheat_enabled[i];else if(i==2)special=ko_state==1?L"Armed / Cancel":L"Arm";else if(i==3||i==4){wchar_t amount[32];format_number(menu_career_amount(&state,i-3),amount);swprintf(detail,80,i==3?L"$%ls":L"%ls",amount);special=detail;special_arrows=1;}else if(i==7)special_toggle=career_state.longevity_requested;else if(i==8){int multiplier=menu_training_multiplier(&state);swprintf(detail,80,multiplier==1?L"1x (Off)":L"%dx",multiplier);special=detail;special_arrows=1;}else if(i==10){special=move_group_label(state.move_group_index);special_arrows=1;}else if(i==11){int multiplier=menu_move_xp_multiplier(&state);swprintf(detail,80,multiplier==1?L"1x (Off)":L"%dx",multiplier);special=detail;special_arrows=1;}else special=i==14?L"Back":L"Open";
#endif
                }
                else if(state.page==PAGE_FIGHTER_STATS){
                    if(i==0)special=career_state.stats_ready?L"Set 100":L"Open career";
                    else if(i==1)special=career_state.stats_ready?L"+5 All":L"Open career";
                    else if(i>=2&&i<2+CAREER_STAT_COUNT){
                        int si=i-2;
                        if(career_state.stats_ready&&career_state.stats_present[si]){swprintf(detail,80,L"%u",(unsigned)career_state.stats[si]);special=detail;special_arrows=1;}
                        else special=career_state.stats_ready?L"N/A":L"Open career";
                    }else special=L"Back";
                }
                else if(state.page==PAGE_BACKUPS)special=i==2?L"Back":L"Open";
                else if(state.page==PAGE_PHOTO){if(i==1)special_toggle=state.photo_frozen;else if(i==2)special_toggle=state.photo_hud;else if(i==3)special_toggle=state.photo_cage;else if(i==4)special_toggle=!state.photo_help_hidden;else special=i==0?(state.photo_active?L"Active":L"Enter"):i==11?menu_photo_speed_label(state.photo_speed):i==12?L"Back":L"Open";}
                else if(state.page==PAGE_PHOTO_CONTROLS)special=i==11?L"Back":L"Guide";
                else if(state.page==PAGE_PHOTO_EFFECTS){if(i<FX_RESET){photo_effect_value(&state.effects,i,detail,80);special=detail;special_arrows=1;}else special=i==FX_RESET?L"Reset":L"Back";}
                else if(state.page==PAGE_PHOTO_WATERMARK){if(i==MARK_ENABLED)special_toggle=state.effects.watermark&&state.effects.name[0];else if(i<MARK_BACK){special=photo_mark_value(&state.effects,i,detail,80);special_arrows=i!=MARK_NAME;}else special=L"Back";}
                else if(state.page==PAGE_FAVORITE_SEARCH){if(i==0){special=fav_category_names[state.fav_search_category];special_arrows=1;}else if(i==1){fav_carousel_label(state.fav_carousel_index,detail,80);special=detail;special_arrows=1;}else if(i==fav_match_count+2)special=L"Back";else if(state.fav_search_mode){const FavoriteCatalogItem *it=fav_catalog_item(fav_ids[i-2]);special=it?it->category_label:L"Open";}else{int pinned=fav_is_pinned(state.favorites,state.favorite_count,fav_ids[i-2]);special=pinned?L"Pinned":state.favorite_count>=MENU_MAX_FAVORITES?L"Full (5/5)":L"Pin";}}
                if(special_toggle>=0)toggle_switch(dc,control,special_toggle,focused);else value_chip(dc,control,special,focused,special_arrows);
                continue;
            }
            int toggle=-1;const wchar_t *value=NULL;wchar_t formatted[80]={0};int arrows=0;
            switch(id){
                case SETTING_ICONS:value=menu_overlay_icons_label(state.playstation_icons);arrows=1;break;
                case SETTING_SCALE:swprintf(formatted,80,L"%d%%",menu_scale(&state));value=formatted;arrows=1;break;
                case SETTING_AUTO_LAUNCH:toggle=menu_auto_launch(&state);break;
                case SETTING_AUTO_ICONS:toggle=state.auto_icons;break;
                case SETTING_GUIDE:toggle=menu_guide_enabled(&state);break;
                case SETTING_GAMEBAR:toggle=!state.gamebar_shortcut;break;
                case SETTING_ACCESS:value=state.first_player_only?L"Player 1":L"Either pad";arrows=1;break;
                case SETTING_FONT:swprintf(formatted,80,L"%d px",16+state.font_index*2);value=formatted;arrows=1;break;
                case SETTING_BOX_STYLE:{static const wchar_t *names[]={L"Rounded",L"Square",L"Outline",L"Pill",L"Octagon"};value=names[state.box_style];arrows=1;break;}
                case SETTING_WINDOW_SIZE:{static const wchar_t *names[]={L"Compact",L"Expanded",L"Tall"};value=names[state.window_size];arrows=1;break;}
                case SETTING_SKIP_SPLASHES:toggle=state.skip_splashes;break;
                case SETTING_SUPPRESS_ONLINE_NOTICES:toggle=state.suppress_online_notices;break;
                case SETTING_STARTUP_POPUPS:toggle=state.startup_popups;break;
                case SETTING_SCREENSHOT_UI:toggle=state.screenshot_include_ui;break;
                case SETTING_AUDIO_FOCUS:toggle=state.mute_background;break;
                case SETTING_DECISION_REPLAY:toggle=state.decision_replays;break;
                case SETTING_REPLACE_ONLINE:toggle=state.replace_online_tab;break;
                case SETTING_UNLOCK_DLC:toggle=state.unlock_dlc;break;
                case SETTING_FAVORITES_FIRST:toggle=state.open_favorites_first;break;
                case SETTING_LINK_PARSECTAGON:value=L"parsectagon.cc";break;
                case SETTING_LINK_DISCORD:value=L"discord.gg";break;
                case SETTING_LINK_GITHUB:value=L"GitHub";break;
                case SETTING_INSTANT_REPLAY:toggle=state.instant_replay;break;
                case SETTING_REMOVE_GLOVES:toggle=state.remove_gloves;break;
                case SETTING_ASSIST_TEST_PRESET: case SETTING_ASSIST_SPEED_PERCENT: case SETTING_ASSIST_DURATION_PERCENT: case SETTING_NO_SLOWMO_ASSISTS:value=assist_setting_value(&state,id,formatted,80);arrows=1;break;
                case SETTING_BLOOD_GORE:{static const wchar_t *gl[]={L"Off (Clean)",L"Low",L"Normal",L"Heavy",L"Brutal"};value=gl[(state.blood_gore_level>=0&&state.blood_gore_level<=4)?state.blood_gore_level:2];arrows=1;break;}
                case SETTING_NO_DOCTOR_STOPPAGE:toggle=state.no_doctor_stoppage;break;
                case SETTING_HIDE_GAME_HUD:toggle=state.hide_game_hud;break;
                case SETTING_FIGHT_SPEED:{static const wchar_t *fs[]={L"0.50x Slow-Mo",L"0.75x Tactical",L"1.0x Normal",L"1.25x Fast",L"1.50x Turbo"};value=fs[(state.fight_speed>=0&&state.fight_speed<=4)?state.fight_speed:2];arrows=1;break;}
                case SETTING_REF_STOPPAGE:{static const wchar_t *rs[]={L"Normal",L"Late (Yamasaki)",L"Disabled (No Stop)"};value=rs[(state.ref_stoppage_mode>=0&&state.ref_stoppage_mode<=2)?state.ref_stoppage_mode:0];arrows=1;break;}
                case SETTING_FIGHT_RULESET:{static const wchar_t *fr[]={L"Normal",L"Bare-Knuckle",L"Glass Cannon",L"Iron Chin",L"Rampage Slams"};value=fr[(state.fight_ruleset>=0&&state.fight_ruleset<=4)?state.fight_ruleset:0];arrows=1;break;}
                case SETTING_AI_STYLE:{static const wchar_t *ai[]={L"Normal",L"Stand & Bang",L"Brawler",L"Dagestani",L"Sub Hunter"};value=ai[(state.ai_fight_style>=0&&state.ai_fight_style<=4)?state.ai_fight_style:0];arrows=1;break;}
                case SETTING_BROADCAST_FOV:{static const wchar_t *bf[]={L"Default",L"Cinematic (-8\x00B0)",L"Wide (+10\x00B0)",L"Ultra-Wide (+20\x00B0)",L"Max (+30\x00B0)"};value=bf[(state.broadcast_fov>=0&&state.broadcast_fov<=4)?state.broadcast_fov:0];arrows=1;break;}
                case SETTING_HIDE_REFEREE:toggle=state.hide_referee;break;
                case SETTING_AVATAR_ALWAYS:toggle=state.avatar_mode==2;break;
                case SETTING_UI_STYLE:value=menu_is_modern_ui(state.layout_style)?L"Modern":L"Classic";arrows=1;break;
                case SETTING_MASTER_PRESET:value=master_preset_names[state.master_preset];arrows=1;break;
                case SETTING_LAYOUT_STYLE:value=layout_style_names[state.layout_style];arrows=1;break;
                case SETTING_BACKDROP_STYLE:value=state.backdrop_style==BACKDROP_GLASS?L"Glass":L"Opaque";arrows=1;break;
                case SETTING_SCRIM_MODE:{static const wchar_t *m[]={L"Off",L"Full Screen",L"Top Half"};value=m[state.scrim_mode>=0&&state.scrim_mode<=2?state.scrim_mode:1];arrows=1;break;}
                case SETTING_SCRIM_OPACITY:{static wchar_t opbuf[16];swprintf(opbuf,16,L"%d%%",state.scrim_opacity>=0&&state.scrim_opacity<=85?state.scrim_opacity:20);value=opbuf;arrows=1;break;}
                case SETTING_SCRIM_PRESET:{static const wchar_t *p[]={L"Octagon Arena",L"Fight Night",L"Championship Gold",L"Carbon Mesh",L"Pure Black"};value=p[state.scrim_preset>=0&&state.scrim_preset<5?state.scrim_preset:0];arrows=1;break;}
                case SETTING_THEME:value=theme_choices[bindings.theme_choice];break;
                case SETTING_EXPERIMENTAL:value=L"Open";break;
                case SETTING_BACK:value=L"Back";break;
                default:value=L"Open";break;
            }
#ifdef UFC4_OVERLAY
            if(id==SETTING_LAUNCHER||id==SETTING_AVATAR_REPAIR||id==SETTING_AVATAR_ALWAYS||id==SETTING_DECISION_REPLAY||id==SETTING_INSTANT_REPLAY||id==SETTING_NO_SLOWMO_ASSISTS||id==SETTING_ASSIST_TEST_PRESET||id==SETTING_ASSIST_SPEED_PERCENT||id==SETTING_ASSIST_DURATION_PERCENT||id==SETTING_BLOOD_GORE||id==SETTING_NO_DOCTOR_STOPPAGE||id==SETTING_HIDE_GAME_HUD||id==SETTING_FIGHT_SPEED||id==SETTING_REF_STOPPAGE||id==SETTING_FIGHT_RULESET||id==SETTING_REMOVE_GLOVES||id==SETTING_AI_STYLE||id==SETTING_BROADCAST_FOV||id==SETTING_HIDE_REFEREE||id==SETTING_STARTUP_PATCH||id==SETTING_UPDATE||id==SETTING_DIAGNOSTICS){value=L"Unavailable";toggle=-1;arrows=0;}
#endif
            if(toggle>=0)toggle_switch(dc,control,toggle,focused);
            else if(menu_setting_page(state.page)&&id==SETTING_SCRIM_OPACITY){
                int op=(state.scrim_opacity>=0&&state.scrim_opacity<=85)?state.scrim_opacity:20;
                wchar_t opb[16];swprintf(opb,16,L"%d%%",op);
                RECT vr={control.left,control.top,control.left+44,control.bottom};
                text(dc,font_small,opb,vr,focused?RGB(255,255,255):paint_theme.accent,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
                int tr_l=control.left+48,tr_r=control.right-10,tr_cy=(control.top+control.bottom)/2;
                RECT track={tr_l,tr_cy-3,tr_r,tr_cy+3};HBRUSH tb=CreateSolidBrush(RGB(32,38,52));FillRect(dc,&track,tb);DeleteObject(tb);
                int fill_w=(tr_r-tr_l)*op/85;
                if(fill_w>0){RECT fr={tr_l,tr_cy-3,tr_l+fill_w,tr_cy+3};HBRUSH fb=CreateSolidBrush(paint_theme.accent);FillRect(dc,&fr,fb);DeleteObject(fb);}
                int bx=tr_l+fill_w,rad=focused?7:5;
                HBRUSH bb=CreateSolidBrush(RGB(255,255,255));HPEN bp=CreatePen(PS_SOLID,focused?2:1,paint_theme.accent);
                HGDIOBJ ob2=SelectObject(dc,bb),op2=SelectObject(dc,bp);Ellipse(dc,bx-rad,tr_cy-rad,bx+rad,tr_cy+rad);
                SelectObject(dc,ob2);SelectObject(dc,op2);DeleteObject(bb);DeleteObject(bp);
            }
            else value_chip(dc,control,value?value:L"Open",focused,arrows);
        }
        RECT foot={48,r.bottom-58,r.right-48,r.bottom-24};
        draw_modern_footer(dc,foot,&state,&paint_theme,bindings.box_style,ps,message[0]?message:(conflict?L"Game Bar active":L""),1);
        return;
    }
    if(menu_modern_welcome_page(&state)){
        RECT panel={24,16,r.right-24,r.bottom-16};
        row_surface(dc,panel,bindings.box_style,bindings.box_style==3?22:12,paint_theme.surface,paint_theme.border);
        RECT eyebrow={50,30,r.right-50,54},title_box={50,53,r.right-50,100},intro={50,101,r.right-50,129};
        text(dc,font_stat_label,L"FIRST RUN",eyebrow,paint_theme.accent,DT_LEFT|DT_SINGLELINE);
        text(dc,font_title,OVERLAY_APP_TITLE,title_box,paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_small,L"Review the active defaults and your game compatibility.",intro,paint_theme.muted,DT_LEFT|DT_SINGLELINE);
        const wchar_t *names[]={L"Skip intros",L"Suppress online notices",L"Guide button opens overlay",L"Launch " OVERLAY_GAME_NAME L" after PC restart"};
        const int enabled[]={state.skip_splashes,state.suppress_online_notices,menu_guide_enabled(&state),menu_auto_launch(&state)};
        RECT section={50,145,r.right-50,171};text(dc,font_stat_label,L"CURRENT SETTINGS",section,paint_theme.accent,DT_LEFT|DT_SINGLELINE);
        for(int i=0;i<4;++i){int y=176+i*47;RECT box={48,y,r.right-48,y+41};row_surface(dc,box,bindings.box_style,bindings.box_style==3?19:7,RGB(15,20,28),paint_theme.border);RECT label={box.left+18,y+4,box.right-100,y+37},value={box.right-83,y+4,box.right-18,y+37};text(dc,font_main,names[i],label,paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE);text(dc,font_small,enabled[i]?L"On":L"Off",value,enabled[i]?paint_theme.accent:paint_theme.muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        RECT compatibility={50,373,r.right-50,398};text(dc,font_stat_label,L"GAME & CHEAT COMPATIBILITY",compatibility,paint_theme.accent,DT_LEFT|DT_SINGLELINE);
        RECT version={48,405,r.right-48,447};row_surface(dc,version,bindings.box_style,bindings.box_style==3?19:7,RGB(15,20,28),paint_theme.border);RECT version_label={66,409,r.right-235,443},version_value={r.right-226,409,r.right-66,443};text(dc,font_main,L"Installed " OVERLAY_GAME_NAME,version_label,paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE);text(dc,font_small,installed_game_version.known?installed_game_version.label:L"Unknown",version_value,installed_game_version.older_than_01006?RGB(255,196,94):paint_theme.accent,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
        RECT advice_box={48,454,r.right-48,500},advice={65,460,r.right-65,494};row_surface(dc,advice_box,bindings.box_style,bindings.box_style==3?18:7,RGB(45,39,25),RGB(158,121,53));
#ifdef UFC4_OVERLAY
        const wchar_t *advice_text=L"UFC 4 v28.00 overlay: Live cheats & fight reports active; Career/Photo coming soon.";
#else
        const wchar_t *advice_text=installed_game_version.older_than_01006?L"Cheats may fail. Update UFC 6 to v01.006 or newer.":installed_game_version.known?L"Cheats target v01.006; older versions may not work.":L"Cheat support unknown. UFC 6 v01.006 is recommended.";
#endif
        text(dc,font_small,advice_text,advice,RGB(255,207,105),DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        RECT button={48,521,r.right-48,565};row_surface(dc,button,bindings.box_style,bindings.box_style==3?18:7,paint_theme.focus,paint_theme.focus_border);RECT button_text={68,525,r.right-68,561};text(dc,font_main,L"Continue to overlay",button_text,paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        RECT foot={48,r.bottom-58,r.right-48,r.bottom-24};
        draw_modern_footer(dc,foot,&state,&paint_theme,bindings.box_style,ps,L"Continue",1);
        return;
    }
    if(menu_modern_dialog_page(&state)){
        const wchar_t *heading=state.page==PAGE_LOBBY_ACCOUNT?L"Parsectagon account":state.page==PAGE_AVATAR_REPAIR?L"Fix career avatar":state.page==PAGE_AVATAR_ALWAYS?L"Image readback always on":state.page==PAGE_STARTUP_CONFIRM?(state.startup_patch_enable?L"Enable startup bypass?":L"Restore startup screens?"):state.page==PAGE_PERFORMANCE_RESTART?L"Save and restart?":state.page==PAGE_PERFORMANCE_DISCARD?L"Discard edits?":state.page==PAGE_GAME_ICONS_CONFIRM?(state.game_icons_style==0?L"Apply Xbox icons?":state.game_icons_style==1?L"Apply keyboard icons?":L"Restore PlayStation icons?"):state.page==PAGE_CAREER_ADD?(state.career_kind==CAREER_MOVES?L"Max all learned moves?":state.career_kind==CAREER_GRADES?L"Set all grades to A?":state.career_kind==CAREER_DAYS?L"Refill training days?":state.career_kind==CAREER_FITNESS?L"Restore fitness?":state.career_kind==0?L"Add money?":L"Add skill points?"):state.page==PAGE_SCREENSHOT?L"Screenshot saved":state.page==PAGE_RESET?L"Reset settings?":state.page==PAGE_RESTART?L"Restart game?":state.page==PAGE_QUIT?L"Quit game?":state.page==PAGE_REBOOT?(state.shutdown_countdown?L"Restarting PC":L"Restart PC?"):(state.shutdown_countdown?L"Shutting down PC":L"Shut down PC?");
        const wchar_t *description=state.page==PAGE_LOBBY_ACCOUNT?L"Link in your browser. Only fight reports can be uploaded.":state.page==PAGE_AVATAR_REPAIR?L"Rebuild a striped Saved Careers portrait.":state.page==PAGE_AVATAR_ALWAYS?L"Experimental image readback; a restart is required.":state.page==PAGE_STARTUP_CONFIRM?L"Save your progress before the game restarts.":state.page==PAGE_PERFORMANCE_RESTART?L"Save graphics settings and relaunch through PORTHEON.":state.page==PAGE_PERFORMANCE_DISCARD?L"Keep editing or discard unsaved graphics changes.":state.page==PAGE_GAME_ICONS_CONFIRM?L"The game will close and relaunch through your launcher.":state.page==PAGE_CAREER_ADD?L"This change applies once and is included in normal game saves.":state.page==PAGE_SCREENSHOT?L"The capture is saved in your Windows Screenshots folder.":state.page==PAGE_RESET?L"Restore overlay and launcher defaults.":state.page==PAGE_RESTART?L"Close this session and use the saved launcher settings.":state.page==PAGE_QUIT?L"Close " OVERLAY_GAME_NAME L" normally through your launcher.":state.page==PAGE_REBOOT?(menu_auto_launch(&state)?L"Game auto-launch: On. Change it in Settings.":L"Game auto-launch: Off. Change it in Settings."):L"Close the game and turn off this PC.";
        RECT panel={24,16,r.right-24,r.bottom-16};
        row_surface(dc,panel,bindings.box_style,bindings.box_style==3?22:12,paint_theme.surface,paint_theme.border);
        RECT eyebrow={50,30,r.right-50,54},title_box={50,52,r.right-50,96},info={50,97,r.right-50,123};
        text(dc,font_stat_label,L"PARSECTAGON OVERLAY  /  CONFIRMATION",eyebrow,paint_theme.accent,DT_LEFT|DT_SINGLELINE);
        text(dc,font_title,heading,title_box,paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        text(dc,font_small,description,info,paint_theme.muted,DT_LEFT|DT_SINGLELINE|DT_END_ELLIPSIS);
        wchar_t detail[256]=L"",detail2[256]=L"";
        if(state.page==PAGE_LOBBY_ACCOUNT){
            if(lobby.account_status==2)swprintf(detail,256,L"Linked fighter: %ls  ·  %ls",lobby.account_name[0]?lobby.account_name:L"Fighter",lobby.account_rank[0]?lobby.account_rank:L"Unranked");
            else if(lobby.account_status==1)swprintf(detail,256,L"Waiting for browser approval  ·  Code %ls",lobby.account_code[0]?lobby.account_code:L"...");
            else if(lobby.account_status<0)swprintf(detail,256,L"Link failed: %ls",lobby.account_error[0]?lobby.account_error:L"Check the browser and server URL.");
            else wcscpy(detail,L"This PC is not linked to a Parsectagon fighter.");
            wcscpy(detail2,L"Upload-only key. Your password stays in the browser.");
        }else if(state.page==PAGE_AVATAR_REPAIR||state.page==PAGE_AVATAR_ALWAYS){
            const wchar_t *steps[4];
            if(state.page==PAGE_AVATAR_ALWAYS){steps[0]=L"Read back GPU images on every game launch.";steps[1]=L"Untested in long gameplay; performance may drop.";steps[2]=(southpaw_input_is_host()?L"Applies to the UFC 6 entry in Southpaw settings.":L"Applies to both PORTHEON UFC 6 engines.");steps[3]=L"Restart to apply; Off restores your prior setting.";}
            else if(state.avatar_mode==1){steps[0]=L"Image readback is On for this repair session.";steps[1]=L"Open Edit Appearance; save without changes.";steps[2]=L"Check the portrait in Saved Careers.";steps[3]=L"Finish restores settings and restarts UFC 6.";}
            else if(state.avatar_mode==2){steps[0]=L"Image readback is already always On.";steps[1]=L"Open Edit Appearance; save without changes.";steps[2]=L"Check the portrait in Saved Careers.";steps[3]=L"Use the switch to turn readback Off later.";}
            else{steps[0]=L"Save your game progress before starting.";steps[1]=L"Restart UFC 6 with image readback On.";steps[2]=L"Open Edit Appearance; save without changes.";steps[3]=L"Return here; Finish restores settings and restarts.";}
            for(int i=0;i<4;++i){RECT step={56,142+i*30,r.right-56,170+i*30};text(dc,font_small,steps[i],step,i==1&&state.page==PAGE_AVATAR_ALWAYS?RGB(245,190,88):paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
        }else if(state.page==PAGE_SCREENSHOT){swprintf(detail,256,L"Saved file: %ls",filename);}
        else if(state.page==PAGE_CAREER_ADD){wchar_t amount[32],balance[32];int kind=state.career_kind;format_number((kind==CAREER_GRADES||kind==CAREER_MOVES)?0:kind==CAREER_DAYS?7:kind==CAREER_FITNESS?100:menu_career_amount(&state,kind),amount);format_number((kind==CAREER_GRADES||kind==CAREER_MOVES)?0:kind==CAREER_DAYS?career_state.training_days:kind==CAREER_FITNESS?career_state.fitness/100:career_state.balance[kind],balance);swprintf(detail,256,kind==CAREER_MOVES?L"Upgrade %ls to 5★":kind==CAREER_GRADES?L"Set every sparring challenge pack to Grade A":kind==CAREER_DAYS?L"Restore 7 days in this training week":kind==CAREER_FITNESS?L"Set this career fighter to 100%% fitness":kind==0?L"Add $%ls to this career":L"Add %ls skill points to this career",kind==CAREER_MOVES?move_group_label(state.move_group_index):amount);swprintf(detail2,256,kind==CAREER_MOVES?L"Unlearned slots stay untouched. Save normally.":kind==CAREER_GRADES?L"Includes unattempted packs. Save normally.":kind==CAREER_DAYS?L"Current training days: %ls":kind==CAREER_FITNESS?L"Current fitness: %ls%%":kind==0?L"Current balance: $%ls":L"Current skill points: %ls",balance);}
        else if(state.page==PAGE_RESET){wcscpy(detail,L"Windows Game Bar preference and screenshots are kept.");}
        else if(state.page==PAGE_STARTUP_CONFIRM){wcscpy(detail,state.startup_patch_enable?L"No image matching or button presses are needed.":L"Restore the original title and offline-warning scripts.");wcscpy(detail2,L"Original scripts are backed up and verified locally.");}
        else if(state.page==PAGE_GAME_ICONS_CONFIRM){wcscpy(detail,state.game_icons_style==0?L"Use Xbox prompts throughout the game.":state.game_icons_style==1?L"Use selected keyboard and mouse bindings.":L"Restore original PlayStation prompts.");wcscpy(detail2,state.game_icons_style==2?L"Uses your verified local restore backup.":L"Original artwork is backed up first.");}
        else if(state.page==PAGE_PERFORMANCE_RESTART){wcscpy(detail,L"Save your game progress first. Settings apply at startup.");}
        else if(state.page==PAGE_PERFORMANCE_DISCARD){wcscpy(detail,L"Discarding keeps settings currently saved in PORTHEON.");}
        else if(state.page==PAGE_REBOOT||state.page==PAGE_SHUTDOWN){if(state.shutdown_countdown)swprintf(detail,256,L"%d seconds to cancel",state.shutdown_seconds);else wcscpy(detail,L"Hold the confirm button for three seconds. A ten-second cancel window follows.");}
        else if(state.page==PAGE_RESTART||state.page==PAGE_QUIT){wcscpy(detail,L"Unsaved game progress may be lost.");}
        if(detail[0]){RECT line={56,152,r.right-56,184};text(dc,font_main,detail,line,state.page==PAGE_REBOOT||state.page==PAGE_SHUTDOWN||state.page==PAGE_LOBBY_ACCOUNT?paint_theme.accent:paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
        if(detail2[0]){RECT line={56,192,r.right-56,222};text(dc,font_small,detail2,line,paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
        if(menu_power_page(&state)&&state.shutdown_holding){RECT track={56,256,r.right-56,265};HBRUSH background=CreateSolidBrush(paint_theme.border);FillRect(dc,&track,background);DeleteObject(background);RECT fill=track;fill.right=fill.left+(fill.right-fill.left)*state.shutdown_progress/3000;HBRUSH accent=CreateSolidBrush(paint_theme.accent);FillRect(dc,&fill,accent);DeleteObject(accent);}
        int rows=menu_rows(&state);
        for(int i=0;i<rows;++i){const wchar_t *label=state.page==PAGE_STARTUP_CONFIRM?(i==0?L"Cancel":state.startup_patch_enable?L"Enable and restart game":L"Restore and restart game"):state.page==PAGE_LOBBY_ACCOUNT?lobby_account_labels[i]:state.page==PAGE_AVATAR_REPAIR?avatar_repair_labels[i]:state.page==PAGE_AVATAR_ALWAYS?avatar_always_labels[i]:state.page==PAGE_PERFORMANCE_RESTART?performance_restart[i]:state.page==PAGE_PERFORMANCE_DISCARD?performance_discard[i]:state.page==PAGE_GAME_ICONS_CONFIRM?game_icons_confirm_labels[i]:state.page==PAGE_CAREER_ADD?career_labels[i]:state.page==PAGE_SCREENSHOT?screenshot_labels[i]:state.page==PAGE_RESET?reset_labels[i]:state.page==PAGE_QUIT?quit_labels[i]:menu_power_page(&state)?shutdown_labels[i]:restart_labels[i];int top=304+i*50,focused=i==state.selection;RECT row={48,top,r.right-48,top+44};row_surface(dc,row,bindings.box_style,bindings.box_style==3?18:7,focused?paint_theme.focus:RGB(15,20,28),focused?paint_theme.focus_border:paint_theme.border);if(focused){RECT marker={row.left+1,top+7,row.left+4,top+37};HBRUSH b=CreateSolidBrush(paint_theme.accent);FillRect(dc,&marker,b);DeleteObject(b);}RECT text_box={row.left+20,top+2,row.right-20,top+42};text(dc,font_main,label,text_box,focused?paint_theme.text:paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
        RECT foot={48,r.bottom-58,r.right-48,r.bottom-24};
        draw_modern_footer(dc,foot,&state,&paint_theme,bindings.box_style,ps,message[0]?message:(conflict?L"Game Bar active":L""),1);
        return;
    }
    if(state.page==PAGE_AVATAR_REPAIR||state.page==PAGE_AVATAR_ALWAYS){
        const wchar_t *steps[4];
        if(state.page==PAGE_AVATAR_ALWAYS){
            steps[0]=L"Read back GPU images on every game launch.";
            steps[1]=L"Untested in long gameplay; performance may drop.";
            steps[2]=(southpaw_input_is_host()?L"Applies to the UFC 6 entry in Southpaw settings.":L"Applies to both PORTHEON UFC 6 engines.");
            steps[3]=L"Restart to apply; Off restores your prior setting.";
        }else if(state.avatar_mode==1){
            steps[0]=L"Image readback is On for this repair session.";
            steps[1]=L"Open Edit Appearance; save without changes.";
            steps[2]=L"Check the portrait in Saved Careers.";
            steps[3]=L"Finish restores settings and restarts UFC 6.";
        }else if(state.avatar_mode==2){
            steps[0]=L"Image readback is already always On.";
            steps[1]=L"Open Edit Appearance; save without changes.";
            steps[2]=L"Check the portrait in Saved Careers.";
            steps[3]=L"Use the switch to turn readback Off later.";
        }else{
            steps[0]=L"Save your game progress before starting.";
            steps[1]=L"Restart UFC 6 with image readback On.";
            steps[2]=L"Open Edit Appearance; save without changes.";
            steps[3]=L"Return here; Finish restores settings and restarts.";
        }
        for(int i=0;i<4;++i){RECT box={49,92+i*24,527,116+i*24};
            text(dc,font_small,steps[i],box,i==1&&state.page==PAGE_AVATAR_ALWAYS?RGB(245,190,88):paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
    }
    int first=menu_first_row(&state);
    for(int i=0;i<menu_rows(&state);++i) {
        if(menu_scroll_page(state.page)&&(i<first||i>=first+menu_visible_rows(&state)))continue;
        int gi=menu_setting_id(state.page,i);
        int top,height;row_geometry(state.page,i,first,state.lobby_room_count,lobby_grid_columns(&state),lobby_visible_rooms(&state),state.online_takeover,&top,&height);
        RECT row={36,top,r.right-36,top+height};
        int focused=i==selection;
        int danger=(state.page==PAGE_MAIN&&(i==MAIN_QUIT||i==MAIN_REBOOT||i==MAIN_SHUTDOWN))||(menu_power_page(&state)&&i==1);
        RECT surface=row;
        row_surface(dc,surface,bindings.box_style,bindings.box_style==1?0:bindings.box_style==3?height:10,focused?(danger?RGB(54,35,41):paint_theme.focus):(bindings.box_style==2?paint_theme.background:paint_theme.surface),focused?(danger?RGB(173,98,106):paint_theme.focus_border):paint_theme.border);
        if(focused){RECT accent={37,top+6,40,top+height-6};HBRUSH mark=CreateSolidBrush(danger?RGB(245,143,150):paint_theme.accent);FillRect(dc,&accent,mark);DeleteObject(mark);}
        COLORREF color=ufc4_row_unavailable(state.page,i,gi)?paint_theme.muted:(focused?RGB(244,250,246):danger?RGB(227,159,165):paint_theme.text);
        RECT control=row;
        row.left+=18;
        RECT label_row=row;
        if(state.page==PAGE_MAIN&&i==MAIN_LOBBY)label_row.left+=27;
        if(state.page==PAGE_MAIN&&i==MAIN_REBOOT)label_row.right=330;
        if(menu_setting_page(state.page)&&gi==SETTING_SHORTCUT)label_row.right=280;
        else if(menu_setting_page(state.page)&&(gi==SETTING_ICONS||gi==SETTING_SCALE||gi==SETTING_ACCESS||gi==SETTING_FONT||gi==SETTING_BOX_STYLE||gi==SETTING_WINDOW_SIZE||gi==SETTING_UI_STYLE||gi==SETTING_MASTER_PRESET||gi==SETTING_LAYOUT_STYLE||gi==SETTING_BACKDROP_STYLE||gi==SETTING_SCRIM_MODE||gi==SETTING_SCRIM_OPACITY||gi==SETTING_SCRIM_PRESET))label_row.right=345;
        else if((menu_setting_page(state.page)&&(gi==SETTING_UNLOCK_DLC||gi==SETTING_REPLACE_ONLINE||gi==SETTING_SCREENSHOT_UI||gi==SETTING_INSTANT_REPLAY||gi==SETTING_NO_SLOWMO_ASSISTS||gi==SETTING_ASSIST_TEST_PRESET||gi==SETTING_ASSIST_SPEED_PERCENT||gi==SETTING_ASSIST_DURATION_PERCENT||gi==SETTING_BLOOD_GORE||gi==SETTING_NO_DOCTOR_STOPPAGE||gi==SETTING_HIDE_GAME_HUD||gi==SETTING_FIGHT_SPEED||gi==SETTING_REF_STOPPAGE||gi==SETTING_FIGHT_RULESET||gi==SETTING_REMOVE_GLOVES||gi==SETTING_AI_STYLE||gi==SETTING_BROADCAST_FOV||gi==SETTING_HIDE_REFEREE||gi==SETTING_AVATAR_ALWAYS||gi==SETTING_STARTUP_POPUPS||gi==SETTING_SKIP_SPLASHES||gi==SETTING_SUPPRESS_ONLINE_NOTICES||gi==SETTING_AUTO_LAUNCH||gi==SETTING_AUTO_ICONS||gi==SETTING_GUIDE||gi==SETTING_GAMEBAR))||(state.page==PAGE_CHEATS&&(i<2||i==7)))label_row.right=410;
        else if(state.page==PAGE_CHEATS&&(i==2||i==3||i==4||i==8))label_row.right=300;
        if(state.page==PAGE_KEYBINDS&&i<BIND_COUNT)label_row.right=285;
        if(state.page==PAGE_BINDING&&i<2)label_row.right=280;
        if(state.page==PAGE_PHOTO_EFFECTS||state.page==PAGE_PHOTO_WATERMARK)label_row.right=300;
        wchar_t lobby_label[160]={0};
        if(state.page==PAGE_LOBBY){
            if(i==0)wcscpy(lobby_label,L"Open fight lobby in browser");
            else if(i<=lobby.room_count)lstrcpynW(lobby_label,lobby.rooms[i-1].title,160);
            else wcscpy(lobby_label,i==state.lobby_room_count+1?L"Refresh rooms":L"Back");
            if(i>0&&i<=lobby.room_count)label_row.right=r.right-245;
        }
        static const int main_binding[]={-1,BIND_SCREENSHOT,BIND_RESTART,BIND_CHEATS,BIND_PHOTO,-1,BIND_SETTINGS,BIND_QUIT,BIND_REBOOT,BIND_SHUTDOWN};
        int bound=state.page==PAGE_MAIN?main_binding[i]:state.page==PAGE_CHEATS&&i==10?BIND_BACKUP:-1;
        int has_binding=bound>=0&&(bindings.actions[bound].key||bindings.actions[bound].pad);
        if(state.page==PAGE_PERFORMANCE&&i<PERF_SAVE)label_row.right=i==PERF_SCALE?300:410;
        if(has_binding)label_row.right=300;
        if(state.page==PAGE_MAIN&&bindings.font_size==20){--label_row.top;++label_row.bottom;}
        if(state.page==PAGE_LOBBY&&i>0&&i<=lobby.room_count){
            LobbyRoom *room=&lobby.rooms[i-1];wchar_t detail[256];
            swprintf(detail,256,L"%ls   ·   %ls   ·   %ls   ·   %dW %dL",room->host,room->region,room->mode,room->wins,room->losses);
            RECT presence={row.left-14,top+12,row.left-7,top+19};HBRUSH dot=CreateSolidBrush(RGB(112,208,154));FillRect(dc,&presence,dot);DeleteObject(dot);
            RECT heading={row.left,top+4,r.right-250,top+30},meta={row.left,top+30,r.right-250,top+53};
            text(dc,font_main,lobby_label,heading,color,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
            text(dc,font_small,detail,meta,focused?RGB(209,226,215):paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
            lobby_rank_badge(dc,control,room,focused);
        }
        else text(dc,font_main,state.page==PAGE_LOBBY?lobby_label:state.page==PAGE_LOBBY_ACCOUNT?lobby_account_labels[i]:state.page==PAGE_AVATAR_REPAIR?avatar_repair_labels[i]:state.page==PAGE_AVATAR_ALWAYS?avatar_always_labels[i]:state.page==PAGE_WELCOME?welcome_labels[i]:state.page==PAGE_PERFORMANCE?performance_labels[i]:state.page==PAGE_PERFORMANCE_RESTART?performance_restart[i]:state.page==PAGE_PERFORMANCE_DISCARD?performance_discard[i]:state.page==PAGE_PHOTO_EFFECTS?effect_labels[i]:state.page==PAGE_PHOTO_WATERMARK?mark_labels[i]:state.page==PAGE_PHOTO?photo_labels[i]:state.page==PAGE_PHOTO_CONTROLS?photo_control_labels[i]:state.page==PAGE_SETTINGS_HOME?category_labels[i]:state.page==PAGE_KEYBINDS?(i==BIND_COUNT?L"Back":binding_names[i]):state.page==PAGE_BINDING?binding_labels[i]:state.page==PAGE_THEME?theme_choices[i]:state.page==PAGE_QUIT?quit_labels[i]:state.page==PAGE_BACKUPS?backup_labels[i]:state.page==PAGE_STARTUP?startup_labels[i]:state.page==PAGE_STARTUP_CONFIRM?game_icons_confirm_labels[i]:state.page==PAGE_GAME_ICONS?game_icons_labels[i]:state.page==PAGE_GAME_ICONS_CONFIRM?game_icons_confirm_labels[i]:state.page==PAGE_CHEATS?cheat_labels[i]:state.page==PAGE_MAIN?main_labels[i]:menu_setting_page(state.page)?setting_labels[gi]:state.page==PAGE_SCREENSHOT?screenshot_labels[i]:state.page==PAGE_RESET?reset_labels[i]:state.page==PAGE_CAREER_ADD?career_labels[i]:menu_power_page(&state)?shutdown_labels[i]:restart_labels[i],label_row,color,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        if(state.page==PAGE_MAIN&&i==MAIN_LOBBY){
            lobby_brand_mark_draw(dc,control.left+7,top+1);
            RECT badge={control.right-150,top+3,control.right-22,top+height-3};
            rounded_box(dc,badge,6,RGB(54,43,31),RGB(162,116,60));
            text(dc,font_stat_label,L"CLOSED BETA",badge,RGB(255,201,121),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }
        if(has_binding)binding_chip(dc,control,&bindings.actions[bound],focused,ps,0,bound==BIND_REBOOT?(menu_auto_launch(&state)?L"Auto: On":L"Auto: Off"):NULL);
        if(state.page==PAGE_PERFORMANCE&&i<PERF_SAVE){
            if(!state.performance_available)value_chip(dc,control,L"Unavailable",focused,0);
            else if(i<PERF_SCALE){const int flags[]={state.performance.crowd_off,state.performance.particles_off,state.performance.dof_off,state.performance.drs_off};toggle_switch(dc,control,!flags[i],focused);}
            else{wchar_t scale[64];if(state.performance.render_scale)swprintf(scale,64,L"%d%%",state.performance.render_scale);else wcscpy(scale,L"Launcher default");value_chip(dc,control,scale,focused,1);}
        }
        if(state.page==PAGE_PHOTO_EFFECTS&&i<FX_RESET){wchar_t value[64];photo_effect_value(&state.effects,i,value,64);value_chip(dc,control,value,focused,1);}
        if(state.page==PAGE_PHOTO_WATERMARK&&i<MARK_BACK){wchar_t value[64];PhotoEffects *p=&state.effects;
            if(i==MARK_ENABLED)toggle_switch(dc,control,p->watermark&&p->name[0],focused);
            else value_chip(dc,control,photo_mark_value(p,i,value,64),focused,i!=MARK_NAME);}
        if(state.page==PAGE_PHOTO&&i==2)toggle_switch(dc,control,state.photo_hud,focused);
        if(state.page==PAGE_PHOTO&&i==3)toggle_switch(dc,control,state.photo_cage,focused);
        if(state.page==PAGE_PHOTO&&i==4)toggle_switch(dc,control,!state.photo_help_hidden,focused);
        if(state.page==PAGE_PHOTO&&i==1)toggle_switch(dc,control,state.photo_frozen,focused);
        if(state.page==PAGE_PHOTO&&i==0)value_chip(dc,control,state.photo_active?L"Active":L"Off",focused,0);
        if(state.page==PAGE_PHOTO&&i==11)value_chip(dc,control,menu_photo_speed_label(state.photo_speed),focused,1);
        if(state.page==PAGE_PHOTO_CONTROLS&&i==8)controller_artwork_draw(dc,control.right-44,control.top+2,26,26,PAD_UP,ps);
        if(state.page==PAGE_PHOTO_CONTROLS&&i>=4&&i<=7){const uint32_t icons[]={PAD_A,0x8000,0x1000,PAD_B};controller_artwork_draw(dc,control.right-44,control.top+2,26,26,icons[i-4],ps);}
        if(state.page==PAGE_KEYBINDS&&i<BIND_COUNT)binding_chip(dc,control,&bindings.actions[i],focused,ps,i==BIND_OPEN,NULL);
        if(state.page==PAGE_BINDING&&i<2){
            if(state.capturing)value_chip(dc,control,L"Recording...",focused,0);
            else if(i==0){wchar_t label[100];binding_key_label(bindings.actions[state.binding_action].key,label,100);value_chip(dc,control,label,focused,0);}
            else{ActionBinding chord={.pad=bindings.actions[state.binding_action].pad};binding_chip(dc,control,&chord,focused,ps,0,NULL);}
        }
        if(state.page==PAGE_THEME&&i<6&&i==bindings.theme_choice)value_chip(dc,control,i==0?paint_theme.name:L"Selected",focused,0);
#ifdef UFC4_OVERLAY
        if(state.page==PAGE_CHEATS&&i==3)toggle_switch(dc,control,state.unlock_dlc,focused);
        if(state.page==PAGE_CHEATS&&i==2)value_chip(dc,control,ko_state==1?L"Armed / Cancel":L"Arm",focused,0);
        if(state.page==PAGE_CHEATS&&i<2)toggle_switch(dc,control,cheat_enabled[i],focused);
#else
        if(state.page==PAGE_CHEATS&&i==8){wchar_t factor[32];int multiplier=menu_training_multiplier(&state);swprintf(factor,32,multiplier==1?L"1x (Off)":L"%dx",multiplier);value_chip(dc,control,factor,focused,1);}
        if(state.page==PAGE_CHEATS&&i==10)value_chip(dc,control,move_group_label(state.move_group_index),focused,1);
        if(state.page==PAGE_CHEATS&&i==11){wchar_t factor[32];int multiplier=menu_move_xp_multiplier(&state);swprintf(factor,32,multiplier==1?L"1x (Off)":L"%dx",multiplier);value_chip(dc,control,factor,focused,1);}
        if(state.page==PAGE_CHEATS&&i==7)toggle_switch(dc,control,career_state.longevity_requested,focused);
        if(state.page==PAGE_CHEATS&&i==2)value_chip(dc,control,ko_state==1?L"Armed / Cancel":L"Arm",focused,0);
        if(state.page==PAGE_CHEATS&&i<2)toggle_switch(dc,control,cheat_enabled[i],focused);
        if(state.page==PAGE_CHEATS&&(i==3||i==4)){
            wchar_t amount[32],value_text[64];format_number(menu_career_amount(&state,i-3),amount);
            int pending=career_state.status==CAREER_PENDING&&career_state.kind==i-3;
            swprintf(value_text,64,pending?L"Pending...":i==3?L"$%ls":L"%ls",amount);
            value_chip(dc,control,value_text,focused,!pending);
        }
#endif
        if(menu_power_page(&state)&&i==1&&state.shutdown_holding){
            wchar_t progress[40];swprintf(progress,40,L"%.1f / 3 s",state.shutdown_progress/1000.0);
            RECT value={330,row.top+5,r.right-55,row.bottom};text(dc,font_small,progress,value,color,DT_RIGHT|DT_SINGLELINE);
            RECT bar={36,top+height-4,36+(r.right-72)*state.shutdown_progress/3000,top+height};
            HBRUSH fill_bar=CreateSolidBrush(RGB(221,246,197));FillRect(dc,&bar,fill_bar);DeleteObject(fill_bar);
        }
        if(state.page==PAGE_MAIN&&i==MAIN_REBOOT&&!has_binding){
            int on=menu_auto_launch(&state),middle=(control.top+control.bottom)/2;
            RECT dot={control.right-145,middle-3,control.right-139,middle+3};
            rounded_box(dc,dot,6,on?RGB(113,211,141):RGB(128,141,157),on?RGB(113,211,141):RGB(128,141,157));
            RECT value={control.right-134,control.top,control.right-14,control.bottom};
            text(dc,font_small,on?L"Auto-launch: On":L"Auto-launch: Off",value,focused?RGB(229,234,242):RGB(168,184,202),DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
        }
        if(menu_setting_page(state.page)&&gi==SETTING_INSTANT_REPLAY)toggle_switch(dc,control,state.instant_replay,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_REMOVE_GLOVES)toggle_switch(dc,control,state.remove_gloves,focused);
        if(menu_setting_page(state.page)&&(gi==SETTING_NO_SLOWMO_ASSISTS||gi==SETTING_ASSIST_TEST_PRESET||gi==SETTING_ASSIST_SPEED_PERCENT||gi==SETTING_ASSIST_DURATION_PERCENT)){wchar_t value[48];text(dc,font_small,assist_setting_value(&state,gi,value,48),control,focused?paint_theme.accent:paint_theme.text,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        if(menu_setting_page(state.page)&&gi==SETTING_BLOOD_GORE){static const wchar_t *gl[]={L"Off",L"Low",L"Normal",L"Heavy",L"Brutal"};text(dc,font_small,gl[(state.blood_gore_level>=0&&state.blood_gore_level<=4)?state.blood_gore_level:2],control,focused?paint_theme.accent:paint_theme.text,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        if(menu_setting_page(state.page)&&gi==SETTING_NO_DOCTOR_STOPPAGE)toggle_switch(dc,control,state.no_doctor_stoppage,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_HIDE_GAME_HUD)toggle_switch(dc,control,state.hide_game_hud,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_FIGHT_SPEED){static const wchar_t *fs[]={L"0.50x",L"0.75x",L"1.0x",L"1.25x",L"1.50x"};text(dc,font_small,fs[(state.fight_speed>=0&&state.fight_speed<=4)?state.fight_speed:2],control,focused?paint_theme.accent:paint_theme.text,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        if(menu_setting_page(state.page)&&gi==SETTING_REF_STOPPAGE){static const wchar_t *rs[]={L"Normal",L"Yamasaki",L"Disabled"};text(dc,font_small,rs[(state.ref_stoppage_mode>=0&&state.ref_stoppage_mode<=2)?state.ref_stoppage_mode:0],control,focused?paint_theme.accent:paint_theme.text,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        if(menu_setting_page(state.page)&&gi==SETTING_FIGHT_RULESET){static const wchar_t *fr[]={L"Normal",L"Bare-Knuckle",L"Glass Cannon",L"Iron Chin",L"Rampage"};text(dc,font_small,fr[(state.fight_ruleset>=0&&state.fight_ruleset<=4)?state.fight_ruleset:0],control,focused?paint_theme.accent:paint_theme.text,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        if(menu_setting_page(state.page)&&gi==SETTING_AI_STYLE){static const wchar_t *ai[]={L"Normal",L"Stand & Bang",L"Brawler",L"Dagestani",L"Sub Hunter"};text(dc,font_small,ai[(state.ai_fight_style>=0&&state.ai_fight_style<=4)?state.ai_fight_style:0],control,focused?paint_theme.accent:paint_theme.text,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        if(menu_setting_page(state.page)&&gi==SETTING_BROADCAST_FOV){static const wchar_t *bf[]={L"Default",L"-8\x00B0",L"+10\x00B0",L"+20\x00B0",L"+30\x00B0"};text(dc,font_small,bf[(state.broadcast_fov>=0&&state.broadcast_fov<=4)?state.broadcast_fov:0],control,focused?paint_theme.accent:paint_theme.text,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        if(menu_setting_page(state.page)&&gi==SETTING_HIDE_REFEREE)toggle_switch(dc,control,state.hide_referee,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_AVATAR_ALWAYS)toggle_switch(dc,control,state.avatar_mode==2,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_DECISION_REPLAY)toggle_switch(dc,control,state.decision_replays,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_REPLACE_ONLINE)toggle_switch(dc,control,state.replace_online_tab,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_UNLOCK_DLC)toggle_switch(dc,control,state.unlock_dlc,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_AUDIO_FOCUS)toggle_switch(dc,control,state.mute_background,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_SCREENSHOT_UI)toggle_switch(dc,control,state.screenshot_include_ui,focused);
        if(menu_setting_page(state.page)&&(gi==SETTING_STARTUP_POPUPS||gi==SETTING_SKIP_SPLASHES||gi==SETTING_SUPPRESS_ONLINE_NOTICES))toggle_switch(dc,control,gi==SETTING_STARTUP_POPUPS?state.startup_popups:gi==SETTING_SKIP_SPLASHES?state.skip_splashes:state.suppress_online_notices,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_AUTO_LAUNCH)toggle_switch(dc,control,menu_auto_launch(&state),focused);
        if(menu_setting_page(state.page)&&gi==SETTING_AUTO_ICONS)toggle_switch(dc,control,state.auto_icons,focused);
        if(menu_setting_page(state.page)&&(gi==SETTING_GUIDE||gi==SETTING_GAMEBAR)){
            if(gi==SETTING_GAMEBAR&&state.gamebar_shortcut<0)value_chip(dc,control,L"Unavailable",focused,0);
            else toggle_switch(dc,control,gi==SETTING_GUIDE?menu_guide_enabled(&state):state.gamebar_shortcut,focused);
        }
        if(menu_setting_page(state.page)&&gi==SETTING_ACCESS)value_chip(dc,control,state.first_player_only?L"Player 1 only":L"Either",focused,1);
        if(menu_setting_page(state.page)&&gi==SETTING_ICONS)value_chip(dc,control,menu_overlay_icons_label(state.playstation_icons),focused,1);
        if(menu_setting_page(state.page)&&gi==SETTING_SHORTCUT){ActionBinding chord={.pad=menu_shortcut(&state)};if(state.capturing)value_chip(dc,control,L"Recording...",focused,0);else binding_chip(dc,control,&chord,focused,ps,0,NULL);}
        if(menu_setting_page(state.page)&&gi==SETTING_FONT){wchar_t size[32];swprintf(size,32,L"%d px",16+state.font_index*2);value_chip(dc,control,size,focused,1);}
        if(menu_setting_page(state.page)&&gi==SETTING_WINDOW_SIZE){const wchar_t *sizes[]={L"Compact (6 rows)",L"Expanded (9 rows)",L"Tall (12 rows)"};value_chip(dc,control,sizes[state.window_size],focused,1);}
        if(menu_setting_page(state.page)&&gi==SETTING_BOX_STYLE){const wchar_t *styles[]={L"Rounded",L"Square",L"Outline",L"Pill",L"Octagon"};value_chip(dc,control,styles[state.box_style],focused,1);}
        if(menu_setting_page(state.page)&&gi==SETTING_UI_STYLE)value_chip(dc,control,menu_is_modern_ui(state.layout_style)?L"Modern":L"Classic",focused,1);
        if(menu_setting_page(state.page)&&gi==SETTING_MASTER_PRESET)value_chip(dc,control,master_preset_names[state.master_preset],focused,1);
        if(menu_setting_page(state.page)&&gi==SETTING_LAYOUT_STYLE){value_chip(dc,control,layout_style_names[state.layout_style],focused,1);}
        if(menu_setting_page(state.page)&&gi==SETTING_BACKDROP_STYLE)value_chip(dc,control,state.backdrop_style==BACKDROP_GLASS?L"Glass":L"Opaque",focused,1);
        if(menu_setting_page(state.page)&&gi==SETTING_SCRIM_MODE){static const wchar_t *m[]={L"Off",L"Full Screen",L"Top Half"};value_chip(dc,control,m[state.scrim_mode>=0&&state.scrim_mode<=2?state.scrim_mode:1],focused,1);}
        if(menu_setting_page(state.page)&&gi==SETTING_SCRIM_OPACITY){wchar_t op[16];swprintf(op,16,L"%d%%",state.scrim_opacity>=0&&state.scrim_opacity<=85?state.scrim_opacity:20);value_chip(dc,control,op,focused,1);}
        if(menu_setting_page(state.page)&&gi==SETTING_SCRIM_PRESET){static const wchar_t *p[]={L"Octagon Arena",L"Fight Night",L"Championship Gold",L"Carbon Mesh",L"Pure Black"};value_chip(dc,control,p[state.scrim_preset>=0&&state.scrim_preset<5?state.scrim_preset:0],focused,1);}
        if(menu_setting_page(state.page)&&gi==SETTING_SCALE){wchar_t scale[40];swprintf(scale,40,L"%d%%",menu_scale(&state));value_chip(dc,control,scale,focused,1);}
        if(state.page==PAGE_STARTUP&&((i==0&&startup_state==GAME_ICONS_XBOX)||(i==1&&startup_state==GAME_ICONS_PS)))value_chip(dc,control,L"Active",focused,0);
        if(state.page==PAGE_GAME_ICONS&&((i==0&&icon_state==GAME_ICONS_XBOX)||(i==1&&icon_state==GAME_ICONS_KEYBOARD)||(i==2&&icon_state==GAME_ICONS_PS)))value_chip(dc,control,L"Active",focused,0);
        int simple=(state.page==PAGE_PERFORMANCE&&i>=PERF_SAVE)||(state.page==PAGE_MAIN&&i!=MAIN_REBOOT&&!has_binding)||(menu_setting_page(state.page)&&(gi==SETTING_LAUNCHER||gi==SETTING_SCREENSHOTS||gi==SETTING_RESET||gi==SETTING_GAME_ICONS||gi==SETTING_STARTUP_PATCH||gi==SETTING_UPDATE||gi==SETTING_DIAGNOSTICS||gi==SETTING_KEYBINDS||gi==SETTING_THEME||gi==SETTING_BACK))||(state.page==PAGE_CHEATS&&i>=5&&i!=7&&i!=8&&i!=10&&i!=11)||state.page==PAGE_BACKUPS;
        if(simple&&!has_binding)arrow_mark(dc,control.right-21,(control.top+control.bottom)/2,1,focused?paint_theme.accent:RGB(112,132,155));
    }
    if(state.page==PAGE_WELCOME){
        RECT heading={38,83,r.right-38,110};
        text(dc,font_small,L"CURRENT SETTINGS",heading,paint_theme.accent,DT_LEFT|DT_SINGLELINE);
        const wchar_t *names[]={L"Skip intros",L"Suppress online notices",L"Guide button opens overlay",L"Launch " OVERLAY_GAME_NAME L" after PC restart"};
        const int enabled[]={state.skip_splashes,state.suppress_online_notices,menu_guide_enabled(&state),menu_auto_launch(&state)};
        for(int i=0;i<4;++i){
            int y=110+i*35;RECT box={36,y,r.right-36,y+31};
            row_surface(dc,box,bindings.box_style,bindings.box_style==3?30:8,paint_theme.surface,paint_theme.border);
            RECT label={53,y+3,r.right-112,y+28},value={r.right-105,y+3,r.right-53,y+28};
            text(dc,font_body,names[i],label,paint_theme.text,DT_LEFT|DT_SINGLELINE|DT_VCENTER);
            text(dc,font_small,enabled[i]?L"On":L"Off",value,enabled[i]?paint_theme.accent:paint_theme.muted,DT_RIGHT|DT_SINGLELINE|DT_VCENTER);
        }
        RECT section={38,260,r.right-38,287};
        text(dc,font_small,L"GAME & CHEAT COMPATIBILITY",section,paint_theme.accent,DT_LEFT|DT_SINGLELINE);
        RECT version_box={36,289,r.right-36,322};
        row_surface(dc,version_box,bindings.box_style,bindings.box_style==3?30:8,paint_theme.surface,paint_theme.border);
        RECT version_label={53,293,r.right-180,318},version_value={r.right-170,293,r.right-53,318};
        text(dc,font_body,L"Installed " OVERLAY_GAME_NAME,version_label,paint_theme.text,DT_LEFT|DT_SINGLELINE|DT_VCENTER);
        text(dc,font_small,installed_game_version.known?installed_game_version.label:L"Unknown",version_value,installed_game_version.older_than_01006?RGB(255,196,94):paint_theme.accent,DT_RIGHT|DT_SINGLELINE|DT_VCENTER);
        RECT advice_box={36,328,r.right-36,361},advice={51,331,r.right-51,358};
        row_surface(dc,advice_box,bindings.box_style,bindings.box_style==3?30:8,RGB(45,39,25),RGB(158,121,53));
#ifdef UFC4_OVERLAY
        const wchar_t *advice_text=L"UFC 4 v28.00: live cheats and fight reports available.";
#else
        const wchar_t *advice_text=installed_game_version.older_than_01006?L"Cheats may fail. Update UFC 6 to v01.006 or newer.":installed_game_version.known?L"Cheats target v01.006; older versions may not work.":L"Cheat support unknown. UFC 6 v01.006 is recommended.";
#endif
        text(dc,font_small,advice_text,advice,RGB(255,207,105),DT_LEFT|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
    }
#ifndef UFC4_OVERLAY
    if(state.page==PAGE_CHEATS&&first<=3){RECT heading={38,180-32*first,r.right-36,204-32*first};text(dc,font_small,L"Career cheats",heading,paint_theme.muted,DT_LEFT|DT_SINGLELINE);}
#endif
    if(state.page==PAGE_PERFORMANCE_RESTART||state.page==PAGE_PERFORMANCE_DISCARD){
        RECT explain={36,98,r.right-36,156};text(dc,font_small,state.page==PAGE_PERFORMANCE_RESTART?L"Save your game progress first. Settings are applied at startup.":L"Discarding keeps the settings currently saved in PORTHEON.",explain,paint_theme.muted,DT_LEFT|DT_WORDBREAK);}
    if(state.page==PAGE_STARTUP_CONFIRM){
        RECT scope={36,98,r.right-36,132},backup={36,133,r.right-36,171};
        text(dc,font_small,state.startup_patch_enable?L"No image matching or button presses are needed.":L"Restore the original title and offline-warning scripts.",scope,paint_theme.text,DT_LEFT|DT_WORDBREAK);
        text(dc,font_small,L"Original scripts are backed up and verified locally.",backup,paint_theme.muted,DT_LEFT|DT_WORDBREAK);
    }
    if(state.page==PAGE_GAME_ICONS_CONFIRM){
        RECT scope={36,98,r.right-36,126},backup={36,133,r.right-36,159};
        text(dc,font_small,state.game_icons_style==0?L"Use Xbox prompts throughout the game.":state.game_icons_style==1?L"Use the selected keyboard and mouse bindings.":L"Restore the original PlayStation game prompts.",scope,RGB(234,238,244),DT_CENTER|DT_SINGLELINE);
        text(dc,font_small,state.game_icons_style==2?L"Uses your verified local restore backup.":L"Original artwork is backed up before any changes.",backup,paint_theme.muted,DT_CENTER|DT_SINGLELINE);
    }
    if(state.page==PAGE_CAREER_ADD){
        wchar_t amount[32],balance[32],line[100];int kind=state.career_kind;
        format_number((kind==CAREER_GRADES||kind==CAREER_MOVES)?0:kind==CAREER_DAYS?7:kind==CAREER_FITNESS?100:menu_career_amount(&state,kind),amount);format_number((kind==CAREER_GRADES||kind==CAREER_MOVES)?0:kind==CAREER_DAYS?career_state.training_days:kind==CAREER_FITNESS?career_state.fitness/100:career_state.balance[kind],balance);
        swprintf(line,100,kind==CAREER_MOVES?L"Upgrade %ls to 5★":kind==CAREER_GRADES?L"Set every sparring challenge pack to Grade A":kind==CAREER_DAYS?L"Restore 7 days in this training week":kind==CAREER_FITNESS?L"Set this career fighter to 100%% fitness":kind==0?L"Add $%ls to this career":L"Add %ls skill points to this career",kind==CAREER_MOVES?move_group_label(state.move_group_index):amount);
        RECT label={36,94,r.right-36,128},current={36,133,r.right-36,159};text(dc,font_body,line,label,RGB(234,238,244),DT_CENTER|DT_SINGLELINE);
        swprintf(line,100,(kind==CAREER_DAYS?career_state.training_ready:kind==CAREER_FITNESS?career_state.fitness_ready:career_state.ready)?(kind==CAREER_FITNESS?L"Current fitness: %ls%%. Applies once; save normally.":kind==0?L"Current balance: $%ls":L"Current balance: %ls skill points"):L"Open the career hub to load your values.",balance);
        if(kind==CAREER_DAYS)swprintf(line,100,career_state.training_ready?L"Days remaining: %u. Week %u. Applies once.":L"Open an active training camp to refill days.",career_state.training_days,career_state.training_week);
        if(kind==CAREER_GRADES)swprintf(line,100,L"Includes unattempted packs. Save normally.");
        if(kind==CAREER_MOVES)swprintf(line,100,L"Unlearned slots stay untouched. Save normally.");
        text(dc,font_small,line,current,paint_theme.muted,DT_CENTER|DT_SINGLELINE);
    }else if(state.page==PAGE_SCREENSHOT){
        RECT label={36,94,r.right-36,117},name={36,121,r.right-36,161};
        text(dc,font_small,L"Saved file",label,paint_theme.muted,DT_CENTER|DT_SINGLELINE);
        text(dc,font_small,filename,name,RGB(234,238,244),DT_CENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    }else if(state.page==PAGE_RESET){
        RECT scope={36,97,r.right-36,123},keep={36,130,r.right-36,159};
        text(dc,font_small,L"Restores overlay preferences and launcher settings.",scope,RGB(234,238,244),DT_CENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        text(dc,font_small,L"Windows Game Bar preference and screenshots are kept.",keep,paint_theme.muted,DT_CENTER|DT_SINGLELINE);
    }
    if(menu_scroll_page(state.page)){
        COLORREF color=paint_theme.muted;HBRUSH fill=CreateSolidBrush(color);HPEN pen=CreatePen(PS_SOLID,1,color);
        HGDIOBJ old_brush=SelectObject(dc,fill),old_pen=SelectObject(dc,pen);
        int arrow_x=r.right-27,arrow_bottom=state.page==PAGE_LOBBY?r.bottom-124:252+extra;
        POINT above[]={{arrow_x-6,103},{arrow_x+6,103},{arrow_x,94}},below[]={{arrow_x-6,arrow_bottom},{arrow_x+6,arrow_bottom},{arrow_x,arrow_bottom+9}};
        if(first>0)Polygon(dc,above,3);
        if(first+menu_visible_rows(&state)<menu_rows(&state))Polygon(dc,below,3);
        SelectObject(dc,old_brush);SelectObject(dc,old_pen);DeleteObject(fill);DeleteObject(pen);
    }
    if(menu_power_page(&state)&&state.shutdown_countdown){
        wchar_t countdown[40];swprintf(countdown,40,L"%d seconds",state.shutdown_seconds);
        RECT number={36,187,r.right-36,239};text(dc,font_title,countdown,number,RGB(246,247,250),DT_CENTER|DT_SINGLELINE);
    }
    int y=state.page==PAGE_LOBBY?r.bottom-96:(state.page==PAGE_MAIN?314:state.page==PAGE_CHEATS?310:279)+extra;
    if(state.page==PAGE_LOBBY){
        if(lobby.connected){
            const wchar_t *labels[]={L"ONLINE",L"LOOKING",L"OPEN ROOMS"};int values[]={lobby.online,lobby.looking,lobby.open_rooms};
            for(int n=0;n<3;++n){int left=36+n*260;RECT box={left,y+39,left+248,y+71};
                rounded_box(dc,box,8,paint_theme.surface,paint_theme.border);
                RECT label={left+12,y+42,left+186,y+68},value={left+188,y+42,left+236,y+68};wchar_t number[20];swprintf(number,20,L"%d",values[n]);
                text(dc,font_small,labels[n],label,paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
                text(dc,font_main,number,value,values[n]?paint_theme.accent:paint_theme.text,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
            }
        }else{
            RECT line={36,y+42,r.right-36,y+68};text(dc,font_small,lobby.error[0]?lobby.error:L"Connecting to the lobby...",line,RGB(245,190,88),DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        }
        if(lobby.connected&&!lobby.room_count){RECT empty={54,234,r.right-54,280};text(dc,font_main,L"No open fight rooms right now.",empty,paint_theme.muted,DT_CENTER|DT_VCENTER|DT_SINGLELINE);}
    }
    if(conflict){
        wchar_t chord[100],fallback[150];shortcut_label(menu_shortcut(&state),ps,chord,100);
        swprintf(fallback,150,L"Fallback: %ls  |  F10",chord);
        RECT help={30,y,r.right-30,y+22},keys={30,y+22,r.right-30,y+44};
        text(dc,font_small,L"Press Guide again or click the game to restore input.",help,RGB(255,196,94),DT_CENTER|DT_SINGLELINE);
        text(dc,font_small,fallback,keys,RGB(255,196,94),DT_CENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    }else if(state.key_capturing){
        RECT prompt={36,279+extra,r.right-36,307+extra},cancel={36,308+extra,r.right-36,333+extra};
        text(dc,font_small,L"Press a key, with optional Ctrl / Alt / Shift, then release.",prompt,paint_theme.text,DT_CENTER|DT_SINGLELINE);
        text(dc,font_small,L"Esc cancels. F10 remains the recovery shortcut.",cancel,paint_theme.muted,DT_CENTER|DT_SINGLELINE);
    }else if(state.capturing) {
        RECT prompt={36,279+extra,r.right-36,307+extra};
        text(dc,font_small,state.capture_error?L"Use 2 to 4 buttons; hold briefly, then release.":L"Hold 2 to 4 buttons, then release to save.",prompt,RGB(220,231,245),DT_CENTER|DT_SINGLELINE);
        RECT cancel={36,308+extra,r.right-36,333+extra};
        text(dc,font_small,ps==OVERLAY_ICONS_PLAYSTATION?L"Circle alone cancels. F10 always closes the overlay.":L"B alone cancels. F10 always closes the overlay.",cancel,RGB(158,170,188),DT_CENTER|DT_SINGLELINE);
    } else {
        dpad_icon(dc,44,y,ps);
        RECT select={84,y+5,190,y+28};text(dc,font_small,L"Select",select,RGB(187,196,209),DT_LEFT);
        button_icon(dc,210,y,0,ps);
        int setting=menu_setting_id(state.page,selection);
        const wchar_t *confirm=state.page==PAGE_CHEATS?(selection==2?(ko_state==1?L"Cancel":L"Arm"):(selection<2||selection==7||selection==8||selection==11)?L"Change":selection>=3&&selection<5?L"Add...":L"Confirm"):menu_setting_page(state.page)?(setting==SETTING_SHORTCUT?L"Record":(setting==SETTING_REPLACE_ONLINE||setting==SETTING_INSTANT_REPLAY||setting==SETTING_NO_SLOWMO_ASSISTS||setting==SETTING_BLOOD_GORE||setting==SETTING_NO_DOCTOR_STOPPAGE||setting==SETTING_HIDE_GAME_HUD||setting==SETTING_FIGHT_SPEED||setting==SETTING_REF_STOPPAGE||setting==SETTING_FIGHT_RULESET||setting==SETTING_REMOVE_GLOVES||setting==SETTING_AI_STYLE||setting==SETTING_BROADCAST_FOV||setting==SETTING_HIDE_REFEREE||setting==SETTING_DECISION_REPLAY||setting==SETTING_AUDIO_FOCUS||setting==SETTING_SCREENSHOT_UI||setting==SETTING_ICONS||setting==SETTING_AUTO_LAUNCH||setting==SETTING_AUTO_ICONS||setting==SETTING_GUIDE||setting==SETTING_GAMEBAR||setting==SETTING_ACCESS||setting==SETTING_FONT||setting==SETTING_BOX_STYLE||setting==SETTING_WINDOW_SIZE||setting==SETTING_UI_STYLE||setting==SETTING_MASTER_PRESET||setting==SETTING_LAYOUT_STYLE||setting==SETTING_BACKDROP_STYLE||setting==SETTING_SCRIM_MODE||setting==SETTING_SCRIM_OPACITY||setting==SETTING_SCRIM_PRESET)?L"Change":setting==SETTING_SCALE?L"Reset":L"Confirm"):menu_power_page(&state)?(state.shutdown_countdown?L"Cancel":selection==1?L"Hold 3s":L"Confirm"):L"Confirm";
        RECT yes={250,y+5,367,y+28};text(dc,font_small,confirm,yes,RGB(187,196,209),DT_LEFT);
        button_icon(dc,386,y,1,ps);
        RECT back={426,y+5,530,y+28};text(dc,font_small,state.page==PAGE_MAIN?L"Resume":L"Back",back,RGB(187,196,209),DT_LEFT);
        if(state.page==PAGE_KEYBINDS||state.page==PAGE_BINDING||state.page==PAGE_THEME){RECT hint={30,314+extra,r.right-30,338+extra};
            text(dc,font_small,state.page==PAGE_THEME?L"ufc6-overlay-theme.cfg | Presets and #RRGGBB colors":L"Hold combos 0.8s. Exit and power actions ask first.",hint,paint_theme.muted,DT_CENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
        if(menu_setting_page(state.page)) {
            int selection=menu_setting_id(state.page,state.selection);
            wchar_t chord[100],line[130];shortcut_label(menu_shortcut(&state),ps,chord,100);
            swprintf(line,130,L"Open: %ls  |  F10",chord);
            if(selection==SETTING_DECISION_REPLAY)wcscpy(line,L"Enable before a new offline fight. Requires recorded clips.");
            if(selection==SETTING_REPLACE_ONLINE)wcscpy(line,L"Off keeps " OVERLAY_GAME_NAME L"'s Online tab. F10 > Parsectagon still works.");
            if(selection==SETTING_UNLOCK_DLC)wcscpy(line,L"Unlocks DLC fighters, vanity clothing, hats & accessories offline.");
            if(selection==SETTING_INSTANT_REPLAY)wcscpy(line,L"Appears in the game pause menu for new offline fights.");
            if(selection==SETTING_NO_SLOWMO_ASSISTS||selection==SETTING_ASSIST_TEST_PRESET||selection==SETTING_ASSIST_SPEED_PERCENT||selection==SETTING_ASSIST_DURATION_PERCENT)swprintf(line,130,L"%ls",assist_setting_description(selection));
            if(selection==SETTING_BLOOD_GORE)wcscpy(line,L"Adjust blood spray, cuts, bruising, cloth soak and canvas splatter live.");
            if(selection==SETTING_NO_DOCTOR_STOPPAGE)wcscpy(line,L"Disable doctor checks and cut stoppages during fights.");
            if(selection==SETTING_HIDE_GAME_HUD){wchar_t key[40];binding_hint(BIND_HIDE_HUD,key,40);swprintf(line,130,key[0]?L"Hide in-game health bars & clock during live fights (%ls toggles live).":L"Hide in-game health bars & clock during live fights.",key);}
            if(selection==SETTING_FIGHT_SPEED)wcscpy(line,L"Scale live fight simulation speed (0.50x Slow-Mo to 1.50x Turbo).");
            if(selection==SETTING_REF_STOPPAGE)wcscpy(line,L"Mario Yamasaki mode: late ref stoppages or disable stoppages completely.");
            if(selection==SETTING_FIGHT_RULESET)wcscpy(line,L"Bare-Knuckle enables glove removal for new fights; leaving it restores gloves. Other presets change combat values.");
            if(selection==SETTING_REMOVE_GLOVES)swprintf(line,130,L"%ls",remove_gloves_description(state.remove_gloves));
            if(selection==SETTING_AI_STYLE)wcscpy(line,L"CPU tendencies: Stand & Bang, Brawler, Dagestani wrestling or Sub Hunter.");
            if(selection==SETTING_BROADCAST_FOV)wcscpy(line,L"Adjust live fight camera FOV across all broadcast/gameplay angles.");
            if(selection==SETTING_HIDE_REFEREE)wcscpy(line,L"Turn the referee invisible during fights (great for FPV/Ref-Cam/Photo).");
            if(tuning_group(selection)>=0){wchar_t tuned[130];if(tuning_description(selection,L"",tuned,130)==tuned)wcscpy(line,tuned);}
            if(selection==SETTING_AVATAR_REPAIR)wcscpy(line,L"Restart, save Edit Appearance, then restore settings.");
            if(selection==SETTING_AVATAR_ALWAYS)wcscpy(line,L"Untested long-term. Extra GPU readback may lower FPS.");
            if(selection==SETTING_AUDIO_FOCUS)wcscpy(line,engine_profile==3?L"Mute only " OVERLAY_GAME_NAME L" through its Windows audio session.":L"Silence only " OVERLAY_GAME_NAME L" while minimized or in the background.");
            if(selection==SETTING_GAME_ICONS)wcscpy(line,L"Patch the game controller icons. Restart required.");
            if(selection==SETTING_ICONS)wcscpy(line,L"Choose a fixed icon style; automatic detection turns Off.");
            if(selection==SETTING_AUTO_ICONS)wcscpy(line,L"Off locks the manual style. Virtual Xbox pads may need this.");
            if(selection==SETTING_SCALE)wcscpy(line,L"Left/right: resize   |   Confirm: reset to 100%");
    if(selection==SETTING_AUTO_LAUNCH)wcscpy(line,L"Reopen " OVERLAY_GAME_NAME L" after PC restart and Windows sign-in.");
            if(selection==SETTING_GUIDE)wcscpy(line,L"Turn Game Bar shortcut Off if Guide navigation stalls.");
            if(selection==SETTING_GAMEBAR)wcscpy(line,L"Windows setting for this user. Win+G still opens Game Bar.");
            if(selection==SETTING_DIAGNOSTICS)wcscpy(line,L"Create a local ZIP with logs and component checks.");
            if(selection==SETTING_UPDATE)wcscpy(line,L"Opens the desktop updater. Mouse/keyboard required.");
            if(selection==SETTING_LAUNCHER)wcscpy(line,L"Opens desktop launcher settings. Mouse/keyboard required.");
            if(selection==SETTING_ACCESS)wcscpy(line,L"Player 1 only, or either controller. F10 always works.");
            if(selection==SETTING_SCREENSHOTS)wcscpy(line,L"Open the Windows screenshots folder on the desktop.");
            if(selection==SETTING_SCREENSHOT_UI)wcscpy(line,L"Optional: use normal screenshot controls to capture the overlay.");
            if(selection==SETTING_KEYBINDS)wcscpy(line,L"Configure action shortcuts for keyboard and controller.");
            if(selection==SETTING_THEME)wcscpy(line,L"Launcher config or a saved theme preset.");
            if(selection==SETTING_WINDOW_SIZE)wcscpy(line,L"Show more rows without increasing text size.");
            if(selection==SETTING_FONT)wcscpy(line,L"Change text size consistently across overlay pages.");
            if(selection==SETTING_BOX_STYLE)wcscpy(line,L"Rounded, square, outline, pill or octagonal menu rows.");
            if(selection==SETTING_UI_STYLE)wcscpy(line,L"Switch between Modern top-edge UIs and Classic layouts.");
            if(selection==SETTING_MASTER_PRESET)wcscpy(line,L"Choose a preset for the selected UI style.");
            if(selection==SETTING_LAYOUT_STYLE)wcscpy(line,L"Choose a layout from the selected UI style.");
            if(selection==SETTING_BACKDROP_STYLE)wcscpy(line,L"Choose a glass or opaque backdrop.");
            if(selection==SETTING_RESET)wcscpy(line,L"Restore overlay defaults. Windows Game Bar is kept.");
            RECT shortcut={30,314+extra,r.right-30,338+extra};text(dc,font_small,line,shortcut,RGB(158,170,188),DT_CENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        }
    }
    if(state.page==PAGE_CHEATS&&!conflict){
        wchar_t balances[120],money[32],points[32];format_number(career_state.balance[0],money);format_number(career_state.balance[1],points);
        swprintf(balances,120,career_state.ready?L"Money: $%ls  |  Skill points: %ls":L"Open a career screen to load money and skill points.",money,points);
        const wchar_t *help=selection>=3&&selection<5?balances:selection<2&&cheat_states[selection]==LIVE_LAUNCHER?L"Disable in PORTHEON, then restart once to use live control.":selection<2&&(cheat_states[selection]==LIVE_UNSUPPORTED||cheat_states[selection]==LIVE_ERROR)?L"This game version could not be verified for live cheats.":L"Player 1 follows the controller, even when fighters move.";
        if(!message[0])lstrcpynW(message,selection==2?L"Arm for 25 seconds. Land a head strike; confirm again to cancel.":selection==5?L"Set career fitness to 100% once. Save normally afterward.":selection==6?L"Restore 7 training days once, without advancing the week.":selection==7?L"Saved choice. Activates when a valid career loads.":selection==8?L"Multiplies sparring challenge evolution-point rewards.":selection==9?L"Upgrade completed sparring records to A for simulation.":selection==10?L"Left/right: move category. Confirm: upgrade learned moves to 5★.":selection==11?L"Multiplies move XP earned from sparring and fights.":selection==12?L"Back up your saved progress before using career cheats.":help,120);
    }
    if(state.page==PAGE_BACKUPS&&!conflict){
        RECT info={38,226,r.right-38,274};
        text(dc,font_small,backup_message,info,backup_state==BACKUP_ERROR?RGB(244,157,160):paint_theme.muted,DT_CENTER|DT_WORDBREAK);
        RECT hint={20,314+extra,r.right-20,338+extra};text(dc,font_small,L"Unsaved progress is not included.",hint,RGB(158,170,188),DT_CENTER|DT_SINGLELINE);
        if(!message[0])wcscpy(message,L"Documents / UFC 6 Parsectagon Overlay / SaveBackups");
    }
    if(state.page==PAGE_GAME_ICONS&&!conflict){
        const wchar_t *label=icon_state==GAME_ICONS_PS?L"Currently installed: PlayStation":icon_state==GAME_ICONS_XBOX?L"Currently installed: Xbox":icon_state==GAME_ICONS_KEYBOARD?L"Currently installed: Keyboard & mouse":icon_state==GAME_ICONS_MIXED?L"Mixed icons: choose a theme to repair":icon_state==GAME_ICONS_CHECKING?L"Checking installed game icons...":L"Game icons unavailable; see the message below.";
        RECT hint={20,314+extra,r.right-20,338+extra};text(dc,font_small,label,hint,paint_theme.muted,DT_CENTER|DT_SINGLELINE);
    }
    if(state.page==PAGE_PERFORMANCE){
        static const wchar_t *hints[]={L"Turns off both crowd rendering and crowd animation.",L"Controls sparks, sweat spray, smoke and other emitters.",L"Controls the game's depth-of-field blur.",L"On lets the game vary resolution and restores launcher scale.",L"Fixed scale turns dynamic resolution Off. GPU limits still apply.",L"Preserves unrelated launcher settings and game files.",L"Save progress first. The next screen asks before restarting.",L"Unsaved edits ask before being discarded."};
        RECT hint={20,314+extra,r.right-20,338+extra};text(dc,font_small,hints[selection],hint,paint_theme.muted,DT_CENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        wcscpy(message,!state.performance_available?L"PORTHEON launcher/settings not found.":state.performance_feedback==3?L"Settings changed in PORTHEON. Reopen this page to reload.":state.performance_feedback==2?L"Could not save. Check folder access and retry.":state.performance_feedback==4?L"Saved. Restart the game through PORTHEON to apply.":state.performance_dirty?L"Unsaved changes. Current gameplay is unchanged.":state.performance_feedback==1?L"Saved for next launch. Restart the game to apply.":L"Changes take effect after the game restarts.");}
    if(state.page==PAGE_LOBBY_ACCOUNT){
        RECT badge={r.right-206,22,r.right-36,49};
        text(dc,font_small,lobby.account_status==2?L"CONNECTED":lobby.account_status==1?L"AWAITING APPROVAL":lobby.account_status<0?L"LINK ERROR":L"NOT LINKED",badge,
             lobby.account_status==2?RGB(112,208,154):lobby.account_status<0?RGB(245,157,160):paint_theme.muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
        RECT box={36,326,r.right-36,416};rounded_box(dc,box,10,paint_theme.surface,paint_theme.border);
        wchar_t line[200];
        if(lobby.account_status==2)swprintf(line,200,L"Linked: %ls  ·  %ls",lobby.account_name[0]?lobby.account_name:L"Fighter",lobby.account_rank[0]?lobby.account_rank:L"Unranked");
        else if(lobby.account_status==1)swprintf(line,200,L"Waiting for browser approval  ·  Code %ls",lobby.account_code[0]?lobby.account_code:L"...");
        else if(lobby.account_status<0)swprintf(line,200,L"Link failed: %ls",lobby.account_error[0]?lobby.account_error:L"Check your browser and server URL.");
        else wcscpy(line,L"This PC is not linked to a Parsectagon fighter.");
        RECT state_label={50,330,r.right-50,356};
        text(dc,font_small,lobby.account_status==2?L"LINKED FIGHTER":lobby.account_status==1?L"COMPLETE APPROVAL IN YOUR BROWSER":lobby.account_status<0?L"ACCOUNT LINK ERROR":L"ACCOUNT STATUS",state_label,paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        RECT state_row={50,354,r.right-50,385};
        text(dc,font_main,line,state_row,lobby.account_status<0?RGB(245,157,160):lobby.account_status==2?RGB(112,208,154):paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        RECT help={50,387,r.right-50,414};
        text(dc,font_small,lobby.account_status==1?L"Switch to the browser window to approve this code.":L"Upload-only key. Password stays in your browser.",help,paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    }
    RECT note = {20, state.page==PAGE_LOBBY?r.bottom-27:345+extra, r.right - 20, state.page==PAGE_LOBBY?r.bottom-3:369+extra};
    wchar_t lobby_source[300];swprintf(lobby_source,300,L"Server: %ls  ·  [Menu] LobbyServerURL",lobby.url[0]?lobby.url:L"https://parsectagon.cc");
    text(dc,font_small,state.page==PAGE_LOBBY?(message[0]?message:lobby_source):state.page==PAGE_PERFORMANCE_RESTART?L"Unsaved game progress may be lost.":state.page==PAGE_PERFORMANCE_DISCARD?L"Keep editing preserves your pending choices.":conflict?L"In Settings, turn Windows Game Bar shortcut Off.":menu_power_page(&state)?(state.shutdown_countdown?L"Back or F10 cancels. Switching apps also cancels.":L"Unsaved game progress may be lost."):message[0]?message:state.page==PAGE_STARTUP?startup_reason:state.page==PAGE_GAME_ICONS?icon_reason:save_failed?L"Settings could not be saved.":state.page==PAGE_RESTART?L"Unsaved progress may be lost.":state.page==PAGE_CHEATS&&selection>=3&&selection<5?(career_state.status==CAREER_PENDING?L"Pending: resume and reopen a career screen.":career_state.status==CAREER_ADDED?L"Added once. The game saves changes normally.":L"Left/right: amount. Confirm: review addition."):(state.photo_active||state.page==PAGE_PHOTO||state.page==PAGE_PHOTO_CONTROLS)?L"Esc exits Photo Mode. F10 opens the tools.":L"The game keeps running while this menu is open.",note,
         RGB(137,148,164), DT_CENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}
static void paint(HWND w) {
    PAINTSTRUCT ps;
    HDC target = BeginPaint(w, &ps);
    RECT r; GetClientRect(w, &r);
    HDC dc = CreateCompatibleDC(target);
    HBITMAP bitmap = CreateCompatibleBitmap(target, r.right, r.bottom);
    HGDIOBJ previous = SelectObject(dc, bitmap);
    SetMapMode(dc,MM_ANISOTROPIC);SetWindowExtEx(dc,(int)menu_canvas_width(&menu),(int)menu_canvas_height(&menu),NULL);
    SetViewportExtEx(dc,r.right,r.bottom,NULL);RECT logical={0,0,(LONG)menu_canvas_width(&menu),(LONG)menu_canvas_height(&menu)};draw_menu(dc,logical);
    SetMapMode(dc,MM_TEXT);
    BitBlt(target, 0, 0, r.right, r.bottom, dc, 0, 0, SRCCOPY);
    SelectObject(dc, previous); DeleteObject(bitmap); DeleteDC(dc);
    EndPaint(w, &ps);
}
__declspec(dllexport) void Ufc6VulkanActive(void) {
    InterlockedExchange(&vulkan_active,1);
    log_line("Vulkan in-frame rendering active; desktop popup disabled.");
}
__declspec(dllexport) void Ufc6ScreenshotCapability(BOOL supported) {
    InterlockedExchange(&screenshot_capable,supported?1:-1);
}
__declspec(dllexport) BOOL Ufc6ScreenshotRequest(void) {
    return (BOOL)InterlockedExchange(&screenshot_request,0);
}
__declspec(dllexport) void Ufc6ScreenshotResultPath(BOOL saved,const wchar_t *path){
    wchar_t filename[128]=L"",feedback[256];
    if(saved&&path&&wcslen(path)<32768){
        const wchar_t *base=wcsrchr(path,L'\\');base=base?base+1:path;
        lstrcpynW(filename,base,128);
        size_t bytes=(wcslen(path)+1)*sizeof(wchar_t);PWSTR copy=HeapAlloc(GetProcessHeap(),0,bytes);
        if(copy)memcpy(copy,path,bytes);
        EnterCriticalSection(&lock);
        if(last_screenshot_path)HeapFree(GetProcessHeap(),0,last_screenshot_path);
        last_screenshot_path=copy;lstrcpynW(last_screenshot_name,filename,128);
        LeaveCriticalSection(&lock);
    }
    int included=InterlockedCompareExchange(&screenshot_with_overlay,0,0);
    EnterCriticalSection(&lock);menu.screenshot_overlay=included;LeaveCriticalSection(&lock);
    InterlockedExchange(&screenshot_busy,0);
    if(saved&&filename[0]){swprintf(feedback,256,L"Screenshot saved: %ls",filename);status(feedback);}
    else status(saved?L"Saved to Windows Pictures / Screenshots.":L"Screenshot could not be saved.");
    log_line(saved?(included?"Game screenshot with overlay saved.":"Clean game screenshot saved."):"Screenshot capture failed.");
    log_timeline(saved?"screenshot_completed":"screenshot_failed");
    if(saved&&filename[0])PostThreadMessageW(ui_thread,WM_SCREENSHOT_READY,0,0);
}
__declspec(dllexport) void Ufc6ScreenshotResult(BOOL saved){Ufc6ScreenshotResultPath(saved,NULL);}
static void open_screenshots_folder(void){
#ifdef QUIT_MENU_TEST
    if(test_mode){++test_folder_requests;EnterCriticalSection(&lock);action(menu_close(&menu,MENU_RESUME));LeaveCriticalSection(&lock);return;}
#endif
    if(!foreground())return;
    HRESULT initialized=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
    if(FAILED(initialized)&&initialized!=RPC_E_CHANGED_MODE){status(L"Could not open the screenshots folder.");return;}
    PWSTR directory=NULL;
    EnterCriticalSection(&lock);
    if(last_screenshot_path){size_t bytes=(wcslen(last_screenshot_path)+1)*sizeof(wchar_t);directory=CoTaskMemAlloc(bytes);if(directory)memcpy(directory,last_screenshot_path,bytes);}
    LeaveCriticalSection(&lock);
    if(directory){wchar_t *slash=wcsrchr(directory,L'\\');if(slash)*slash=0;else{CoTaskMemFree(directory);directory=NULL;}}
    if(directory){DWORD attributes=GetFileAttributesW(directory);if(attributes==INVALID_FILE_ATTRIBUTES||!(attributes&FILE_ATTRIBUTE_DIRECTORY)){CoTaskMemFree(directory);directory=NULL;}}
    if(!directory)directory=menu_screenshot_directory();
    if(directory){
        ShowWindow(game_window,SW_MINIMIZE);
        INT_PTR result=(INT_PTR)ShellExecuteW(NULL,L"open",directory,NULL,NULL,SW_SHOWNORMAL);
        if(result>32){EnterCriticalSection(&lock);action(menu_close(&menu,MENU_RESUME));LeaveCriticalSection(&lock);}
        else{ShowWindow(game_window,SW_RESTORE);SetForegroundWindow(game_window);status(L"Could not open the screenshots folder.");}
        CoTaskMemFree(directory);
    }else status(L"The Windows screenshots folder is unavailable.");
    if(SUCCEEDED(initialized))CoUninitialize();
}
static void reset_overlay_settings(void){
    if(!test_mode&&!foreground())return;
    if(!overlay_settings_reset(settings_path)){status(L"Could not reset settings; previous settings kept.");return;}
    stop_live_cheats();
    EnterCriticalSection(&lock);int gamebar=menu.gamebar_shortcut,legacy=menu.settings_legacy;
    menu=(MenuState){.visible=1,.page=legacy?PAGE_SETTINGS:PAGE_TOOLS,.selection=legacy?SETTING_RESET:4,.gamebar_shortcut=gamebar,.settings_legacy=legacy};
    menu.disable_guide=!test_mode&&southpaw_input_is_host();
    menu.auto_icons=1;menu.detected_icons=menu.playstation_icons;
    menu.decision_replays=GetPrivateProfileIntW(L"Menu",L"OfferDecisionReplays",0,settings_path)!=0;
    menu.instant_replay=GetPrivateProfileIntW(L"Menu",L"InstantReplayInFight",0,settings_path)!=0;
    menu.no_slowmo_assists=GetPrivateProfileIntW(L"Menu",L"NoSlowMoAssists",0,settings_path);if(menu.no_slowmo_assists<0||menu.no_slowmo_assists>4)menu.no_slowmo_assists=0;
    menu.assist_speed_percent=GetPrivateProfileIntW(L"Menu",L"AssistCustomSpeedPercent",100,settings_path);
    menu.assist_duration_percent=GetPrivateProfileIntW(L"Menu",L"AssistEventDurationPercent",100,settings_path);
    {AssistTiming c=assist_timing_normalize(menu.no_slowmo_assists,menu.assist_speed_percent,menu.assist_duration_percent);menu.no_slowmo_assists=c.mode;menu.assist_speed_percent=c.speed_percent;menu.assist_duration_percent=c.duration_percent;}
    photo_mode_set_assist_timing(menu.no_slowmo_assists,menu.assist_speed_percent,menu.assist_duration_percent);
    menu.blood_gore_level=GetPrivateProfileIntW(L"Menu",L"BloodGoreLevel",2,settings_path);if(menu.blood_gore_level<0||menu.blood_gore_level>4)menu.blood_gore_level=2;
    menu.no_doctor_stoppage=GetPrivateProfileIntW(L"Menu",L"NoDoctorStoppages",0,settings_path)!=0;
    menu.hide_game_hud=GetPrivateProfileIntW(L"Menu",L"HideGameHudInFight",0,settings_path)!=0;
    menu.fight_speed=GetPrivateProfileIntW(L"Menu",L"FightSpeed",2,settings_path);if(menu.fight_speed<0||menu.fight_speed>4)menu.fight_speed=2;
    menu.ref_stoppage_mode=GetPrivateProfileIntW(L"Menu",L"RefStoppageMode",0,settings_path);if(menu.ref_stoppage_mode<0||menu.ref_stoppage_mode>2)menu.ref_stoppage_mode=0;
    menu.fight_ruleset=GetPrivateProfileIntW(L"Menu",L"FightRuleset",0,settings_path);if(menu.fight_ruleset<0||menu.fight_ruleset>4)menu.fight_ruleset=0;
    menu.remove_gloves=GetPrivateProfileIntW(L"Menu",L"RemoveGloves",menu.fight_ruleset==1,settings_path)!=0;
    menu.ai_fight_style=GetPrivateProfileIntW(L"Menu",L"AiFightStyle",0,settings_path);if(menu.ai_fight_style<0||menu.ai_fight_style>4)menu.ai_fight_style=0;
    menu.broadcast_fov=GetPrivateProfileIntW(L"Menu",L"BroadcastFov",0,settings_path);if(menu.broadcast_fov<0||menu.broadcast_fov>4)menu.broadcast_fov=0;
    menu.hide_referee=GetPrivateProfileIntW(L"Menu",L"HideReferee",0,settings_path)!=0;
    blood_gore_set(menu.blood_gore_level,menu.no_doctor_stoppage,menu.ref_stoppage_mode,menu.fight_ruleset,menu.ai_fight_style,menu.hide_referee);
    menu.replace_online_tab=GetPrivateProfileIntW(L"Menu",L"ReplaceOnlineTabWithParsectagon",1,settings_path)!=0;
    menu.unlock_dlc=GetPrivateProfileIntW(L"Menu",L"UnlockDlcVanity",1,settings_path)!=0;
    menu.open_favorites_first=GetPrivateProfileIntW(L"Menu",L"OpenFavoritesFirst",0,settings_path)!=0;
    {wchar_t fav_buf[256]={0};GetPrivateProfileStringW(L"Menu",L"Favorites",L"",fav_buf,256,settings_path);fav_deserialize(fav_buf,menu.favorites,&menu.favorite_count);}
    menu.avatar_mode=avatar_readback_mode(performance_bin);
    if(menu.avatar_mode<0)menu.avatar_mode=AVATAR_READBACK_OFF;
    menu.mute_background=GetPrivateProfileIntW(L"Menu",L"MuteWhenUnfocused",0,settings_path)!=0;
    menu.replay_step_index=GetPrivateProfileIntW(L"Menu",L"ReplayStepIndex",0,settings_path);if(menu.replay_step_index<0||menu.replay_step_index>6)menu.replay_step_index=0;
    menu.photo_speed=GetPrivateProfileIntW(L"Menu",L"PhotoSpeed",PHOTO_SPEED_DEFAULT,settings_path);if(menu.photo_speed<0||menu.photo_speed>5)menu.photo_speed=PHOTO_SPEED_DEFAULT;
    menu.photo_hud_style=GetPrivateProfileIntW(L"Menu",L"PhotoHudStyle",0,settings_path);if(menu.photo_hud_style<0||menu.photo_hud_style>4)menu.photo_hud_style=0;
    menu.fpv_hud_style=GetPrivateProfileIntW(L"Menu",L"FpvHudStyle",0,settings_path);if(menu.fpv_hud_style<0||menu.fpv_hud_style>3)menu.fpv_hud_style=0;
    menu.hud_opacity=GetPrivateProfileIntW(L"Menu",L"HudOpacity",45,settings_path);if(menu.hud_opacity<20||menu.hud_opacity>90)menu.hud_opacity=45;
    menu.fpv_hud_pin=GetPrivateProfileIntW(L"Menu",L"FpvHudPin",0,settings_path)!=0;
    photo_effects_load(&menu.effects,settings_path);
    photo_presets_load(menu.photo_presets,settings_path);
    reset_menu_owner();preferences_load(&preferences,settings_path,menu_shortcut(&menu));menu.theme_selection=preferences.theme_choice;menu.font_index=(preferences.font_size-16)/2;menu.box_style=preferences.box_style;menu.window_size=preferences.window_size;menu.layout_style=preferences.layout_style;menu.backdrop_style=preferences.backdrop_style;menu.master_preset=preferences.master_preset;menu.scrim_mode=preferences.scrim_mode;menu.scrim_opacity=preferences.scrim_opacity;menu.scrim_preset=preferences.scrim_preset;theme_load(&current_theme,theme_path,preferences.theme_choice);settings_save_failed=0;
    LeaveCriticalSection(&lock);
    status(L"Overlay defaults restored. Windows Game Bar setting kept.");
}
static void request_screenshot_mode(int included) {
    if(InterlockedCompareExchange(&screenshot_capable,0,0)!=1){status(L"Screenshot is unavailable for this display mode.");return;}
    if(InterlockedCompareExchange(&screenshot_busy,1,0))return;
    log_timeline(included?"screenshot_request_ui":"screenshot_request_clean");
    InterlockedExchange(&screenshot_with_overlay,included);
    InterlockedExchange(&screenshot_request,included?2:1);
}
static void request_screenshot(void){EnterCriticalSection(&lock);int include_ui=menu.screenshot_include_ui;LeaveCriticalSection(&lock);request_screenshot_mode(include_ui);}
#include "photo_help_panel.h"
static uint32_t photo_help_top(uint32_t height){uint32_t top=height*18/100;if(top<24)top=24;if(height>32&&top>height-32)top=height-32;return top;}
static int photo_help_visible(void){return !menu.visible&&menu.photo_active&&!menu.photo_help_hidden&&(test_mode||photo_mode_blocks_input());}
static int fpv_hud_visible(void){return !menu.visible&&!photo_help_visible()&&menu.fpv_hud_pin&&photo_mode_fpv_active();}
static int hud_preview_photo(void){return menu.visible&&menu.hud_preview_mode==1;}
static int hud_preview_fpv(void){return menu.visible&&menu.hud_preview_mode==2;}
static int photo_replay_bar_mode(void){
#ifdef UFC4_OVERLAY
    return menu.photo_panel_page==3;
#else
    return 0;
#endif
}
static int notification_visible(void){return !menu.visible&&!screenshot_capturing()&&GetTickCount64()<toast_until&&status_text[0];}
#ifdef QUIT_MENU_TEST
__declspec(dllexport) void MenuTestEffects(const PhotoEffects *p,int active){EnterCriticalSection(&lock);if(p)menu.effects=*p;menu.photo_active=active;menu.photo_help_hidden=active==2?0:1;menu.visible=0;menu.draining=0;toast_until=0;test_photo_help_override=active;LeaveCriticalSection(&lock);}
#endif
#ifdef QUIT_MENU_TEST
__declspec(dllexport) int MenuTestPhotoPanel(uint32_t pad,unsigned keys){EnterCriticalSection(&lock);int save=photo_panel_controls(&menu,&pad,keys);int result=menu.photo_panel_page;if(save==PHOTO_PANEL_EFFECTS_CHANGED)action(MENU_PHOTO_EFFECTS_CHANGED);else if(save==PHOTO_PANEL_REPLAY_STEP_CHANGED)save_settings();LeaveCriticalSection(&lock);return result;}
#endif
__declspec(dllexport) BOOL Ufc6PhotoEffects(PhotoEffects *out){if(!out)return FALSE;EnterCriticalSection(&lock);*out=menu.effects;int active=menu.photo_active&&(test_mode||foreground());LeaveCriticalSection(&lock);return active;}
#include "photo_watermark_raster.h"
__declspec(dllexport) uint32_t Ufc6PhotoWatermark(void *out,uint32_t capacity){EnterCriticalSection(&lock);uint32_t result=photo_watermark_raster(&menu.effects,out,capacity);LeaveCriticalSection(&lock);return result;}
__declspec(dllexport) BOOL Ufc6OverlayBlend(void){
    EnterCriticalSection(&lock);
    int help=photo_help_visible()||hud_preview_photo(),fpv_hud=fpv_hud_visible()||hud_preview_fpv(),toast=notification_visible()&&!help&&!fpv_hud;
    int blend=0;
    if(menu.visible&&!help&&!fpv_hud&&!toast&&!menu.online_takeover)blend=2;
    else if(help||fpv_hud||(menu.visible&&(menu.online_takeover||preferences.backdrop_style==BACKDROP_GLASS)))blend=1;
    LeaveCriticalSection(&lock);
    return blend;
}
__declspec(dllexport) BOOL Ufc6OverlayScrim(int *mode,float *rgba){
    EnterCriticalSection(&lock);
    int preview=menu.visible&&menu.hud_preview_mode>0;
    int m=preferences.scrim_mode,op=preferences.scrim_opacity,pr=preferences.scrim_preset;
    LeaveCriticalSection(&lock);
    if(preview)return 0;
    if(m<0||m>2)m=1;
    if(op<0||op>85)op=20;
    if(pr<0||pr>4)pr=0;
    if(mode)*mode=m;
    if(rgba){rgba[0]=(float)pr+(m==2?10.f:0.f);rgba[1]=0.f;rgba[2]=0.f;rgba[3]=(float)op/100.f;}
    return m>0&&op>0;
}
__declspec(dllexport) BOOL Ufc6OverlayTakeover(void){EnterCriticalSection(&lock);int is_lobby=menu.page==PAGE_LOBBY||menu.page==PAGE_LOBBY_HOME||menu.page==PAGE_LOBBY_ACCOUNT||menu.page==PAGE_STREAM_PRESETS||menu.page==PAGE_HOST_FIGHT;int active=menu.visible&&menu.online_takeover&&is_lobby;LeaveCriticalSection(&lock);return active;}
__declspec(dllexport) void Ufc6OverlayPosition(uint32_t viewport_width,uint32_t viewport_height,uint32_t *x,uint32_t *y){
    EnterCriticalSection(&lock);int prev_p=hud_preview_photo(),prev_f=hud_preview_fpv(),help=photo_help_visible()||prev_p,fpv_hud=fpv_hud_visible()||prev_f,replay_bar=help&&!prev_p&&photo_replay_bar_mode(),toast=notification_visible()&&!help&&!fpv_hud,takeover=menu.visible&&menu.online_takeover;uint32_t width=render_width,height=render_height;
    uint32_t header=viewport_height*115/1440;if(header<72)header=72;
    uint32_t centered_x=viewport_width>width?(viewport_width-width)/2:0;
    uint32_t left_x=viewport_width>width+24?24:0;
    uint32_t right_x=viewport_width>width+24?viewport_width-width-24:0;
    uint32_t centered_y=viewport_height>height?(viewport_height-height)/2:0;
    uint32_t bottom_y=viewport_height>height+24?viewport_height-height-24:0;
    uint32_t bottom_guard=viewport_height*14/100;if(bottom_guard<110)bottom_guard=110;
    uint32_t bottom_safe_y=viewport_height>height+bottom_guard?viewport_height-height-bottom_guard:bottom_y;
    if(fpv_hud){
        int fpos=(menu.fpv_hud_style>=0&&menu.fpv_hud_style<4)?menu.fpv_hud_style:0;
        if(fpos==1){*x=right_x;*y=bottom_y;}
        else if(fpos==2){*x=left_x;*y=photo_help_top(viewport_height);}
        else if(fpos==3){*x=left_x;*y=bottom_y;}
        else{*x=right_x;*y=photo_help_top(viewport_height);}
        LeaveCriticalSection(&lock);
        return;
    }
    if(help&&!replay_bar){
        int pstyle=menu.photo_hud_style;
        if(!prev_p&&menu.photo_panel_page!=0&&pstyle!=3&&pstyle!=4){*x=right_x;*y=photo_help_top(viewport_height);}
        else if(pstyle==1){*x=right_x;*y=bottom_y;}
        else if(pstyle==2){*x=left_x;*y=photo_help_top(viewport_height);}
        else if(pstyle==3){*x=centered_x;*y=bottom_safe_y;}
        else if(pstyle==4){*x=left_x;*y=photo_help_top(viewport_height);}
        else{*x=right_x;*y=photo_help_top(viewport_height);}
        LeaveCriticalSection(&lock);
        return;
    }
    int top_sub = menu_modern_settings_page(&menu) && menu_is_top_edge_layout(&menu);
    int left_dock=((help&&!replay_bar)||(!help&&!toast&&menu.page==PAGE_MAIN&&(menu.layout_style==LAYOUT_SIDEBLADE||menu.layout_style==LAYOUT_BROADCAST)));
    int right_dock=(!help&&!toast&&(menu.page==PAGE_MAIN||top_sub)&&menu.layout_style==LAYOUT_CORNER_FLYOUT&&menu.page!=PAGE_FIGHTER_STATS);
    *x=left_dock?left_x:(right_dock||toast)?right_x:centered_x;
    uint32_t main_y=(menu.layout_style==LAYOUT_TOPBAR||menu.layout_style==LAYOUT_ISLAND||menu_is_top_edge_layout(&menu))?14:(menu.layout_style==LAYOUT_BOTTOMDOCK||menu.layout_style==LAYOUT_BROADCAST)?bottom_y:centered_y;
    *y=replay_bar?bottom_y:help?photo_help_top(viewport_height):toast?24:((menu.page==PAGE_MAIN&&menu.layout_style!=LAYOUT_CLASSIC)||top_sub?main_y:takeover&&viewport_height>header+height+12?header+12:centered_y);LeaveCriticalSection(&lock);
}
static void draw_notification(HDC dc,RECT r){
    wchar_t message[120];int box_style=0;
    EnterCriticalSection(&lock);paint_theme=current_theme;box_style=preferences.box_style;frame_font_index=(preferences.font_size-16)/2;lstrcpynW(message,status_text,120);LeaveCriticalSection(&lock);
    HBRUSH brush=CreateSolidBrush(paint_theme.background);FillRect(dc,&r,brush);DeleteObject(brush);SetBkMode(dc,TRANSPARENT);
    RECT card={2,2,r.right-2,r.bottom-2};
    row_surface(dc,card,box_style,box_style==3?14:8,paint_theme.surface,paint_theme.border);
    RECT edge={card.left+4,card.top+8,card.left+8,card.bottom-8};brush=CreateSolidBrush(paint_theme.accent);FillRect(dc,&edge,brush);DeleteObject(brush);
    RECT label={card.left+18,card.top+8,card.right-14,card.bottom-8};
    text(dc,wcslen(message)>48?font_small:font_main,message,label,paint_theme.text,DT_LEFT|DT_VCENTER|DT_WORDBREAK);
}
__declspec(dllexport) void Ufc6MenuExtent(uint32_t viewport_width,uint32_t viewport_height,uint32_t *width,uint32_t *height) {
    EnterCriticalSection(&lock);
    if(menu.visible&&menu.online_takeover&&viewport_width>160)
        menu.lobby_columns=lobby_columns_for_viewport(viewport_width);
    overlay_extent_for_canvas(menu_scale(&menu),menu_canvas_width(&menu),menu_canvas_height(&menu),viewport_width,viewport_height,width,height);
    if(menu.visible&&menu.online_takeover&&viewport_width>160&&viewport_height>160){
        uint32_t header=viewport_height*115/1440;if(header<72)header=72;
        uint32_t target_width=viewport_width*96/100,max_height=viewport_height-header-24;
        if(target_width>viewport_width-32)target_width=viewport_width-32;
        uint32_t logical_width=menu_canvas_width(&menu),logical_height=menu_canvas_height(&menu);
        uint32_t target_height=(uint32_t)((uint64_t)target_width*logical_height/logical_width);
        if(target_height>max_height){target_width=(uint32_t)((uint64_t)target_width*max_height/target_height);target_height=max_height;}
        *width=target_width;*height=target_height;
    }
    int prev_p=hud_preview_photo(),prev_f=hud_preview_fpv(),help=photo_help_visible()||prev_p,fpv_hud=fpv_hud_visible()||prev_f;
    if((help||fpv_hud||notification_visible())&&viewport_width>32&&viewport_height>32){
        int replay_bar=help&&!prev_p&&photo_replay_bar_mode();
        uint32_t lw=460,lh=92;
        if(help){
            if(replay_bar){lw=REPLAY_BAR_WIDTH;lh=REPLAY_BAR_HEIGHT;}
            else hud_canvas_size_for_style(0,menu.photo_hud_style,0,prev_p?0:menu.photo_panel_page,prev_p,&lw,&lh);
        }else if(fpv_hud){
            hud_canvas_size_for_style(1,menu.fpv_hud_style,prev_f?0:menu.fpv_hud_ghost,0,prev_f,&lw,&lh);
        }
        uint32_t w=lw*(uint32_t)menu_scale(&menu)/100,h=lh*(uint32_t)menu_scale(&menu)/100;
        if(w>viewport_width-32){h=(uint32_t)((uint64_t)h*(viewport_width-32)/w);w=viewport_width-32;}
        int side_docked=(help&&!replay_bar&&(menu.photo_hud_style>=3||(!prev_p&&menu.photo_panel_page!=0)))||(fpv_hud&&(prev_f||!menu.fpv_hud_ghost)&&menu.fpv_hud_style==4);
        uint32_t max_height=side_docked?(viewport_height-photo_help_top(viewport_height)-16):(viewport_height-32);
        if(h>max_height){w=(uint32_t)((uint64_t)w*max_height/h);h=max_height;}
        *width=w;*height=h;
    }
    render_width=*width;render_height=*height;
    LeaveCriticalSection(&lock);
}
static uint64_t raster_hash(uint64_t hash,const void *data,size_t length){
    const unsigned char *bytes=data;for(size_t i=0;i<length;++i){hash^=bytes[i];hash*=1099511628211ULL;}return hash;
}
static uint64_t menu_raster_signature(void){
    uint64_t hash=14695981039346656037ULL;
    EnterCriticalSection(&lock);
    hash=raster_hash(hash,&menu,sizeof(menu));hash=raster_hash(hash,&preferences,sizeof(preferences));hash=raster_hash(hash,&current_theme,sizeof(current_theme));hash=raster_hash(hash,&career,sizeof(career));
    if(menu.page==PAGE_LOBBY||menu.page==PAGE_LOBBY_HOME||menu.page==PAGE_LOBBY_ACCOUNT||menu.page==PAGE_STREAM_PRESETS||menu.page==PAGE_HOST_FIGHT){hash=raster_hash(hash,&lobby_view,sizeof(lobby_view));unsigned long long age_second=GetTickCount64()/1000;hash=raster_hash(hash,&age_second,sizeof(age_second));}
    LONG tuned[BLOOD_GROUP_COUNT];for(int g=0;g<BLOOD_GROUP_COUNT;++g)tuned[g]=InterlockedCompareExchange(&blood_gore_applied[g],0,0);hash=raster_hash(hash,tuned,sizeof(tuned));
    hash=raster_hash(hash,live_status,sizeof(live_status));hash=raster_hash(hash,live_enabled,sizeof(live_enabled));
    int fpv_live=fpv_hud_visible(),capturing=screenshot_capturing();
    int owner[]={raw_navigation,raw_owner,menu_device,gamebar_conflict,settings_save_failed,!capturing&&GetTickCount64()<status_until,!capturing&&GetTickCount64()<toast_until,
        menu_device>=0&&devices[menu_device].used?native_player(&devices[menu_device]):0,fpv_live,capturing};
    hash=raster_hash(hash,owner,sizeof(owner));hash=raster_hash(hash,status_text,(wcslen(status_text)+1)*sizeof(wchar_t));
    hash=raster_hash(hash,last_screenshot_name,(wcslen(last_screenshot_name)+1)*sizeof(wchar_t));
    LeaveCriticalSection(&lock);
    if(fpv_live){
        float fp=0.f,fh=0.f,ff=0.f,fg=0.f;int ffov=90,fhh=1,fauto=0;
        photo_mode_fpv_get_tune(&fp,&fh,&ff,&ffov,&fg);
        photo_mode_fpv_get_extras(&fhh,&fauto);
        int fpv_ints[]={photo_mode_fpv_get(),photo_mode_fpv_eye_locked(),photo_mode_fpv_get_feel(),ffov,fhh,fauto};
        float fpv_flts[]={fp,fh,ff,fg};
        hash=raster_hash(hash,fpv_ints,sizeof(fpv_ints));
        hash=raster_hash(hash,fpv_flts,sizeof(fpv_flts));
    }
    wchar_t message[512];int state;
#ifdef QUIT_MENU_TEST
    if(test_mode){state=test_game_icons;message[0]=0;}else
#endif
    state=game_icons_status(message,512);
    hash=raster_hash(hash,&state,sizeof(state));hash=raster_hash(hash,message,(wcslen(message)+1)*sizeof(wchar_t));
    if(!test_mode){state=startup_assets_status(message,512);hash=raster_hash(hash,&state,sizeof(state));hash=raster_hash(hash,message,(wcslen(message)+1)*sizeof(wchar_t));}
    state=save_backups_state(message,512);
    hash=raster_hash(hash,&state,sizeof(state));hash=raster_hash(hash,message,(wcslen(message)+1)*sizeof(wchar_t));
    return hash;
}
__declspec(dllexport) BOOL Ufc6RenderMenu(void *destination,uint32_t size) {
    EnterCriticalSection(&lock);
    int prev_p=hud_preview_photo(),prev_f=hud_preview_fpv();
    int help=photo_help_visible()||prev_p,fpv_hud=fpv_hud_visible()||prev_f,toast=notification_visible()&&!help&&!fpv_hud;
    int takeover=menu.visible&&menu.online_takeover&&game_window&&IsWindowVisible(game_window)&&!IsIconic(game_window);
    int visible=(menu.visible||toast||help||fpv_hud)&&(test_mode||foreground()||takeover)&&font_body!=NULL;
    uint32_t width=render_width,height=render_height;
    uint32_t canvas_width=menu_canvas_width(&menu),canvas_height=menu_canvas_height(&menu);
    int floating_alpha = menu.visible && !help && !fpv_hud && !toast && !takeover && menu.layout_style != LAYOUT_CLASSIC;
    int hud_style = fpv_hud ? menu.fpv_hud_style : menu.photo_hud_style;
    int hud_ghost = prev_f ? 0 : menu.fpv_hud_ghost;
    int hud_photo_page = prev_p ? 0 : menu.photo_panel_page;
    int hud_op = menu_hud_opacity(&menu);
    int glass_hud = fpv_hud || (help && (prev_p || !photo_replay_bar_mode()) && menu.photo_hud_style != 4 && (hud_photo_page == 0 || menu.photo_hud_style == 3));
    LeaveCriticalSection(&lock);
    if(!visible||!width||!height)return FALSE;
    if(!destination)return TRUE;
    size_t bytes=(size_t)width*height*4;
    if(size<bytes)return FALSE;
    /* Render vector geometry and TrueType glyphs at 2x the FINAL pixel size.
       Downsampling smooths outlines without magnifying a fixed bitmap. */
    static HDC dc,target;
    static HBITMAP bitmap,output;
    static HGDIOBJ original_bitmap,original_output;
    static void *pixels,*output_pixels;
    static uint32_t bitmap_width,bitmap_height;
    static uint64_t cached_signature;static int have_frame;
    uint64_t signature=menu_raster_signature();
    if(!dc||!target||bitmap_width!=width||bitmap_height!=height){
        have_frame=0;
        if(bitmap){SelectObject(dc,original_bitmap);DeleteObject(bitmap);bitmap=NULL;}
        if(output){SelectObject(target,original_output);DeleteObject(output);output=NULL;}
        if(!dc)dc=CreateCompatibleDC(NULL);
        if(!target)target=CreateCompatibleDC(NULL);
        BITMAPINFO info={0};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth=(LONG)(width*2);info.bmiHeader.biHeight=-(LONG)(height*2);
        info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
        if(dc)bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,NULL,0);
        info.bmiHeader.biWidth=(LONG)width;info.bmiHeader.biHeight=-(LONG)height;
        if(target)output=CreateDIBSection(target,&info,DIB_RGB_COLORS,&output_pixels,NULL,0);
        if(!dc||!target||!bitmap||!output){
            if(bitmap)DeleteObject(bitmap);if(output)DeleteObject(output);
            if(dc)DeleteDC(dc);if(target)DeleteDC(target);
            dc=NULL;target=NULL;bitmap=NULL;output=NULL;return FALSE;
        }
        original_bitmap=SelectObject(dc,bitmap);original_output=SelectObject(target,output);
        bitmap_width=width;bitmap_height=height;
    }
    if(have_frame&&cached_signature==signature){memcpy(destination,output_pixels,bytes);return TRUE;}
    uint32_t lw=canvas_width,lh=canvas_height;
    if(help){
        if(!prev_p&&photo_replay_bar_mode()){lw=REPLAY_BAR_WIDTH;lh=REPLAY_BAR_HEIGHT;}
        else hud_canvas_size_for_style(0,hud_style,0,hud_photo_page,prev_p,&lw,&lh);
    }else if(fpv_hud){
        hud_canvas_size_for_style(1,hud_style,hud_ghost,0,prev_f,&lw,&lh);
    }else if(toast){
        lw=420;lh=80;
    }
    SetMapMode(dc,MM_ANISOTROPIC);SetWindowExtEx(dc,(int)lw,(int)lh,NULL);
    SetViewportExtEx(dc,(int)width*2,(int)height*2,NULL);
    SetViewportOrgEx(dc, 0, 0, NULL);
    RECT r={0,0,(LONG)lw,(LONG)lh};
    if(help)draw_photo_help(dc,r);else if(fpv_hud)draw_fpv_hud(dc,r);else if(toast)draw_notification(dc,r);else draw_menu(dc,r);
    GdiFlush();
    SetMapMode(dc,MM_TEXT);SetMapMode(target,MM_TEXT);
    SetStretchBltMode(target,HALFTONE);SetBrushOrgEx(target,0,0,NULL);
    if(!StretchBlt(target,0,0,(int)width,(int)height,dc,0,0,(int)width*2,(int)height*2,SRCCOPY))return FALSE;
    GdiFlush();
    unsigned char *p=output_pixels;
    int bg_b=(int)GetBValue(paint_theme.background),bg_g=(int)GetGValue(paint_theme.background),bg_r=(int)GetRValue(paint_theme.background);
    int glass_a=hud_op*255/100;if(glass_a<50)glass_a=50;if(glass_a>240)glass_a=240;
    for(size_t i=0;i<bytes;i+=4){
        int delta=abs((int)p[i]-bg_b);int v=abs((int)p[i+1]-bg_g);if(v>delta)delta=v;v=abs((int)p[i+2]-bg_r);if(v>delta)delta=v;if(delta>80)delta=80;
        if(takeover)p[i+3]=255;
        else if(glass_hud){
            if(delta<=4)p[i+3]=0;
            else if(delta<=28)p[i+3]=(unsigned char)glass_a;
            else p[i+3]=(unsigned char)(glass_a+(255-glass_a)*(delta-28)/52);
        }
        else if(floating_alpha)p[i+3]=(delta<=4)?0:(unsigned char)(235+20*delta/80);
        else p[i+3]=(unsigned char)(help?184+71*delta/80:255);
    }
    memcpy(destination,output_pixels,bytes);cached_signature=signature;have_frame=1;
    return TRUE;
}
static LRESULT CALLBACK overlay_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_PAINT) { paint(w); return 0; }
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (msg == WM_CLOSE) { PostThreadMessageW(ui_thread, WM_MENU_TOGGLE, 0, 0); return 0; }
    if (msg == WM_LBUTTONUP) {
        int y = (short)HIWORD(lp), x = (short)LOWORD(lp);
        RECT r; GetClientRect(w, &r);
        if(r.right<=0||r.bottom<=0)return 0;
        EnterCriticalSection(&lock);uint32_t logical_width=menu_canvas_width(&menu),logical_height=menu_canvas_height(&menu);LeaveCriticalSection(&lock);
        x=(int)((int64_t)x*logical_width/r.right);
        y=(int)((int64_t)y*logical_height/r.bottom);
        EnterCriticalSection(&lock);
        if(menu.page==PAGE_LOBBY||menu.page==PAGE_LOBBY_HOME||menu.page==PAGE_STREAM_PRESETS||menu.page==PAGE_HOST_FIGHT){lobby_click_logical(x,y);LeaveCriticalSection(&lock);return 0;}
        int selected=-1;
        int first=menu_first_row(&menu);
        for(int i=0;i<menu_rows(&menu);++i){
            if(menu_scroll_page(menu.page)&&(i<first||i>=first+menu_visible_rows(&menu)))continue;
            if(menu.page==PAGE_FIGHT_REPORT){
                int top=332+i*50;
                if(y>=top&&y<top+42)selected=i;
                continue;
            }
            if(menu_modern_settings_page(&menu)||menu_modern_dialog_page(&menu)||menu_modern_welcome_page(&menu)){
                int idx=i-first;
                int top=menu_modern_welcome_page(&menu)?521:menu_modern_dialog_page(&menu)?304+idx*50:126+idx*48;
                int row_h=menu_modern_settings_page(&menu)?42:44;
                if(y>=top&&y<top+row_h)selected=i;
                continue;
            }
            int top,height;row_geometry(menu.page,i,first,menu.lobby_room_count,lobby_grid_columns(&menu),lobby_visible_rooms(&menu),menu.online_takeover,&top,&height);if(y>=top&&y<top+height)selected=i;
        }
        if (selected >= 0 && x >= 36 && x < (int)menu_canvas_width(&menu)-36 && menu.armed) {
            menu.selection = selected;
            action(menu_button(&menu, PAD_A, 1));
        }
        LeaveCriticalSection(&lock);
        return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}
static void position_overlay(void) {
    if(!test_mode){if(overlay)ShowWindow(overlay,SW_HIDE);return;}
    if(InterlockedCompareExchange(&vulkan_active,0,0))return;
    RECT r; GetWindowRect(game_window, &r);
    uint32_t width,height;Ufc6MenuExtent((uint32_t)(r.right-r.left),(uint32_t)(r.bottom-r.top),&width,&height);
    SetWindowPos(overlay, HWND_TOPMOST,
                 r.left + (r.right-r.left-width)/2,
                 r.top + (r.bottom-r.top-height)/2,
                 width, height, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
static void toggle_menu(void) {
    EnterCriticalSection(&lock);
    if (menu.visible) {
        action(menu_close(&menu,MENU_RESUME));
    } else if (!menu.draining) {
        menu_show(&menu);if(photo_mode_blocks_input())menu.page=PAGE_PHOTO;
        else if(welcome_pending&&!test_mode){menu.page=PAGE_WELCOME;welcome_pending=0;}
        menu_device=-1;wait_guide_release=0;
        raw_owner=-1;raw_previous=0;raw_navigation=0;
        for(int slot=0;slot<4;++slot){raw_idle_previous[slot]=raw_connected[slot]?raw_menu_buttons(slot):0;if(raw_connected[slot])raw_navigation=1;}
        neutralize(); action(MENU_OPEN);
    }
    LeaveCriticalSection(&lock);
}
static int guide_down(void) {
#ifdef QUIT_MENU_TEST
    if(test_mode&&!test_raw_input){guide_source=-1;return test_guide;}
#endif
    guide_source=-1;
    for(DWORD i=0;i<4;++i){
#ifdef QUIT_MENU_TEST
        if(!test_mode||!test_raw_input)
#endif
        raw_connected[i]=xstate&&xstate(i,&raw_states[i])==ERROR_SUCCESS;
        if(raw_connected[i]&&raw_allowed((int)i)&&(raw_states[i].Gamepad.wButtons&0x0400)&&guide_source<0)guide_source=(int)i;
    }
    return guide_source>=0;
}
static uint32_t raw_menu_buttons(int slot){
    uint32_t buttons=xinput_menu_buttons(raw_states[slot].Gamepad.wButtons);
    if(!menu.capturing){
        buttons|=xinput_menu_stick(raw_states[slot].Gamepad.sThumbLX,raw_states[slot].Gamepad.sThumbLY);
        buttons|=xinput_menu_triggers(raw_states[slot].Gamepad.bLeftTrigger,raw_states[slot].Gamepad.bRightTrigger);
    }
    return buttons;
}
static void start_photo(void);
static void poll_photo(int active);
static int photo_shortcut_entry_queued,photo_page_request;
static int photo_help_visible(void);
static int fpv_hud_visible(void);
static void status_with_key(const wchar_t *message,int id){
    wchar_t key[40],line[120];binding_hint(id,key,40);
    swprintf(line,120,key[0]?L"%ls (%ls).":L"%ls.",message,key);status(line);
}
/* Shortcuts that change one option without opening the menu. */
static int run_quick_binding(int id){
    int changed=0,value=0;
    if(id==BIND_FIGHT_SPEED){
        static const wchar_t *names[]={L"Fight speed: 0.50x Slow-Mo",L"Fight speed: 0.75x Tactical",L"Fight speed: 1.0x Normal",L"Fight speed: 1.25x Fast",L"Fight speed: 1.50x Turbo"};
        if(!live_cheats_fight_ready())return 1;
        EnterCriticalSection(&lock);if(!menu.visible&&!menu.photo_active){value=menu.fight_speed=(menu.fight_speed+1)%5;changed=1;}LeaveCriticalSection(&lock);
        if(changed){photo_mode_set_fight_speed(value,1);save_settings();status_with_key(names[value],id);}
        return 1;
    }
    if(id==BIND_CAMERA){
        static const wchar_t *names[]={L"Camera: Off",L"Camera: Fighter 1 FPV",L"Camera: Fighter 2 FPV",L"Camera: Ref-Cam",L"Camera: Ringside"};
        if(!live_cheats_fight_ready())return 1;
        EnterCriticalSection(&lock);if(!menu.visible&&!menu.photo_active){value=menu.fpv_mode=(menu.fpv_mode+1)%5;changed=1;}LeaveCriticalSection(&lock);
        if(changed){photo_mode_fpv_set(value);status_with_key(names[value],id);}
        return 1;
    }
    if(id==BIND_HIDE_HUD){
        EnterCriticalSection(&lock);if(!menu.photo_active){value=menu.hide_game_hud=!menu.hide_game_hud;changed=1;}LeaveCriticalSection(&lock);
        if(changed){
            photo_mode_set_live_hide_hud(value,live_cheats_fight_ready());save_settings();
            if(!value){wchar_t key[40],line[120];binding_hint(id,key,40);swprintf(line,120,key[0]?L"Game HUD restored (%ls to hide).":L"Game HUD restored.",key);status(line);}
        }
        return 1;
    }
    if(id==BIND_HUD_STYLE){
        EnterCriticalSection(&lock);
        if(photo_help_visible()){menu.photo_hud_style=(menu.photo_hud_style+1)%5;changed=1;}
        else if(!menu.visible&&photo_mode_fpv_active()){menu.fpv_hud_style=(menu.fpv_hud_style+1)%4;menu.fpv_hud_ghost=0;changed=1;}
        LeaveCriticalSection(&lock);
        if(changed)save_settings();
        return 1;
    }
    if(id==BIND_HUD_GLASS){
        EnterCriticalSection(&lock);
        if(photo_help_visible()||fpv_hud_visible()){int opacity=menu_hud_opacity(&menu)+10;menu.hud_opacity=opacity>85?25:opacity;changed=1;}
        LeaveCriticalSection(&lock);
        if(changed)save_settings();
        return 1;
    }
    if(id==BIND_FPV_FEEL||id==BIND_FPV_HEAD||id==BIND_FPV_SWITCH){
        EnterCriticalSection(&lock);int ready=!menu.visible&&!menu.photo_active;LeaveCriticalSection(&lock);
        if(!ready||!photo_mode_fpv_active())return 1;
        if(id==BIND_FPV_FEEL){
            static const wchar_t *names[]={L"FPV head feel: Gimbal",L"FPV head feel: Natural",L"FPV head feel: Helmet Cam"};
            value=(photo_mode_fpv_get_feel()+1)%3;photo_mode_fpv_set_feel(value);
            EnterCriticalSection(&lock);menu.fpv_head_feel=value;LeaveCriticalSection(&lock);
            status_with_key(names[value],id);
        }else if(id==BIND_FPV_HEAD){
            int automatic=0;photo_mode_fpv_get_extras(&value,&automatic);value=!value;photo_mode_fpv_set_extras(value,automatic);
            EnterCriticalSection(&lock);menu.fpv_hide_head=value;LeaveCriticalSection(&lock);
            status_with_key(value?L"FPV head: Hidden":L"FPV head: Visible",id);
        }else if((value=photo_mode_fpv_switch_fighter())!=0){
            EnterCriticalSection(&lock);if(menu.fpv_mode==1||menu.fpv_mode==2)menu.fpv_mode=value;LeaveCriticalSection(&lock);
            status_with_key(value==2?L"Camera: Fighter 2 FPV":L"Camera: Fighter 1 FPV",id);
        }
        return 1;
    }
    return id==BIND_PHOTO_PAGE; /* Consumed by the photo input poll. */
}
static void run_binding(int id){
    if(id<0||id>=BIND_COUNT||(!test_mode&&!foreground())||input_redirected()||launcher_setup_active)return;
    EnterCriticalSection(&lock);int blocked=menu.capturing||menu.draining||menu.shutdown_holding||menu.shutdown_countdown;LeaveCriticalSection(&lock);if(blocked)return;
    if(id==BIND_OPEN){toggle_menu();return;}
    if(id==BIND_SCREENSHOT){request_screenshot();return;}
    if(id==BIND_PHOTO){start_photo();return;}
    if(run_quick_binding(id))return;
    if(photo_mode_blocks_input())photo_mode_command(PHOTO_STOP);
    EnterCriticalSection(&lock);
    if(!menu.visible){menu_show(&menu);reset_menu_owner();neutralize();}
    if(id==BIND_CHEATS&&menu_is_top_edge_layout(&menu)){menu.page=PAGE_MAIN;menu.topbar_tab=TOPBAR_CHEATS;menu.cheats_subtab=0;}
    else if(id==BIND_SETTINGS&&menu_is_top_edge_layout(&menu)){menu.page=PAGE_MAIN;menu.topbar_tab=TOPBAR_SETTINGS;menu.settings_subtab=0;}
    else menu.page=id==BIND_SEARCH?PAGE_FAVORITE_SEARCH:id==BIND_CHEATS?(menu.layout_style!=LAYOUT_CLASSIC?PAGE_FIGHTER_STATS:PAGE_CHEATS):id==BIND_SETTINGS?(menu.settings_legacy?PAGE_SETTINGS:PAGE_SETTINGS_HOME):id==BIND_BACKUP?PAGE_BACKUPS:id==BIND_RESTART?PAGE_RESTART:id==BIND_QUIT?PAGE_QUIT:id==BIND_REBOOT?PAGE_REBOOT:PAGE_SHUTDOWN;
    if(id==BIND_CHEATS&&menu.page==PAGE_FIGHTER_STATS)menu.stat_category=0;
    if(id==BIND_SEARCH){menu.fav_search_mode=1;menu.fav_search_category=FAV_CAT_ALL;menu.fav_search_query[0]=0;}
    menu.selection=0;menu.armed=0;menu_cancel_shutdown(&menu);action(MENU_OPEN);
    if(id==BIND_BACKUP)action(MENU_BACKUP_CREATE);
    LeaveCriticalSection(&lock);
}
static void poll_action_bindings(uint64_t now,int active,int controller_active){
    unsigned char keys[256]={0};
    unsigned char key_pressed[256]={0};
#ifdef QUIT_MENU_TEST
    if(test_mode)memcpy(keys,test_keys,sizeof(keys));else
#endif
    {
        for(int k=0;k<256;++k){int needed=menu.auto_icons||menu.key_capturing||k==VK_CONTROL||k==VK_MENU||k==VK_SHIFT;
            for(int id=0;id<BIND_COUNT&&!needed;++id)needed=(preferences.actions[id].key&255)==(unsigned)k;
            if(needed){SHORT state=GetAsyncKeyState(k);keys[k]=(state&0x8000)!=0;key_pressed[k]=(state&1)!=0;}
        }
    }
    static unsigned char icon_keys[256];
    int keyboard_icon_input=0;
    for(int k=8;k<256;++k)if(keys[k]&&!icon_keys[k]&&k!=VK_SHIFT&&k!=VK_CONTROL&&k!=VK_MENU&&!(k>=VK_LSHIFT&&k<=VK_RMENU))keyboard_icon_input=1;
    memcpy(icon_keys,keys,sizeof(icon_keys));
    if(active&&menu.auto_icons&&keyboard_icon_input)menu.detected_icons=OVERLAY_ICONS_KEYBOARD;
    if(menu.key_capturing){
        if(!active){key_capture_ready=0;captured_key=0;return;}
        int held=0;for(int k=8;k<256;++k)if(keys[k]&&k!=VK_SHIFT&&k!=VK_CONTROL&&k!=VK_MENU&&!(k>=VK_LSHIFT&&k<=VK_RMENU))held=1;
        if(!key_capture_ready){if(!held)key_capture_ready=1;return;}
        if(keys[VK_ESCAPE]){menu.capturing=menu.key_capturing=0;menu.armed=0;captured_key=0;return;}
        if(!captured_key&&held)for(int k=8;k<256;++k)if(keys[k]&&k!=VK_SHIFT&&k!=VK_CONTROL&&k!=VK_MENU&&!(k>=VK_LSHIFT&&k<=VK_RMENU)){
            captured_key=(uint32_t)k|(keys[VK_CONTROL]?KEY_CTRL:0)|(keys[VK_MENU]?KEY_ALT:0)|(keys[VK_SHIFT]?KEY_SHIFT:0);break;}
        if(captured_key&&!keys[captured_key&255]){uint32_t value=captured_key;captured_key=0;menu.capturing=menu.key_capturing=0;menu.armed=0;save_binding(menu.binding_action,1,value);}
        return;
    }
    int enabled=active&&!menu.capturing&&!menu.draining&&!launcher_setup_active&&!menu.shutdown_holding&&!menu.shutdown_countdown;
    for(int id=0;id<BIND_COUNT;++id){
        int fired=id==BIND_PHOTO?binding_poll_photo_key(&key_bindings[id],preferences.actions[id].key,keys,key_pressed[preferences.actions[id].key&255],enabled,photo_mode_blocks_input()):binding_poll_key(&key_bindings[id],preferences.actions[id].key,keys,enabled);
        if(id)for(int slot=0;slot<20;++slot){uint32_t buttons=0;int allowed=0;
            if(slot<16){buttons=devices[slot].used?devices[slot].buttons:0;allowed=devices[slot].used&&native_allowed(&devices[slot]);}
            else{int pad=slot-16;buttons=raw_connected[pad]?xinput_menu_buttons(raw_states[pad].Gamepad.wButtons):0;allowed=raw_connected[pad]&&raw_allowed(pad);}
            if(binding_poll_pad(&pad_bindings[id][slot],preferences.actions[id].pad,buttons,now,enabled&&controller_active&&allowed))fired=1;
        }
        if(fired&&id==BIND_PHOTO){
            /* Stop before the next game frame is composed. A queued toggle can be
               handled after the native replay UI has already reclaimed focus. */
            if(photo_mode_blocks_input()){
                log_line("Photo Mode shortcut exit requested.");
                photo_mode_command(PHOTO_STOP);
            }else if(!photo_mode_stop_pending()&&!photo_shortcut_entry_queued){
                photo_shortcut_entry_queued=1;
                log_line("Photo Mode shortcut entry requested.");
                if(!PostThreadMessageW(ui_thread,WM_BINDING_ACTION,id,0))photo_shortcut_entry_queued=0;
            }
        }else if(fired&&id==BIND_PHOTO_PAGE)photo_page_request=menu.photo_active&&!menu.visible;
        else if(fired&&(binding_scope(id)&(menu.photo_active?BIND_IN_PHOTO:BIND_IN_FIGHT)))PostThreadMessageW(ui_thread,WM_BINDING_ACTION,id,0);
    }
}
/* Photo controls are polled from one controller only; never combine pads. */
static int photo_pad=-1,photo_armed,photo_last_state;
static uint32_t photo_previous;
static unsigned photo_previous_keys;
static float photo_axis(float value){float a=fabsf(value);return a<.18f?0:(value<0?-1:1)*fminf(1,(a-.18f)/.82f);}
static void start_photo(void){
    if(photo_mode_stop_pending())return;
    if(photo_mode_blocks_input()){photo_mode_command(PHOTO_STOP);return;}
    EnterCriticalSection(&lock);
    photo_pad=raw_owner>=0?16+raw_owner:menu_device>=0&&devices[menu_device].used?menu_device:-1;
    if(photo_pad<0){for(int i=0;i<4;++i)if(raw_connected[i]&&raw_allowed(i)){photo_pad=16+i;break;}}
    if(photo_pad<0){for(int i=0;i<16;++i)if(devices[i].used&&native_allowed(&devices[i])){photo_pad=i;break;}}
    ReplaySnapshot playback;replay_snapshot(&playback);
    int ready=!test_mode&&(playback.available||live_cheats_fight_ready());
    int result=photo_mode_start(ready);
    if(result>0){
        neutralize();if(menu.visible)action(menu_close(&menu,MENU_RESUME));
        photo_armed=0;photo_previous=0;photo_previous_keys=0;menu.photo_panel_page=0;
        status(L"Starting Photo Mode. Esc exits; F10 opens controls.");
    }else {
        status(result==PHOTO_START_BUILD?L"Photo Mode is unavailable on this engine build.":result==PHOTO_START_HOOKS?L"Photo Mode hooks could not load. Restart the game and retry.":L"Photo Mode needs a running fight or practice session.");
        log_line(result==PHOTO_START_HOOKS?"Photo Mode start rejected: native hook installation failed.":result==PHOTO_START_BUILD?"Photo Mode start rejected: unsupported engine.":"Photo Mode start rejected: no fresh fighter-presence observation.");
    }
    LeaveCriticalSection(&lock);
}
static void photo_freeze_action(void){
    ReplaySnapshot replay;replay_snapshot(&replay);
    if(replay.available)replay_toggle_pause();else photo_mode_command(PHOTO_FREEZE);
}
static int photo_key(int key){
    /* User shortcuts take priority over built-in photo controls. */
    for(int i=0;i<BIND_COUNT;++i)if((binding_scope(i)&BIND_IN_PHOTO)&&preferences.actions[i].key&&(preferences.actions[i].key&255)==(unsigned)key)return 0;
    return !!(GetAsyncKeyState(key)&0x8000);
}
static void poll_photo(int active){
#ifdef QUIT_MENU_TEST
    if(test_photo_help_override){if(photo_page_request){uint32_t pad=0;photo_page_request=0;photo_panel_controls(&menu,&pad,PHOTO_PANEL_PAGE_KEY);}return;}
#endif
    PhotoSnapshot snap;photo_mode_snapshot(&snap);
    replay_offer_decisions(menu.decision_replays);
    static unsigned decision_events;unsigned events=replay_decision_events();if(events!=decision_events){decision_events=events;log_line("Decision replay fallback applied using validated native clips.");}
    menu.photo_active=photo_mode_blocks_input();replay_poll(active,menu.photo_active);
    ReplaySnapshot replay;replay_snapshot(&replay);menu.replay_ready=replay.available;menu.replay_paused=replay.paused;menu.replay_position_ms=replay.position_ms;menu.replay_duration_ms=replay.duration_ms;menu.replay_extended=replay.extended;menu.replay_range_failed=replay.range_failed;menu.replay_coverage_known=replay.coverage_known;menu.replay_coverage_ms=replay.coverage_ms;menu.replay_coverage_pending=replay.coverage_pending;
    if(!test_mode&&!menu.photo_active&&(menu.fpv_auto_trigger||photo_mode_fpv_get()))photo_mode_fpv_tick_auto(live_cheats_fight_ready(),replay.available,fight_report_match_state());
    if(menu.photo_panel_page==3&&replay.available&&!replay.coverage_known)replay_request_coverage();
    menu.photo_frozen=replay.available?replay.paused:snap.frozen;menu.photo_fov=snap.fov;menu.photo_hud=snap.hud_hidden;menu.photo_cage=snap.cage_visible;
    if(snap.state!=photo_last_state){
        char cage_log[180];snprintf(cage_log,sizeof(cage_log),"Photo Mode state=%d cage_hooks=%d panels=%d visible=%d writes=%d restored=%d",snap.state,snap.cage_available,snap.cage_count,snap.cage_visible,snap.cage_writes,snap.cage_restores);log_line(cage_log);
        log_timeline(snap.state==2?"photo_entered":snap.state==3?"photo_restored":"photo_state_other");
        if(snap.state==2)status(L"Photo Mode On. F10: tools. Esc: exit.");
        else if(photo_last_state==2&&snap.state==3)status(L"Photo Mode Off. Gameplay restored.");
        else if(snap.state<0)status(L"Photo Mode could not take camera control.");
        photo_last_state=snap.state;
    }
    PhotoInput in={0};in.speed=menu_photo_speed_mult(&menu);uint32_t buttons=0;int connected=1;
    if(menu.photo_active&&photo_pad>=16){int slot=photo_pad-16;connected=raw_connected[slot]&&raw_allowed(slot);
        if(connected){XINPUT_GAMEPAD *p=&raw_states[slot].Gamepad;buttons=xinput_menu_buttons(p->wButtons);
            in.right=photo_axis(p->sThumbLX/32767.f);in.forward=photo_axis(p->sThumbLY/32767.f);
            in.yaw=-photo_axis(p->sThumbRX/32767.f);in.pitch=photo_axis(p->sThumbRY/32767.f);
            in.zoom=photo_axis(p->bLeftTrigger/255.f)-photo_axis(p->bRightTrigger/255.f);}}
    else if(menu.photo_active&&photo_pad>=0){InputDevice *p=&devices[photo_pad];connected=p->used&&native_allowed(p);
        if(connected){buttons=p->buttons;in.right=photo_axis((p->axes[0]-128)/127.f);in.forward=-photo_axis((p->axes[1]-128)/127.f);
            in.yaw=-photo_axis((p->axes[2]-128)/127.f);in.pitch=-photo_axis((p->axes[3]-128)/127.f);
            in.zoom=photo_axis(p->axes[4]/255.f)-photo_axis(p->axes[5]/255.f);}}
    if(menu.photo_active&&!connected)photo_mode_command(PHOTO_STOP);
    unsigned keys=0;
    if(active&&menu.photo_active&&!menu.visible&&!menu.draining){
        if(!buttons)photo_armed=1;
        in.up=(!!(buttons&PAD_RB))-(!!(buttons&PAD_LB));
        in.right+=photo_key('L')-photo_key('J');in.forward+=photo_key('I')-photo_key('K');in.up+=photo_key('U')-photo_key('O');
        in.yaw+=photo_key(VK_LEFT)-photo_key(VK_RIGHT);in.pitch+=photo_key(VK_UP)-photo_key(VK_DOWN);
        in.zoom+=photo_key(VK_NEXT)-photo_key(VK_PRIOR);in.fast=photo_key(VK_SHIFT);
        keys=(photo_key('P')?1u:0)|(photo_key(VK_HOME)?2u:0)|(photo_key(VK_ESCAPE)?4u:0)|(photo_key('H')?8u:0)|(photo_key(VK_TAB)?16u:0)|(photo_key('C')?32u:0)|(photo_key('W')?PHOTO_PANEL_UP_KEY:0)|(photo_key('S')?PHOTO_PANEL_DOWN_KEY:0)|(photo_key('A')?PHOTO_PANEL_LEFT_KEY:0)|(photo_key('D')?PHOTO_PANEL_RIGHT_KEY:0);
        unsigned pressed=(keys&~photo_previous_keys)|(photo_page_request?PHOTO_PANEL_PAGE_KEY:0);photo_page_request=0;uint32_t pad=photo_armed?buttons&~photo_previous:0;
        for(int id=0;id<BIND_COUNT;++id)if((binding_scope(id)&BIND_IN_PHOTO)&&preferences.actions[id].pad&&(buttons&preferences.actions[id].pad)==preferences.actions[id].pad){pad=0;memset(&in,0,sizeof(in));break;}
        if((pressed&16)||((pad&PAD_DOWN)&&!photo_panel_editing(&menu))){menu.photo_help_hidden=!menu.photo_help_hidden;pad&=~PAD_DOWN;}
        if(photo_panel_editing(&menu)&&menu.photo_panel_page==3)in.up=photo_key('U')-photo_key('O');
        int panel_action=photo_panel_controls(&menu,&pad,pressed);
        if(panel_action==PHOTO_PANEL_EFFECTS_CHANGED)action(MENU_PHOTO_EFFECTS_CHANGED);
        else if(panel_action==PHOTO_PANEL_REPLAY_STEP_CHANGED)save_settings();
        else if(panel_action==PHOTO_PANEL_REPLAY_SPEED)replay_set_speed(menu.replay_speed_index);
        else if(panel_action==PHOTO_PANEL_REPLAY_RANGE)replay_toggle_range();
        else if(panel_action==PHOTO_PANEL_REPLAY_TOGGLE)replay_toggle_pause();
        else if(panel_action==PHOTO_PANEL_REPLAY_BACK)replay_step_ms(-1,menu_replay_step_ms(&menu));
        else if(panel_action==PHOTO_PANEL_REPLAY_FORWARD)replay_step_ms(1,menu_replay_step_ms(&menu));
        else if(panel_action==PHOTO_PANEL_PRESET_SAVE){
            if(snap.state!=2||snap.fov<20)status(L"Camera is busy. Try saving the preset again.");
            else {int slot=menu.photo_preset_slot;PhotoPreset saved;photo_preset_capture(&saved,&menu.effects,snap.fov,snap.hud_hidden,snap.cage_visible);
                if(photo_preset_save(&saved,slot,settings_path)){menu.photo_presets[slot]=saved;status(L"Photo preset saved.");}
                else status(L"Could not save the photo preset.");}
        }
        else if(panel_action==PHOTO_PANEL_PRESET_LOAD){
            int fov,hud,cage,slot=menu.photo_preset_slot;
            if(snap.state!=2)status(L"Enter Photo Mode before applying a preset.");
            else if(!photo_preset_apply(&menu.photo_presets[slot],&menu.effects,&fov,&hud,&cage))status(L"This preset slot is empty.");
            else {photo_mode_set_fov(fov);if(hud!=snap.hud_hidden)photo_mode_command(PHOTO_HUD);if(cage!=snap.cage_visible)photo_mode_command(PHOTO_CAGE);save_settings();status(L"Photo preset applied.");}
        }
#ifdef UFC4_OVERLAY
        {
            static ULONGLONG scrub_hold_start, scrub_next_tick;
            int hold_l = !!(buttons & PAD_LEFT) || !!(keys & PHOTO_PANEL_LEFT_KEY);
            int hold_r = !!(buttons & PAD_RIGHT) || !!(keys & PHOTO_PANEL_RIGHT_KEY);
            if (menu.photo_panel_page == 3 && menu.replay_ready && menu.photo_replay_row == 1 && (hold_l ^ hold_r)) {
                ULONGLONG now_t = GetTickCount64();
                if (!scrub_hold_start) { scrub_hold_start = now_t; scrub_next_tick = now_t + 250; }
                else if (now_t >= scrub_next_tick) {
                    replay_step_ms(hold_l ? -1 : 1, menu_replay_step_ms(&menu));
                    scrub_next_tick = now_t + 50;
                }
            } else {
                scrub_hold_start = 0;
                scrub_next_tick = 0;
            }
        }
#endif
        int editing=photo_panel_editing(&menu);
#ifdef UFC4_OVERLAY
        extern void ufc4_replay_enter(void);
        if(((pressed&1)||(pad&PAD_A))&&menu.photo_panel_page==3&&!menu.replay_ready){ufc4_replay_enter();pad&=~PAD_A;}
        else
#endif
        if(((pressed&1)||(!editing&&(pad&PAD_A)))&&!(menu.photo_panel_page==3&&!menu.replay_ready))photo_freeze_action();
        if((pressed&2)||(pad&0x1000))photo_mode_command(PHOTO_RESET);
        if((pressed&4)||(pad&PAD_B))photo_mode_command(PHOTO_STOP);
        if((pressed&8)||(!editing&&(pad&PAD_UP)))photo_mode_command(PHOTO_HUD);
        if((pressed&32)||(!editing&&(pad&PAD_RIGHT))){photo_mode_command(PHOTO_CAGE);if(snap.frozen)status(L"Cage setting changed. Unfreeze briefly to update the fence.");}
        if(pad&0x8000)request_screenshot();
    }else{memset(&in,0,sizeof(in));photo_armed=0;}
    photo_previous=buttons;photo_previous_keys=keys;
    photo_mode_poll(active,menu.visible||menu.draining,&in);
}
static void tick(void) {
    static int loader_seen,replay_ready_logged;
    static ULONGLONG replay_next,replay_deadline;
    if(!test_mode&&!replay_ready_logged){
        ULONGLONG now=GetTickCount64();if(!replay_deadline)replay_deadline=now+90000;
        if(now>=replay_next){
            if(replay_prepare()){log_line("Native replay clock controls ready.");replay_ready_logged=1;}
            else if(now>=replay_deadline){log_line("Native replay controls unavailable: startup verification timed out.");replay_ready_logged=1;}
            replay_next=now+1000;
        }
    }
    if(!test_mode&&!loader_seen){HMODULE loader=GetModuleHandleW(L"vulkan-1.dll");if(loader){
        typedef int (WINAPI *EnumerateVersion)(unsigned*);EnumerateVersion version=(EnumerateVersion)GetProcAddress(loader,"vkEnumerateInstanceVersion");unsigned api=1u<<22;
        int ok=!version||version(&api)==0;char line[120];snprintf(line,sizeof(line),"Vulkan loader observed: API=%u.%u.%u query_ok=%d",api>>22,(api>>12)&1023,api&4095,ok);log_line(line);loader_seen=1;
    }}
    if(GetTickCount64()>=next_theme_read){apply_theme();next_theme_read=GetTickCount64()+1000;}
    int active = test_mode||foreground();
    EnterCriticalSection(&lock);int mute_background=menu.mute_background;LeaveCriticalSection(&lock);
    if(!test_mode){if(engine_profile==3||southpaw_input_is_host())audio_session_mute_poll(mute_background,active&&!IsIconic(game_window));else audio_focus_poll(mute_background,active&&!IsIconic(game_window));}
    int controller_active=active&&!input_redirected();
    if(GetTickCount64()>=next_gamebar_read){refresh_gamebar();next_gamebar_read=GetTickCount64()+1000;}
    int f10 = (GetAsyncKeyState(VK_F10) & 0x8000) != 0;
    uint32_t keyboard_held=0;
    const int navigation_keys[]={VK_UP,VK_DOWN,VK_LEFT,VK_RIGHT,VK_RETURN,VK_ESCAPE,VK_BACK,VK_PRIOR,VK_NEXT};
    const uint32_t navigation_buttons[]={PAD_UP,PAD_DOWN,PAD_LEFT,PAD_RIGHT,PAD_A,PAD_B,PAD_B,PAD_LT,PAD_RT};
    if(!test_mode){
        for(unsigned i=0;i<sizeof(navigation_keys)/sizeof(navigation_keys[0]);++i)
            if((GetAsyncKeyState(navigation_keys[i])&0x8000)&&!(navigation_keys[i]==VK_BACK&&menu.page==PAGE_FAVORITE_SEARCH))keyboard_held|=navigation_buttons[i];
        if(GetAsyncKeyState(VK_TAB)&0x8000)keyboard_held|=(GetAsyncKeyState(VK_SHIFT)&0x8000)?PAD_LB:PAD_RB;
    }
    int tab_key_down=((GetAsyncKeyState('Q')|GetAsyncKeyState('E'))&0x8000)!=0;
    static int tab_key_was_down;
    static unsigned char fav_key_was[256];
    if(active&&menu.visible&&menu.page==PAGE_FAVORITE_SEARCH){
        int changed=0;
        EnterCriticalSection(&lock);
        for(int k=0;k<256;++k){
            int is_char=(k>='A'&&k<='Z')||(k>='0'&&k<='9')||k==VK_SPACE||k==VK_BACK;
            if(!is_char)continue;
            int down=(GetAsyncKeyState(k)&0x8000)!=0;
            if(down&&!fav_key_was[k]){
                int ch=k==VK_BACK?'\b':k==VK_SPACE?' ':(k>='A'&&k<='Z')?(k+('a'-'A')):k;
                if(menu_favorite_search_char(&menu,ch))changed=1;
            }
            fav_key_was[k]=(unsigned char)down;
        }
        LeaveCriticalSection(&lock);
        if(changed)PostThreadMessageW(ui_thread,WM_MENU_ACTION,MENU_CHANGED,0);
    }else{memset(fav_key_was,0,sizeof(fav_key_was));}
    static int mouse_was_down;int mouse_down=!!(GetAsyncKeyState(VK_LBUTTON)&0x8000);
    static POINT last_mouse_cursor;POINT mouse_cursor={0,0};int mouse_valid=active&&GetCursorPos(&mouse_cursor);
    int mouse_clicked=mouse_valid&&mouse_down&&!mouse_was_down;
    int mouse_moved=mouse_valid&&(mouse_cursor.x!=last_mouse_cursor.x||mouse_cursor.y!=last_mouse_cursor.y);
    if(mouse_valid)last_mouse_cursor=mouse_cursor;
    mouse_was_down=mouse_down;
    EnterCriticalSection(&lock);refresh_native_players();int guide=guide_down();if(wait_access_guide_release){guide_was_down=guide;if(!guide)wait_access_guide_release=0;}
    int guide_edge=guide&&!guide_was_down;
    int guide_pressed=menu_guide_enabled(&menu)&&guide_edge;
    int hotkey=menu_hotkey_pressed(&menu,guide,guide_was_down,f10,f10_was_down);
    LeaveCriticalSection(&lock);
    if (active && hotkey) toggle_menu();
    guide_was_down = guide; f10_was_down = f10;
    EnterCriticalSection(&lock);
    if(active&&menu.visible&&menu.online_takeover&&tab_key_down&&!tab_key_was_down){
        action(menu_close(&menu,MENU_RESUME));menu.draining=0;
    }
    tab_key_was_down=tab_key_down;
    gamebar_conflict=menu.visible&&active&&!controller_active;
    if(guide_pressed&&hotkey&&menu.visible&&guide_source>=0){
        raw_navigation=1;raw_owner=-1;raw_previous=0;
        for(int slot=0;slot<4;++slot)raw_idle_previous[slot]=raw_connected[slot]?raw_menu_buttons(slot):0;
        menu_device=-1;
    }
    if(guide_pressed&&hotkey&&menu.visible)wait_guide_release=1;
    if(!guide&&wait_guide_release)wait_guide_release=0;
    uint64_t now = GetTickCount64();
    static uint32_t icon_raw_previous[4],icon_sony_serial;
    int pad_icon_input=native_icon_input||guide_pressed;native_icon_input=0;
    for(int slot=0;slot<4;++slot){
        uint32_t held=raw_connected[slot]?raw_menu_buttons(slot):0;
        if(raw_allowed(slot)&&(held&~icon_raw_previous[slot]))pad_icon_input=1;
        icon_raw_previous[slot]=held;
    }
    uint32_t sony_serial=test_mode?0:input_icons_sony_serial();
    if(active&&menu.auto_icons){
        if(!test_mode)input_icons_start();
        menu.detected_icons=input_icon_choice(menu.detected_icons,0,controller_active&&pad_icon_input,sony_serial!=icon_sony_serial,
            !test_mode&&input_icons_sony_recent((uint32_t)now));
    }
    icon_sony_serial=sony_serial;
    poll_action_bindings(now,active,controller_active);
    uint32_t all_buttons = 0;
    for (int i = 0; i < 16; ++i) if (devices[i].used) all_buttons |= devices[i].buttons;
    if(wait_access_release){
        uint32_t held=0;
        for(int i=0;i<16;++i)if(devices[i].used&&native_allowed(&devices[i]))held|=devices[i].buttons|native_menu_stick(devices[i].axes[0],devices[i].axes[1]);
        for(int slot=0;slot<4;++slot)if(raw_connected[slot]&&raw_allowed(slot))held|=raw_menu_buttons(slot);
        if(!held)wait_access_release=0;
    }
    if (!menu.visible && !menu.draining && !photo_mode_blocks_input()) {
        /* A chord must come entirely from one controller. */
        int owner = -1;
        for (int i = 0; i < 16; ++i)
            if (devices[i].used && native_allowed(&devices[i]) && (devices[i].buttons & menu_shortcut(&menu)) == menu_shortcut(&menu)) { owner = i; break; }
        int raw_chord_owner=-1;
        if(owner<0)for(int slot=0;slot<4;++slot)
            if(raw_connected[slot]&&raw_allowed(slot)&&(xinput_menu_buttons(raw_states[slot].Gamepad.wButtons)&menu_shortcut(&menu))==menu_shortcut(&menu)){raw_chord_owner=slot;break;}
        /* Track a single source throughout the hold; never combine pads or
         * reset the XInput timer just because native hooks are unavailable. */
        static int opening_owner=-1;
        int opening_source=owner>=0?owner:raw_chord_owner>=0?16+raw_chord_owner:-1;
        if (opening_source != opening_owner) { menu.chord_since = 0; menu.chord_latched = 0; }
        opening_owner=opening_source;
        menu_device = owner;
        uint32_t opening_buttons=owner>=0?devices[owner].buttons:raw_chord_owner>=0?xinput_menu_buttons(raw_states[raw_chord_owner].Gamepad.wButtons):0;
        int result = menu_tick(&menu, opening_buttons, now, controller_active);
        if (result == MENU_OPEN) {
            if(photo_mode_blocks_input())menu.page=PAGE_PHOTO;
            /* XInput chords use the same navigation path as Guide, so SDL focus
             * transitions cannot leave an opened menu without a controller. */
            for(int slot=0;slot<4;++slot)if(raw_connected[slot]&&raw_allowed(slot)&&(xinput_menu_buttons(raw_states[slot].Gamepad.wButtons)&menu_shortcut(&menu))==menu_shortcut(&menu)){
                raw_navigation=1;raw_owner=slot;raw_previous=raw_menu_buttons(slot);menu_device=-1;break;
            }
            neutralize(); action(result);
        }
    } else {
        int was_draining = menu.draining;
        uint32_t source=menu.draining?all_buttons:menu_device>=0&&devices[menu_device].used?devices[menu_device].buttons:0;
        if(raw_navigation){
            source=raw_owner>=0&&raw_connected[raw_owner]?raw_menu_buttons(raw_owner):0;
            if(raw_owner>=0&&!raw_connected[raw_owner]){action(menu_close(&menu,MENU_RESUME));was_draining=1;}
        }
        if(wait_guide_release||wait_access_release)source|=PAD_MENU;
        source|=keyboard_held;
        action(menu_tick(&menu, source, now, controller_active));
        if(raw_navigation){
            if(raw_owner<0&&menu.visible&&!wait_guide_release){
                for(int slot=0;slot<4;++slot){
                    uint32_t buttons=raw_connected[slot]?raw_menu_buttons(slot):0;
                    uint32_t pressed=buttons&~raw_idle_previous[slot];
                    if(raw_owner<0&&raw_allowed(slot)&&controller_active&&menu.armed&&(pressed&(PAD_B|PAD_LB|PAD_RB|PAD_LT|PAD_RT|PAD_UP|PAD_DOWN|PAD_LEFT|PAD_RIGHT|PAD_STICK_UP|PAD_STICK_DOWN|PAD_STICK_LEFT|PAD_STICK_RIGHT|PAD_A|PAD_X|PAD_Y))){raw_owner=slot;raw_previous=raw_idle_previous[slot];log_line("Guide navigation acquired through XInput.");}
                    raw_idle_previous[slot]=buttons;
                }
            }
            uint32_t buttons=raw_owner>=0&&raw_connected[raw_owner]?raw_menu_buttons(raw_owner):0;
            uint32_t pressed=buttons&~raw_previous;
            const uint32_t navigation[]={PAD_B,PAD_LB,PAD_RB,PAD_LT,PAD_RT,PAD_UP,PAD_DOWN,PAD_LEFT,PAD_RIGHT,PAD_STICK_UP,PAD_STICK_DOWN,PAD_STICK_LEFT,PAD_STICK_RIGHT,PAD_A,PAD_X,PAD_Y};
            if(controller_active&&menu.visible&&menu.online_takeover&&menu.layout_style==LAYOUT_CLASSIC&&(pressed&(PAD_LB|PAD_RB))){
                action(menu_close(&menu,MENU_RESUME));menu.draining=0;
            }
            if(controller_active&&menu.visible&&!wait_guide_release)
                for(unsigned i=0;i<sizeof(navigation)/sizeof(navigation[0]);++i)if(pressed&navigation[i]){
                    uint32_t stick=raw_owner>=0?xinput_menu_stick(raw_states[raw_owner].Gamepad.sThumbLX,raw_states[raw_owner].Gamepad.sThumbLY):0;
                    uint32_t dpad=raw_owner>=0?xinput_menu_buttons(raw_states[raw_owner].Gamepad.wButtons):0;
                    action((stick&navigation[i])&&!(dpad&navigation[i])?menu_lobby_stick(&menu,navigation[i]):menu_button(&menu,navigation[i],1));break;
                }
            raw_previous=buttons;
            if(!menu.visible&&!menu.draining){raw_navigation=0;raw_owner=-1;for(int i=0;i<16;++i)devices[i].buttons=0;}
        }
        if (was_draining && !menu.draining && !photo_mode_blocks_input()) {
            for (int i = 0; i < 16; ++i) if (devices[i].used)
                for (int a = 0; a < 6; ++a)
                    original_axis(devices[i].controller, devices[i].id, a, devices[i].axes[a]);
        }
    }
    if((mouse_clicked||mouse_moved)&&!test_mode)lobby_pointer_screen(mouse_cursor,mouse_clicked);
    static KeyboardNavigation keyboard_navigation;
    uint32_t keyboard_action=keyboard_navigation_step(&keyboard_navigation,keyboard_held,now,
        active&&menu.visible&&!menu.draining&&!menu.capturing&&!menu.key_capturing&&!menu.photo_active);
    if(keyboard_action)action(menu_button(&menu,keyboard_action,1));
    southpaw_input_block(menu.visible||menu.draining||photo_mode_blocks_input());
    poll_photo(active);
    static int southpaw_capture_logged;
    if(!southpaw_capture_logged&&southpaw_input_masks()){
        southpaw_capture_logged=1;log_line("Southpaw: guest pad packets neutralized while overlay owns input.");
    }
    int visible = menu.visible;
    LeaveCriticalSection(&lock);
    if (visible) {
        if (active && !IsIconic(game_window)) position_overlay();
        else ShowWindow(overlay, SW_HIDE);
    }
}
static uint64_t startup_probe_deadline,startup_probe_next,startup_probe_press_until;
static unsigned startup_probe_seen;
static void *startup_probe_controller;
static int startup_probe_controller_id,startup_probe_keyboard;
#ifdef QUIT_MENU_TEST
static int test_startup_probe,test_startup_frames,test_startup_dirty;
__declspec(dllexport) void MenuTestStartupProbeEnable(void){test_startup_probe=1;startup_probe_deadline=GetTickCount64()+300000;startup_probe_next=0;menu.startup_popups=1;}
__declspec(dllexport) int MenuTestStartupProbeFrames(void){return test_startup_frames;}
__declspec(dllexport) int MenuTestStartupProbeDirty(void){return test_startup_dirty;}
#endif
static void startup_release_confirm(void){
    if(!startup_probe_press_until)return;
    refresh_native_players();
    if(startup_probe_keyboard){PostMessageW(game_window,WM_KEYUP,VK_RETURN,0xc01c0001);startup_probe_keyboard=0;}
    else if(startup_probe_controller==native_manager&&startup_probe_controller_id==native_primary_id)
        original_button(startup_probe_controller,startup_probe_controller_id,PAD_A,false);
    startup_probe_press_until=0;startup_probe_controller=NULL;
}
__declspec(dllexport) BOOL Ufc6StartupProbeRequest(void){
    BOOL ready=FALSE;uint64_t now=GetTickCount64();EnterCriticalSection(&lock);
#ifdef QUIT_MENU_TEST
    if(test_mode){ready=test_startup_probe&&now>=startup_probe_next;if(ready)startup_probe_next=now+100;LeaveCriticalSection(&lock);return ready;}
#endif
    if(menu.startup_popups&&!menu.visible&&!menu.draining&&!startup_probe_press_until&&(startup_probe_seen&3)!=3&&now<startup_probe_deadline&&now>=startup_probe_next&&foreground()&&!IsIconic(game_window)){
        ready=TRUE;startup_probe_next=now+100;
    }
    LeaveCriticalSection(&lock);return ready;
}
__declspec(dllexport) void Ufc6StartupProbeFrame(const void *pixels,uint32_t width,uint32_t height){
#ifdef QUIT_MENU_TEST
    if(test_mode){++test_startup_frames;if(test_startup_probe&&pixels&&width&&height){const unsigned char *p=pixels;int dirty=0;for(unsigned y=0;y<height;y+=height/4?height/4:1)for(unsigned x=0;x<width;x+=width/4?width/4:1){const unsigned char *v=p+((size_t)y*width+x)*4;if(memcmp(v,p,3))dirty=1;}test_startup_dirty+=dirty;}return;}
#endif
    int id=startup_prompt_identify(pixels,width,height);if(!id)return;
    EnterCriticalSection(&lock);uint64_t now=GetTickCount64();int held=0;
    for(int i=0;i<16;++i)held|=devices[i].used&&devices[i].buttons;
    for(int i=0;i<4;++i)held|=raw_connected[i]&&raw_states[i].Gamepad.wButtons;
    refresh_native_players();
    StartupPromptContext context={menu.startup_popups,foreground()&&!IsIconic(game_window),menu.visible||menu.draining,held,startup_probe_press_until!=0,native_manager&&native_primary_id>=0,startup_probe_seen,now,startup_probe_deadline};
    if(startup_prompt_can_confirm(id,&context)){
        startup_probe_controller=native_manager;startup_probe_controller_id=native_primary_id;startup_probe_press_until=now+100;
        if(id==3&&(!native_manager||native_primary_id<0)){
            startup_probe_keyboard=PostMessageW(game_window,WM_KEYDOWN,VK_RETURN,0x001c0001)!=0;
            if(!startup_probe_keyboard){startup_probe_press_until=0;LeaveCriticalSection(&lock);return;}
        }else original_button(startup_probe_controller,startup_probe_controller_id,PAD_A,true);
        startup_probe_seen|=1u<<(id-1);
        log_line(id==3?"Auto-confirmed recognized Press any button title screen.":id==1?"Auto-confirmed recognized PSN/EA startup warning.":"Auto-confirmed recognized roster-download startup warning.");
    }
    LeaveCriticalSection(&lock);
}
static int install_hooks(void) {
    unsigned char *base = (unsigned char *)GetModuleHandleW(NULL);
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)base;
    IMAGE_NT_HEADERS64 *nt = (IMAGE_NT_HEADERS64 *)(base + dos->e_lfanew);
    static const unsigned char button_bytes[] = {0x55,0x41,0x56,0x56,0x57,0x53,0x48,0x81,0xec,0xd0,0,0,0,0x48,0x8d,0xac,0x24,0x80,0,0,0};
    static const unsigned char axis_bytes[] = {0x55,0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xec,0xd0,0,0,0,0x48,0x8d,0xac,0x24,0x80,0,0,0};
    static const unsigned char disconnect_bytes[] = {0x55,0x56,0x57,0x48,0x83,0xec,0x30,0x48,0x8d,0x6c,0x24,0x30,0x48,0xc7,0x45,0xf8,0xfe,0xff,0xff,0xff};
#ifndef QUIT_MENU_TEST
    int profile=engine_fingerprint();
    engine_base=(uintptr_t)base;engine_parsec=profile==2;engine_profile=profile;
    uintptr_t new_button_rva=profile==3?engine_new_button_rva():0;
    if(profile==3&&new_button_rva){
        static const unsigned char nb[]={0x55,0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x48,0x81,0xec,0xc8,0,0,0};
        static const unsigned char na[]={0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xec,0xc8,0,0,0};
        static const unsigned char nd[]={0x55,0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x20,0x48,0x8d,0x6c,0x24,0x20};
        ExactHook hooks[]={
            {base+new_button_rva,hooked_button,(void**)&original_button,nb,sizeof(nb)},
            {base+new_button_rva+0x190,hooked_axis,(void**)&original_axis,na,sizeof(na)},
            {base+new_button_rva-0x380,hooked_disconnect,(void**)&original_disconnect,nd,sizeof(nd)}
        };
        const char *error;
        if(!install_exact_hooks(hooks,3,&error)){log_line(error);return 0;}
        log_line("Controller hooks installed for verified PORTHEON new engine.");return 1;
    }
    if(profile==2&&nt->OptionalHeader.SizeOfImage==0x3c05000&&nt->FileHeader.TimeDateStamp==0x6adf7fd0){
        static const unsigned char pb[]={0xe9,0x56,0x40,0x99,0x02},pa[]={0xe9,0x17,0x3e,0x99,0x02},pd[]={0xe9,0xb0,0x41,0x99,0x02};
        ExactHook hooks[]={
            {base+BUTTON_RVA,hooked_button,(void**)&original_button,pb,5},
            {base+AXIS_RVA,hooked_axis,(void**)&original_axis,pa,5},
            {base+DISCONNECT_RVA,hooked_disconnect,(void**)&original_disconnect,pd,5}
        };
        const char *error;
        if(!install_parsec_hooks(hooks,3,base+0x3c03e00,&error)){log_line(error);return 0;}
        log_line("Controller hooks installed for verified PORTHEON Parsec two-player engine.");return 1;
    }
    if(profile!=1){log_line("Unsupported engine fingerprint: no hooks installed.");return 0;}
#endif
    if (nt->OptionalHeader.SizeOfImage != 0x3c03000 || nt->FileHeader.TimeDateStamp != 0x6adf7fd0 ||
        memcmp(base + BUTTON_RVA, button_bytes, sizeof(button_bytes)) ||
        memcmp(base + AXIS_RVA, axis_bytes, sizeof(axis_bytes)) ||
        memcmp(base + DISCONNECT_RVA, disconnect_bytes, sizeof(disconnect_bytes))) {
        log_line("Unsupported engine: no hooks installed."); return 0;
    }
    ExactHook hooks[] = {
        {base+BUTTON_RVA,hooked_button,(void **)&original_button,button_bytes,sizeof(button_bytes)},
        {base+AXIS_RVA,hooked_axis,(void **)&original_axis,axis_bytes,sizeof(axis_bytes)},
        {base+DISCONNECT_RVA,hooked_disconnect,(void **)&original_disconnect,disconnect_bytes,sizeof(disconnect_bytes)}
    };
    const char *error;
    if (!install_exact_hooks(hooks, 3, &error)) {
        log_line(error); log_line("Hook installation failed."); return 0;
    }
    log_line("Controller hooks installed for 3309ab23f."); return 1;
}
static void renderer_startup_status(void){
    HANDLE token=NULL;TOKEN_ELEVATION elevation={0};DWORD length=0;int elevated=-1;
    if(OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token)){if(GetTokenInformation(token,TokenElevation,&elevation,sizeof(elevation),&length))elevated=elevation.TokenIsElevated!=0;CloseHandle(token);}
    {
        wchar_t manifest[MAX_PATH];
        if(GetModuleFileNameW(instance,manifest,MAX_PATH)){
            wchar_t *ms=wcsrchr(manifest,L'\\');
            if(ms){
                lstrcpyW(ms+1,L"ufc6_menu_layer.json");
                HKEY key=NULL;
                int ok_hklm=0;
                if(elevated==1&&RegCreateKeyExW(HKEY_LOCAL_MACHINE,L"SOFTWARE\\Khronos\\Vulkan\\ImplicitLayers",0,NULL,0,KEY_SET_VALUE,NULL,&key,NULL)==ERROR_SUCCESS){
                    DWORD zero=0;
                    LONG rc=RegSetValueExW(key,manifest,0,REG_DWORD,(const BYTE *)&zero,sizeof(zero));
                    RegCloseKey(key);
                    ok_hklm=(rc==ERROR_SUCCESS);
                    log_line(ok_hklm?"Registered elevated Vulkan implicit layer in HKLM.":"Failed to register elevated Vulkan implicit layer in HKLM.");
                }
                if(!ok_hklm&&RegCreateKeyExW(HKEY_CURRENT_USER,L"SOFTWARE\\Khronos\\Vulkan\\ImplicitLayers",0,NULL,0,KEY_SET_VALUE,NULL,&key,NULL)==ERROR_SUCCESS){
                    DWORD zero=0;
                    LONG rc=RegSetValueExW(key,manifest,0,REG_DWORD,(const BYTE *)&zero,sizeof(zero));
                    RegCloseKey(key);
                    log_line(rc==ERROR_SUCCESS?"Registered user Vulkan implicit layer in HKCU.":"Failed to register user Vulkan implicit layer in HKCU.");
                }
            }
        }
    }
    char line[180];snprintf(line,sizeof(line),"Renderer startup: elevated=%d legacy_layer_path=%d additive_layer_path=%d instance_layers=%d",elevated,GetEnvironmentVariableW(L"VK_LAYER_PATH",NULL,0)!=0,GetEnvironmentVariableW(L"VK_ADD_LAYER_PATH",NULL,0)!=0,GetEnvironmentVariableW(L"VK_INSTANCE_LAYERS",NULL,0)!=0);log_line(line);
}
static DWORD WINAPI worker(void *unused) {
    (void)unused;
    MSG msg;
    ui_thread = GetCurrentThreadId();
    PeekMessageW(&msg, NULL, WM_USER, WM_USER, PM_NOREMOVE);
    GetModuleFileNameW(instance, log_path, MAX_PATH);
    wchar_t *slash = wcsrchr(log_path, L'\\');
#ifdef UFC4_OVERLAY
    if (slash) lstrcpyW(slash+1, L"ufc4-quit-menu.log");
    GetModuleFileNameW(instance,settings_path,MAX_PATH);
    slash=wcsrchr(settings_path,L'\\');
    if(slash)lstrcpyW(slash+1,test_mode?L"ufc4-quit-menu.test.ini":L"ufc4-quit-menu.ini");
    if(!test_mode&&GetFileAttributesW(settings_path)==INVALID_FILE_ATTRIBUTES&&slash){
        wchar_t legacy[MAX_PATH];
        lstrcpynW(legacy,settings_path,MAX_PATH);
        wchar_t *ls=wcsrchr(legacy,L'\\');
        if(ls){lstrcpyW(ls+1,L"ufc4_actions.ini");if(GetFileAttributesW(legacy)!=INVALID_FILE_ATTRIBUTES)CopyFileW(legacy,settings_path,TRUE);}
    }
#else
    if (slash) lstrcpyW(slash+1, L"ufc6-quit-menu.log");
    GetModuleFileNameW(instance,settings_path,MAX_PATH);
    slash=wcsrchr(settings_path,L'\\');
    if(slash)lstrcpyW(slash+1,test_mode?L"ufc6-quit-menu.test.ini":L"ufc6-quit-menu.ini");
#endif
    GetModuleFileNameW(instance,performance_bin,LAUNCH_PATH);wchar_t *performance_slash=wcsrchr(performance_bin,L'\\');if(performance_slash)*performance_slash=0;
#ifdef UFC4_OVERLAY
    /* Earlier UFC 4 builds saved settings without a WelcomeShown marker. */
    int welcome_marker=GetPrivateProfileIntW(L"Menu",L"WelcomeShown",-1,settings_path);
    if(welcome_marker<0){
        wchar_t existing[32];
        GetPrivateProfileStringW(L"Menu",L"ButtonIcons",L"",existing,32,settings_path);
        if(existing[0]){
            welcome_marker=1;
            WritePrivateProfileStringW(L"Menu",L"WelcomeShown",L"1",settings_path);
        }
    }
    welcome_pending=welcome_marker!=1;
#else
    welcome_pending=GetPrivateProfileIntW(L"Menu",L"WelcomeShown",0,settings_path)==0;
#endif
    installed_game_version=game_version_detect();
    preferences_seed_appearance(settings_path);
    menu.avatar_mode=avatar_readback_mode(performance_bin);
    if(menu.avatar_mode<0)menu.avatar_mode=AVATAR_READBACK_OFF;
    menu.decision_replays=GetPrivateProfileIntW(L"Menu",L"OfferDecisionReplays",0,settings_path)!=0;
    menu.instant_replay=GetPrivateProfileIntW(L"Menu",L"InstantReplayInFight",0,settings_path)!=0;
    menu.no_slowmo_assists=GetPrivateProfileIntW(L"Menu",L"NoSlowMoAssists",0,settings_path);if(menu.no_slowmo_assists<0||menu.no_slowmo_assists>4)menu.no_slowmo_assists=0;
    menu.assist_speed_percent=GetPrivateProfileIntW(L"Menu",L"AssistCustomSpeedPercent",100,settings_path);
    menu.assist_duration_percent=GetPrivateProfileIntW(L"Menu",L"AssistEventDurationPercent",100,settings_path);
    {AssistTiming c=assist_timing_normalize(menu.no_slowmo_assists,menu.assist_speed_percent,menu.assist_duration_percent);menu.no_slowmo_assists=c.mode;menu.assist_speed_percent=c.speed_percent;menu.assist_duration_percent=c.duration_percent;}
    photo_mode_set_assist_timing(menu.no_slowmo_assists,menu.assist_speed_percent,menu.assist_duration_percent);
    menu.blood_gore_level=GetPrivateProfileIntW(L"Menu",L"BloodGoreLevel",2,settings_path);if(menu.blood_gore_level<0||menu.blood_gore_level>4)menu.blood_gore_level=2;
    menu.no_doctor_stoppage=GetPrivateProfileIntW(L"Menu",L"NoDoctorStoppages",0,settings_path)!=0;
    menu.hide_game_hud=GetPrivateProfileIntW(L"Menu",L"HideGameHudInFight",0,settings_path)!=0;
    menu.fight_speed=GetPrivateProfileIntW(L"Menu",L"FightSpeed",2,settings_path);if(menu.fight_speed<0||menu.fight_speed>4)menu.fight_speed=2;
    menu.ref_stoppage_mode=GetPrivateProfileIntW(L"Menu",L"RefStoppageMode",0,settings_path);if(menu.ref_stoppage_mode<0||menu.ref_stoppage_mode>2)menu.ref_stoppage_mode=0;
    menu.fight_ruleset=GetPrivateProfileIntW(L"Menu",L"FightRuleset",0,settings_path);if(menu.fight_ruleset<0||menu.fight_ruleset>4)menu.fight_ruleset=0;
    menu.remove_gloves=GetPrivateProfileIntW(L"Menu",L"RemoveGloves",menu.fight_ruleset==1,settings_path)!=0;
    menu.ai_fight_style=GetPrivateProfileIntW(L"Menu",L"AiFightStyle",0,settings_path);if(menu.ai_fight_style<0||menu.ai_fight_style>4)menu.ai_fight_style=0;
    menu.broadcast_fov=GetPrivateProfileIntW(L"Menu",L"BroadcastFov",0,settings_path);if(menu.broadcast_fov<0||menu.broadcast_fov>4)menu.broadcast_fov=0;
    menu.hide_referee=GetPrivateProfileIntW(L"Menu",L"HideReferee",0,settings_path)!=0;
    blood_gore_set(menu.blood_gore_level,menu.no_doctor_stoppage,menu.ref_stoppage_mode,menu.fight_ruleset,menu.ai_fight_style,menu.hide_referee);
    menu.replace_online_tab=GetPrivateProfileIntW(L"Menu",L"ReplaceOnlineTabWithParsectagon",1,settings_path)!=0;
    menu.unlock_dlc=GetPrivateProfileIntW(L"Menu",L"UnlockDlcVanity",1,settings_path)!=0;
    menu.open_favorites_first=GetPrivateProfileIntW(L"Menu",L"OpenFavoritesFirst",0,settings_path)!=0;
    {wchar_t fav_buf[256]={0};GetPrivateProfileStringW(L"Menu",L"Favorites",L"",fav_buf,256,settings_path);fav_deserialize(fav_buf,menu.favorites,&menu.favorite_count);}
    menu.mute_background=GetPrivateProfileIntW(L"Menu",L"MuteWhenUnfocused",0,settings_path)!=0;
    menu.replay_step_index=GetPrivateProfileIntW(L"Menu",L"ReplayStepIndex",0,settings_path);if(menu.replay_step_index<0||menu.replay_step_index>6)menu.replay_step_index=0;
    menu.photo_speed=GetPrivateProfileIntW(L"Menu",L"PhotoSpeed",PHOTO_SPEED_DEFAULT,settings_path);if(menu.photo_speed<0||menu.photo_speed>5)menu.photo_speed=PHOTO_SPEED_DEFAULT;
    menu.photo_hud_style=GetPrivateProfileIntW(L"Menu",L"PhotoHudStyle",0,settings_path);if(menu.photo_hud_style<0||menu.photo_hud_style>4)menu.photo_hud_style=0;
    menu.fpv_hud_style=GetPrivateProfileIntW(L"Menu",L"FpvHudStyle",0,settings_path);if(menu.fpv_hud_style<0||menu.fpv_hud_style>3)menu.fpv_hud_style=0;
    menu.hud_opacity=GetPrivateProfileIntW(L"Menu",L"HudOpacity",45,settings_path);if(menu.hud_opacity<20||menu.hud_opacity>90)menu.hud_opacity=45;
    menu.fpv_hud_pin=GetPrivateProfileIntW(L"Menu",L"FpvHudPin",0,settings_path)!=0;
    photo_effects_load(&menu.effects,settings_path);
    photo_presets_load(menu.photo_presets,settings_path);
    wchar_t icons[32];
    GetPrivateProfileStringW(L"Menu",L"ButtonIcons",L"Xbox",icons,32,settings_path);
    EnterCriticalSection(&lock);menu.playstation_icons=lstrcmpiW(icons,L"PlayStation")==0?OVERLAY_ICONS_PLAYSTATION:(lstrcmpiW(icons,L"Keyboard")==0||lstrcmpiW(icons,L"KeyboardMouse")==0)?OVERLAY_ICONS_KEYBOARD:OVERLAY_ICONS_XBOX;LeaveCriticalSection(&lock);
    menu.auto_icons=GetPrivateProfileIntW(L"Menu",L"AutoDetectInputIcons",1,settings_path)!=0;
    menu.detected_icons=menu.playstation_icons;
    wchar_t shortcut[40];GetPrivateProfileStringW(L"Menu",L"OpeningShortcut",L"",shortcut,40,settings_path);
    wchar_t *end;unsigned long chord=wcstoul(shortcut,&end,0);
    EnterCriticalSection(&lock);if(shortcut[0]&&!*end&&menu_valid_shortcut((uint32_t)chord))menu.open_chord=(uint32_t)chord;LeaveCriticalSection(&lock);
    int scale=(int)GetPrivateProfileIntW(L"Menu",L"UIScale",MENU_SCALE_DEFAULT,settings_path);
    EnterCriticalSection(&lock);menu.ui_scale_percent=overlay_valid_scale(scale)?scale:MENU_SCALE_DEFAULT;LeaveCriticalSection(&lock);
    menu.screenshot_include_ui=GetPrivateProfileIntW(L"Menu",L"IncludeOverlayInScreenshots",0,settings_path)!=0;
    menu.skip_splashes=GetPrivateProfileIntW(L"Menu",L"SkipStartupSplashes",1,settings_path)!=0;
    menu.suppress_online_notices=GetPrivateProfileIntW(L"Menu",L"SuppressOnlineNotices",1,settings_path)!=0;
    menu.startup_popups=GetPrivateProfileIntW(L"Menu",L"StartupSkipPopups",0,settings_path)!=0;
    int auto_launch=(int)GetPrivateProfileIntW(L"Menu",L"AutoLaunchAfterRestart",1,settings_path);
    EnterCriticalSection(&lock);menu.disable_auto_launch=auto_launch==0;LeaveCriticalSection(&lock);
    wchar_t access[32];GetPrivateProfileStringW(L"Menu",L"ControllerAccess",L"Either",access,32,settings_path);
    EnterCriticalSection(&lock);menu.first_player_only=!lstrcmpiW(access,L"Player1");LeaveCriticalSection(&lock);
    /* Southpaw owns Guide for its native menu. Keep the shared LB+RB+Menu
     * chord and F10, and honor an explicitly saved Guide preference. */
    int guide_enabled=(int)GetPrivateProfileIntW(L"Menu",L"GuideButtonOpensMenu",test_mode||!southpaw_input_is_host(),settings_path);
    EnterCriticalSection(&lock);menu.disable_guide=guide_enabled==0;LeaveCriticalSection(&lock);
#ifdef UFC4_OVERLAY
    log_line("UFC4 overlay loaded inside game process.");
#else
    log_line("UFC6 quit menu loaded inside engine process.");
#endif
    log_line("Overlay build " UFC6_OVERLAY_VERSION ".");
    if(!test_mode)renderer_startup_status();
    if (!test_mode) progression_notice_prime_engine();
    if (!test_mode && !install_hooks()) {
        wchar_t host_path[MAX_PATH];
        const wchar_t *leaf = NULL;
        if (GetModuleFileNameW(NULL, host_path, MAX_PATH)) {
            const wchar_t *slash = wcsrchr(host_path, L'\\');
            leaf = slash ? slash + 1 : host_path;
        }
#ifdef UFC4_OVERLAY
        log_line("UFC 4 host detected: overlay running with SDL3 input hooks.");
#else
        if (leaf && (!_wcsicmp(leaf, L"kyty_emulator.exe") || !_wcsicmp(leaf, L"southpaw.exe"))) {
            log_line("Generic Kyty/Southpaw host detected: overlay running without unverified host controller hooks.");
        } else {
            return 0;
        }
#endif
    }
    if (!test_mode) progression_notice_prepare();
    if (!test_mode) photo_mode_prepare();
    {
        float fp = 0.f, fh = 0.f, ff = 0.f, fg = 0.65f;
        int ffov = 90, fhh = 1, fauto = 0;
        photo_mode_fpv_get_tune(&fp, &fh, &ff, &ffov, &fg);
        photo_mode_fpv_get_extras(&fhh, &fauto);
        EnterCriticalSection(&lock);
        menu.fpv_pitch_deg = (int)lroundf(fp);
        menu.fpv_height_offset_cm = (int)lroundf(fh * 100.f);
        menu.fpv_fwd_offset_cm = (int)lroundf(ff * 100.f);
        menu.fpv_fov_deg = ffov;
        menu.fpv_grapple_cm = fg < 0.05f ? -1 : (int)lroundf(fg * 100.f);
        menu.fpv_hide_head = fhh;
        menu.fpv_auto_trigger = fauto;
        menu.fpv_head_feel = photo_mode_fpv_get_feel();
        menu.fpv_show_cage = photo_mode_fpv_get_cage();
        LeaveCriticalSection(&lock);
    }
    if(!test_mode&&menu.instant_replay&&instant_replay_gate_tick(&instant_replay_gate,0x900000000ULL,1)==1)
        log_line("Early Instant Replay gate enabled for newly loaded fights.");
    /* The route selector can be read only once during boot. Apply it as soon as
       guest code is mapped, before constructing the overlay or starting its timer. */
    if(!test_mode&&menu.skip_splashes){
        uint64_t until=GetTickCount64()+10000;int applied=0;
        do{if(startup_options_tick(&startup_options,0x900000000ULL,1,1)>0&&startup_options.owned[2]){applied=1;break;}Sleep(1);}while(GetTickCount64()<until);
        log_line(applied?"Early experimental splash-bypass callback applied.":"Early splash-bypass callback unavailable; retaining normal game flow.");
    }

    int longevity_setting=GetPrivateProfileIntW(L"Menu",L"LongevityProtection",0,settings_path)!=0;
    preferences_load(&preferences,settings_path,menu_shortcut(&menu));menu.theme_selection=preferences.theme_choice;menu.font_index=(preferences.font_size-16)/2;menu.box_style=preferences.box_style;menu.window_size=preferences.window_size;menu.layout_style=preferences.layout_style;menu.backdrop_style=preferences.backdrop_style;menu.master_preset=preferences.master_preset;menu.scrim_mode=preferences.scrim_mode;menu.scrim_opacity=preferences.scrim_opacity;menu.scrim_preset=preferences.scrim_preset;
    lstrcpynW(theme_path,settings_path,MAX_PATH);wchar_t *theme_slash=wcsrchr(theme_path,L'\\');if(theme_slash)lstrcpyW(theme_slash+1,L"ufc6-overlay-theme.cfg");
    theme_create_default(theme_path);theme_load(&current_theme,theme_path,preferences.theme_choice);
    int training_setting=GetPrivateProfileIntW(L"Menu",L"TrainingRewardMultiplier",1,settings_path);
    menu.training_multiplier_index=training_setting==2?1:training_setting==5?2:training_setting==10?3:0;
    int move_xp_setting=GetPrivateProfileIntW(L"Menu",L"MoveXpMultiplier",1,settings_path);
    menu.move_xp_multiplier_index=move_xp_setting==2?1:move_xp_setting==5?2:move_xp_setting==10?3:0;
    while (!game_window) { EnumWindows(find_window, 0); Sleep(100); }
    if(!test_mode){
        int input=southpaw_input_install();
        if(input<0)log_line("Southpaw input hook unavailable for this build; continuing without controller pass-through blocking.");
        else if(input>0)log_line("Southpaw: verified SysV pad-read input capture installed.");
    }
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = overlay_proc; wc.hInstance = instance;
    wc.lpszClassName = L"UFC6QuitMenu"; wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    RegisterClassW(&wc);
    /* Layered windows participate in desktop composition over Vulkan independent flip.
       A regular topmost popup can remain hidden behind the game's fullscreen surface. */
    overlay = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TOPMOST | WS_EX_LAYERED,
                              wc.lpszClassName, OVERLAY_GAME_NAME L" - Quit menu", WS_POPUP,
                              0,0,570,372,game_window,NULL,instance,NULL);
    if (!overlay) { log_line("Overlay creation failed."); return 0; }
    if (!SetLayeredWindowAttributes(overlay, 0, 255, LWA_ALPHA)) {
        log_line("Layered overlay initialization failed."); DestroyWindow(overlay); return 0;
    }
    for(int size=0;size<3;++size){int base=16+size*2;int heights[]={32*base/18,base,16*base/18,12*base/18,13*base/18};
        for(int role=0;role<5;++role)font_sets[size][role]=CreateFontW(-heights[role],0,0,0,role==0||role==4?FW_BOLD:FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Segoe UI");}
    font_title=font_sets[1][0];font_main=font_body=font_settings=font_sets[1][1];font_small=font_sets[1][2];font_stat_label=font_sets[1][3];font_stat_value=font_sets[1][4];
    HMODULE xi = LoadLibraryExW(L"xinput1_4.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (xi) xstate = (XStateFn)GetProcAddress(xi, (LPCSTR)100);
    log_line(xstate ? "Ready. LB+RB+Menu (800ms), Guide (if available), or F10." : "Ready. LB+RB+Menu (800ms) or F10. Guide unavailable.");
    log_timeline("session_ready");
    if(!test_mode){game_icons_init(instance);save_backups_init(instance);}
    refresh_gamebar();
    live_cheats_init(&live_cheats,0x900000000ULL);career_cheats_init(0x900000000ULL);
    career_cheats_protect_longevity(longevity_setting);career_cheats_training_multiplier(menu_training_multiplier(&menu));career_cheats_move_xp_multiplier(menu_move_xp_multiplier(&menu));
#ifdef QUIT_MENU_TEST
    if(test_mode)career=(CareerSnapshot){.ready=1,.status=CAREER_READY,.balance={12109126,16},.maximum={2147483647,16383},.fitness_ready=1,.fitness=7900,.training_ready=1,.training_days=0,.training_week=1,.longevity_ready=1,.longevity=9895,.longevity_enabled=longevity_setting,.longevity_requested=longevity_setting,.training_multiplier=(uint32_t)menu_training_multiplier(&menu),.move_xp_multiplier=(uint32_t)menu_move_xp_multiplier(&menu),.training_rewards_ready=1,.sparring_grades_ready=1,.sparring_grades_completed=2};
#endif
    refresh_live_cheats();
    if(!test_mode)gamebar_monitor_start();
#ifdef UFC4_OVERLAY
    ufc4_sync_skip_movies(menu.skip_splashes);
    ufc4_set_unlock_enabled(menu.unlock_dlc);
    ufc4_install_sdl_hooks(NULL);
    ufc4_start_report_watcher();
#endif
    lobby_bridge_start(settings_path);
    welcome_earliest=GetTickCount64()+30000;
    startup_probe_deadline=GetTickCount64()+300000;
    SetTimer(NULL, 1, 16, NULL);
    int lobby_was_active=0,online_was_selected=0;uint64_t next_lobby_copy=0,refresh_requested_at=0,next_online_check=0,online_open_trace_at=0;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (msg.message == WM_TIMER) {
            if (!IsWindow(game_window)) break;
            live_cheats_sparring_clock_tick();
            if(!test_mode&&GetTickCount64()>=next_online_check){
                next_online_check=GetTickCount64()+300;
                EnterCriticalSection(&lock);int menu_is_open=menu.visible,replace_online=UFC6_ENABLE_LOBBY?menu.replace_online_tab:0;LeaveCriticalSection(&lock);
                /* The in-frame panel obscures the native Online body but leaves the top tabs visible. */
                int selected=menu_is_open||!replace_online?-1:online_tab_selected();
                if(!replace_online)online_was_selected=0;
                if(selected==0)online_was_selected=0;
                else if(selected==1&&!online_was_selected){
                    online_was_selected=1;
                    EnterCriticalSection(&lock);
                    if(!menu.visible&&!menu.draining&&!menu.photo_active&&!welcome_pending&&renderer_input_ready()){
                        RECT viewport={0};GetClientRect(game_window,&viewport);
                        menu_show(&menu);menu_open_lobby(&menu,0,(uint32_t)viewport.right);
                        menu_device=-1;reset_menu_owner();neutralize();action(MENU_OPEN);
                        log_line("Online tab selected: Parsectagon opened.");
                        log_online_focus("opened");online_open_trace_at=GetTickCount64()+1000;
                    }
                    LeaveCriticalSection(&lock);
                }
            }
            if(online_open_trace_at&&GetTickCount64()>=online_open_trace_at){online_open_trace_at=0;log_online_focus("one second later");}
            EnterCriticalSection(&lock);int lobby_active=menu.visible&&(menu.page==PAGE_LOBBY||menu.page==PAGE_LOBBY_HOME||menu.page==PAGE_LOBBY_ACCOUNT||menu.page==PAGE_STREAM_PRESETS||menu.page==PAGE_HOST_FIGHT);LeaveCriticalSection(&lock);
            if(lobby_active!=lobby_was_active){lobby_bridge_active(lobby_active);lobby_was_active=lobby_active;next_lobby_copy=0;refresh_requested_at=0;if(lobby_active&&!test_mode)launch_lobby_account(L"--lobby-account-status");}
            if(lobby_active&&GetTickCount64()>=next_lobby_copy){
                LobbySnapshot fresh;lobby_bridge_snapshot(&fresh);next_lobby_copy=GetTickCount64()+250;
                EnterCriticalSection(&lock);
                int room_increase = fresh.connected && fresh.room_count > lobby_view.room_count && lobby_view.connected && lobby_view.room_count >= 0;
                int challenger_joined = 0;
                if(fresh.connected && lobby_view.connected){
                    for(int i=0;i<fresh.room_count&&i<LOBBY_MAX_ROOMS;++i){
                        if(fresh.rooms[i].guest_name[0]){
                            for(int j=0;j<lobby_view.room_count&&j<LOBBY_MAX_ROOMS;++j){
                                if(wcscmp(fresh.rooms[i].id,lobby_view.rooms[j].id)==0&&!lobby_view.rooms[j].guest_name[0]){
                                    challenger_joined=1;break;
                                }
                            }
                        }
                    }
                }
                lobby_view=fresh;lobby_rebuild_display();
                LeaveCriticalSection(&lock);
                if(challenger_joined&&!test_mode){
                    MessageBeep(MB_ICONASTERISK);
                    status(L"⚡ CHALLENGER READY: Fighter stepped into the room!");
                }else if(room_increase&&!test_mode){
                    MessageBeep(MB_ICONASTERISK);
                    status(L"🔔 NEW FIGHT AVAILABLE: Room ready on the board!");
                }
                if(refresh_requested_at&&fresh.updated_at>=refresh_requested_at){
                    status(fresh.connected?L"Fight lobby refreshed.":fresh.error[0]?fresh.error:L"Fight lobby refresh failed.");
                    refresh_requested_at=0;
                }
            }
            if(GetTickCount64()>=next_live_check){next_live_check=GetTickCount64()+250;refresh_live_cheats();}
            if(!test_mode&&GetTickCount64()>=next_auto_state_poll){
                next_auto_state_poll=GetTickCount64()+100;
                int match_state=fight_report_match_state();
                static int previous_match_state=-1;
                if(match_state==1||match_state==2)watch_fight_mods(previous_match_state!=1&&previous_match_state!=2,previous_match_state!=-1);
                if(match_state>=0)previous_match_state=match_state;
                if(match_state==1||match_state==2){
                    auto_report_armed=1;InterlockedExchange(&auto_report_saved,0);
                    InterlockedExchange(&auto_result_saved,0);auto_result_path[0]=0;
                    auto_report_finished_at=0;auto_report_retry_at=0;auto_report_failures=0;
                }else if(match_state==3&&auto_report_armed&&GetTickCount64()>=auto_report_retry_at&&
                         !InterlockedCompareExchange(&auto_report_saved,0,0)){
                    if(!auto_report_finished_at){
                        auto_report_finished_at=GetTickCount64();
                        log_line("Automatic fight report: finished state observed.");
                    }
                    if(InterlockedCompareExchange(&fight_report_busy,1,0)==0){
                        auto_report_retry_at=GetTickCount64()+3000; /* Before the worker, which may replace it. */
                        HANDLE thread=CreateThread(NULL,0,fight_report_worker,(void*)(intptr_t)1,0,NULL);
                        if(thread)CloseHandle(thread);
                        else InterlockedExchange(&fight_report_busy,0);
                    }
                }
            }
            if(!test_mode){EnterCriticalSection(&lock);int skip=menu.skip_splashes,suppress_online=menu.suppress_online_notices,instant_replay=menu.instant_replay,no_slowmo=menu.no_slowmo_assists,assist_speed=menu.assist_speed_percent,assist_duration=menu.assist_duration_percent,blood_gore=menu.blood_gore_level,no_doc=menu.no_doctor_stoppage,hide_hud=menu.hide_game_hud,fight_speed=menu.fight_speed,ref_stop=menu.ref_stoppage_mode,fight_ruleset=menu.fight_ruleset,no_gloves=menu.remove_gloves,ai_style=menu.ai_fight_style,bc_fov=menu.broadcast_fov,hide_ref=menu.hide_referee;LeaveCriticalSection(&lock);photo_mode_set_assist_timing(no_slowmo,assist_speed,assist_duration);{int fr=live_cheats_fight_ready();blood_gore_tick(blood_gore,no_doc,ref_stop,fight_ruleset,ai_style,hide_ref,fr);photo_mode_set_live_hide_hud(hide_hud,fr);photo_mode_set_fight_speed(fight_speed,fr);photo_mode_set_broadcast_fov(bc_fov,fr);bare_knuckle_tick(no_gloves,fr);int bs=bare_knuckle_state();if(bs!=bare_knuckle_last_state){char trace[120];snprintf(trace,sizeof(trace),"Glove removal: requested=%d state=%d (fresh fighter assembly required).",no_gloves,bs);log_line(trace);bare_knuckle_last_state=bs;}}int before=startup_options.state;int result=startup_options_tick(&startup_options,0x900000000ULL,skip,skip);if(progression_notice_state()==0&&GetTickCount64()>=progression_notice_retry_tick){progression_notice_retry_tick=GetTickCount64()+1000;progression_notice_prepare();}progression_notice_set(suppress_online);const char *notice_error=progression_notice_error();if(notice_error&&notice_error!=progression_notice_last_error){log_line(notice_error);progression_notice_last_error=notice_error;}if(GetTickCount64()>=progression_notice_trace_tick){unsigned long calls=0,suppressed=0,unmatched=0;int notice_state=progression_notice_state();progression_notice_trace_tick=GetTickCount64()+5000;progression_notice_counts(&calls,&suppressed,&unmatched);if(calls!=progression_notice_last_calls||notice_state!=progression_notice_last_state){char trace[160];snprintf(trace,sizeof(trace),"Post-fight notice: hook=%d enabled=%d calls=%lu suppressed=%lu unmatched=%lu.",notice_state,suppress_online,calls,suppressed,unmatched);log_line(trace);progression_notice_last_calls=calls;progression_notice_last_state=notice_state;}}int replay_before=instant_replay_gate.state,replay_after=instant_replay_gate_tick(&instant_replay_gate,0x900000000ULL,instant_replay);if(replay_after!=replay_before)log_line(replay_after<0?"Instant Replay gate waiting for verified callback (or conflict).":replay_after?"Instant Replay enabled for newly loaded fights.":"Instant Replay restored to game default.");if(result!=before)log_line(result<0?"Startup options waiting for verified game callbacks (or conflict).":result?"Experimental startup options applied in memory.":"Startup options restored to game defaults.");}
            EnterCriticalSection(&lock);if(startup_probe_press_until&&GetTickCount64()>=startup_probe_press_until)startup_release_confirm();LeaveCriticalSection(&lock);
            if(welcome_pending&&GetTickCount64()>=welcome_earliest&&(test_mode||InterlockedCompareExchange(&vulkan_active,0,0))&&(test_mode||foreground())&&!IsIconic(game_window)&&!input_redirected()){
                EnterCriticalSection(&lock);
                if(!menu.visible&&!menu.draining&&!menu.photo_active){menu_show(&menu);menu.page=PAGE_WELCOME;welcome_pending=0;WritePrivateProfileStringW(L"Menu",L"WelcomeShown",L"1",settings_path);reset_menu_owner();neutralize();action(MENU_OPEN);}
                LeaveCriticalSection(&lock);
            }
            tick();
        } else if (msg.message == WM_MENU_ACTION) {
            if (msg.wParam == MENU_OPEN) { position_overlay(); log_line("Menu opened.");log_timeline("tools_opened"); }
            else if (msg.wParam == MENU_RESUME) { ShowWindow(overlay, SW_HIDE); log_line("Resume selected."); }
            else if (msg.wParam == MENU_QUIT) {
                photo_mode_command(PHOTO_STOP);ShowWindow(overlay, SW_HIDE); log_line("Quit selected: posting WM_CLOSE to game window.");
                PostMessageW(game_window, WM_CLOSE, 0, 0);
            }
            else if(msg.wParam==MENU_WELCOME_DONE){WritePrivateProfileStringW(L"Menu",L"WelcomeShown",L"1",settings_path);}
            else if(msg.wParam==MENU_LOBBY_REFRESH){refresh_requested_at=GetTickCount64();status(L"Refreshing fight lobby...");lobby_bridge_refresh();}
            else if(msg.wParam==MENU_LOBBY_LINK){status(L"Opening browser approval for Parsectagon...");launch_lobby_account(L"--link-lobby");}
            else if(msg.wParam==MENU_LOBBY_UNLINK){status(L"Unlinking this PC from Parsectagon...");launch_lobby_account(L"--unlink-lobby");}
            else if(msg.wParam==MENU_LOBBY_OPEN_ROOM){
                wchar_t target[LOBBY_URL_LENGTH+100];EnterCriticalSection(&lock);lstrcpynW(target,lobby_open_url,sizeof(target)/sizeof(target[0]));LeaveCriticalSection(&lock);
                if(!target[0])status(L"Lobby URL unavailable. Refresh the page and try again.");
                else{
#ifdef QUIT_MENU_TEST
                    if(test_mode){EnterCriticalSection(&lock);lstrcpynW(test_lobby_url,target,sizeof(test_lobby_url)/sizeof(test_lobby_url[0]));LeaveCriticalSection(&lock);}
                    else
#endif
                    if((INT_PTR)ShellExecuteW(game_window,L"open",target,NULL,NULL,SW_SHOWNORMAL)<=32)status(L"Could not open your browser for the lobby.");
                }
            }
            else if(msg.wParam==MENU_SHORTCUT_CHANGED)save_binding(BIND_OPEN,0,menu_shortcut(&menu));
            else if(msg.wParam==MENU_AUTO_ICONS_CHANGED||msg.wParam==MENU_STYLE_CHANGED||msg.wParam==MENU_SCALE_CHANGED||msg.wParam==MENU_AUTO_LAUNCH_CHANGED||msg.wParam==MENU_GUIDE_CHANGED||msg.wParam==MENU_ACCESS_CHANGED)save_settings();
            else if(msg.wParam==MENU_LAUNCHER_SETTINGS){
#ifdef QUIT_MENU_TEST
                status(L"Test launcher setup requested; no desktop dialog opened.");
#else
                EnterCriticalSection(&lock);launcher_setup_active=1;LeaveCriticalSection(&lock);
                BOOL saved=launcher_settings_dialog(game_window,instance,settings_path);
                EnterCriticalSection(&lock);launcher_setup_active=0;menu.armed=0;LeaveCriticalSection(&lock);
                status(saved?L"Launcher settings saved.":L"Launcher settings unchanged.");
#endif
            }
            else if(msg.wParam==MENU_STARTUP_PATCH_OPEN){status(L"");if(!test_mode)startup_assets_check();}
            else if(msg.wParam==MENU_STARTUP_PATCH_APPLY){
                EnterCriticalSection(&lock);int enabled=menu.startup_patch_enable;LeaveCriticalSection(&lock);
#ifdef QUIT_MENU_TEST
                if(test_mode){status(L"Test startup patch; no files changed or game restarted.");}else
#endif
                if(startup_assets_status(NULL,0)==(enabled?GAME_ICONS_XBOX:GAME_ICONS_PS))status(L"These startup screens are already selected.");
                else if(startup_assets_apply(game_window,enabled)){photo_mode_command(PHOTO_STOP);EnterCriticalSection(&lock);menu_close(&menu,MENU_RESUME);LeaveCriticalSection(&lock);ShowWindow(overlay,SW_HIDE);}
                else status(L"Could not prepare startup patch. The game was left running.");
            }
            else if(msg.wParam==MENU_GAME_ICONS_OPEN){if(!test_mode)game_icons_check();}
            else if(msg.wParam==MENU_GAME_ICONS_EDIT){
#ifdef QUIT_MENU_TEST
                if(test_mode)status(L"Test mapping editor; no desktop window opened.");else
#endif
                if(game_icons_edit_bindings(game_window))status(L"Opening Controller Icons Mod (close the game before patching)...");
                else status(L"Could not open Controller Icons Mod.");
            }
            else if(msg.wParam==MENU_GAME_ICONS_APPLY){
                EnterCriticalSection(&lock);int style=menu.game_icons_style;LeaveCriticalSection(&lock);
#ifdef QUIT_MENU_TEST
                if(test_mode){++test_game_icon_applies;test_game_icons=style==0?GAME_ICONS_XBOX:style==1?GAME_ICONS_KEYBOARD:GAME_ICONS_PS;status(L"Test icons applied; no game files changed.");}else
#endif
                if(game_icons_apply(game_window,style)){EnterCriticalSection(&lock);menu_close(&menu,MENU_RESUME);LeaveCriticalSection(&lock);ShowWindow(overlay,SW_HIDE);}
                else status(L"Icons could not start. Check the game folder, backup and launcher.");
            }
            else if(msg.wParam==MENU_CHECK_UPDATES||msg.wParam==MENU_EXPORT_DIAGNOSTICS){
#ifdef QUIT_MENU_TEST
                status(msg.wParam==MENU_EXPORT_DIAGNOSTICS?L"Test support report; no files or desktop app opened.":L"Test update check; no network or desktop app opened.");
#else
                wchar_t path[1200],bin[1024],arguments[1200];DWORD n=GetModuleFileNameW(instance,bin,1024);wchar_t *slash=n&&n<1024?wcsrchr(bin,L'\\'):NULL;
                BOOL opened=FALSE;
                if(slash){*slash=0;swprintf(path,1200,L"%ls\\ufc6_menu_config.exe",bin);swprintf(arguments,1200,L"--update --folder \"%ls\"",bin);if(msg.wParam==MENU_EXPORT_DIAGNOSTICS)swprintf(arguments,1200,L"--diagnostics \"%ls\" %ls %lu",bin,InterlockedCompareExchange(&vulkan_active,0,0)?L"active":L"inactive",(unsigned long)GetCurrentProcessId());
                    SHELLEXECUTEINFOW launch={.cbSize=sizeof(launch),.lpVerb=L"open",.lpFile=path,.lpParameters=arguments,.lpDirectory=bin,.nShow=SW_SHOWNORMAL};opened=ShellExecuteExW(&launch);}
                if(opened){EnterCriticalSection(&lock);menu_close(&menu,MENU_RESUME);LeaveCriticalSection(&lock);ShowWindow(overlay,SW_HIDE);ShowWindow(game_window,SW_MINIMIZE);}
                else status(L"Support/update helper could not start. Run the latest overlay setup.");
#endif
            }
            else if(msg.wParam==MENU_BACKUP_OPEN)status(L"");
            else if(msg.wParam==MENU_BACKUP_CREATE){
#ifdef QUIT_MENU_TEST
                status(L"Test backup requested; save files were not accessed.");
#else
                save_backups_create();
#endif
            }
            else if(msg.wParam==MENU_BACKUP_FOLDER){
#ifdef QUIT_MENU_TEST
                status(L"Test backups folder action; Explorer was not opened.");
#else
                if(save_backups_open()){ShowWindow(game_window,SW_MINIMIZE);}else status(L"Create a backup first to open its folder.");
#endif
            }
            else if(msg.wParam==MENU_INSTANT_REPLAY_CHANGED){save_settings();status(menu.instant_replay?L"Instant Replay On for new offline fights.":L"Instant Replay Off for new fights.");}
            else if(msg.wParam==MENU_NO_SLOWMO_CHANGED){
                AssistTiming c=assist_timing_normalize(menu.no_slowmo_assists,menu.assist_speed_percent,menu.assist_duration_percent);
                photo_mode_set_assist_timing(c.mode,c.speed_percent,c.duration_percent);save_settings();
                wchar_t message[160];swprintf(message,160,L"Assist test: %ls | Speed: %ls%ls | Event cap: %d%%",assist_timing_preset_label(assist_timing_preset(c)),assist_timing_speed_label(c.mode),c.mode==4?L" (see custom value)":L"",c.duration_percent);status(message);
                char trace[160];snprintf(trace,sizeof(trace),"Assist timing test: preset=%d speed_mode=%d custom_speed=%d%% event_duration_cap=%d%%",assist_timing_preset(c),c.mode,c.speed_percent,c.duration_percent);log_line(trace);
            }
            else if(msg.wParam==MENU_BLOOD_GORE_CHANGED){static const wchar_t *gl[]={L"Blood & Gore: Off (Clean).",L"Blood & Gore: Low.",L"Blood & Gore: Normal (stock).",L"Blood & Gore: Heavy.",L"Blood & Gore: Brutal."};blood_gore_set(menu.blood_gore_level,menu.no_doctor_stoppage,menu.ref_stoppage_mode,menu.fight_ruleset,menu.ai_fight_style,menu.hide_referee);save_settings();status(gl[(menu.blood_gore_level>=0&&menu.blood_gore_level<=4)?menu.blood_gore_level:2]);}
            else if(msg.wParam==MENU_NO_DOCTOR_STOPPAGE_CHANGED){blood_gore_set(menu.blood_gore_level,menu.no_doctor_stoppage,menu.ref_stoppage_mode,menu.fight_ruleset,menu.ai_fight_style,menu.hide_referee);save_settings();status(menu.no_doctor_stoppage?L"No doctor stoppages: On (cut stoppages disabled).":L"No doctor stoppages: Off (game default).");}
            else if(msg.wParam==MENU_HIDE_GAME_HUD_CHANGED){photo_mode_set_live_hide_hud(menu.hide_game_hud,live_cheats_fight_ready());save_settings();wchar_t key[40],line[120];binding_hint(BIND_HIDE_HUD,key,40);swprintf(line,120,key[0]?L"Hide game HUD: On (press %ls anytime to restore).":L"Hide game HUD: On.",key);status(menu.hide_game_hud?line:L"Hide game HUD: Off.");}
            else if(msg.wParam==MENU_FIGHT_SPEED_CHANGED){static const wchar_t *fs[]={L"Fight speed: 0.50x Slow-Mo.",L"Fight speed: 0.75x Tactical.",L"Fight speed: 1.0x Normal.",L"Fight speed: 1.25x Fast.",L"Fight speed: 1.50x Turbo."};photo_mode_set_fight_speed(menu.fight_speed,live_cheats_fight_ready());save_settings();status(fs[(menu.fight_speed>=0&&menu.fight_speed<=4)?menu.fight_speed:2]);}
            else if(msg.wParam==MENU_REF_STOPPAGE_CHANGED){static const wchar_t *rs[]={L"Ref stoppage: Normal (game default).",L"Ref stoppage: Late (Mario Yamasaki mode).",L"Ref stoppage: Disabled (no ref stoppages)."};blood_gore_set(menu.blood_gore_level,menu.no_doctor_stoppage,menu.ref_stoppage_mode,menu.fight_ruleset,menu.ai_fight_style,menu.hide_referee);save_settings();status(rs[(menu.ref_stoppage_mode>=0&&menu.ref_stoppage_mode<=2)?menu.ref_stoppage_mode:0]);}
            else if(msg.wParam==MENU_REMOVE_GLOVES_CHANGED){bare_knuckle_tick(menu.remove_gloves,live_cheats_fight_ready());save_settings();status(menu.remove_gloves?L"Remove gloves: On. Wait at the main menu until ready, then load a fresh fight.":L"Remove gloves: Off. Return to the main menu, then load a fresh fight to restore gloves.");}
            else if(msg.wParam==MENU_FIGHT_RULESET_CHANGED){static const wchar_t *fr[]={L"Fight ruleset: Normal (game default).",L"Bare-Knuckle: 1.85x damage; glove removal enabled for fresh fights.",L"Fight ruleset: Glass Cannon (3.25x dmg, 1-shot KOs).",L"Fight ruleset: Iron Chin (0.40x dmg, 5-round war).",L"Fight ruleset: Rampage Slams (4x slam dmg)."};blood_gore_set(menu.blood_gore_level,menu.no_doctor_stoppage,menu.ref_stoppage_mode,menu.fight_ruleset,menu.ai_fight_style,menu.hide_referee);bare_knuckle_tick(menu.remove_gloves,live_cheats_fight_ready());save_settings();status(fr[(menu.fight_ruleset>=0&&menu.fight_ruleset<=4)?menu.fight_ruleset:0]);}
            else if(msg.wParam==MENU_AI_STYLE_CHANGED){static const wchar_t *ai[]={L"AI fight style: Normal (stock CPU).",L"AI fight style: Stand & Bang (no takedowns/clinch).",L"AI fight style: Brawler (high strike output).",L"AI fight style: Dagestani (heavy wrestling & clinch).",L"AI fight style: Sub Hunter (aggressive submissions)."};blood_gore_set(menu.blood_gore_level,menu.no_doctor_stoppage,menu.ref_stoppage_mode,menu.fight_ruleset,menu.ai_fight_style,menu.hide_referee);save_settings();status(ai[(menu.ai_fight_style>=0&&menu.ai_fight_style<=4)?menu.ai_fight_style:0]);}
            else if(msg.wParam==MENU_BROADCAST_FOV_CHANGED){static const wchar_t *bf[]={L"Camera FOV: Default.",L"Camera FOV: Cinematic (-8\x00B0).",L"Camera FOV: Wide (+10\x00B0).",L"Camera FOV: Ultra-Wide (+20\x00B0).",L"Camera FOV: Max (+30\x00B0)."};photo_mode_set_broadcast_fov(menu.broadcast_fov,live_cheats_fight_ready());save_settings();status(bf[(menu.broadcast_fov>=0&&menu.broadcast_fov<=4)?menu.broadcast_fov:0]);}
            else if(msg.wParam==MENU_HIDE_REFEREE_CHANGED){blood_gore_set(menu.blood_gore_level,menu.no_doctor_stoppage,menu.ref_stoppage_mode,menu.fight_ruleset,menu.ai_fight_style,menu.hide_referee);save_settings();status(menu.hide_referee?L"Hide referee: On (ghost ref enabled).":L"Hide referee: Off (visible).");}
            else if(msg.wParam==MENU_REPLACE_ONLINE_CHANGED){save_settings();status(menu.replace_online_tab?L"Parsectagon opens on the Online tab.":OVERLAY_GAME_NAME L" Online tab restored. F10 > Parsectagon remains available.");}
            else if(msg.wParam==MENU_UNLOCK_DLC_CHANGED){save_settings();
#ifdef UFC4_OVERLAY
                ufc4_set_unlock_enabled(menu.unlock_dlc);
#endif
                status(menu.unlock_dlc?L"DLC fighters & vanity items unlocked.":L"DLC & vanity unlock disabled (defaults restored).");}
            else if(msg.wParam==MENU_FAVORITES_CHANGED){save_settings();status(L"Favorites updated.");}
            else if(msg.wParam==MENU_FAVORITES_FIRST_CHANGED){save_settings();status(menu.open_favorites_first?L"Overlay will open on your favorites.":L"Overlay will open on the tab you last used.");}
            else if(msg.wParam==MENU_OPEN_PARSECTAGON||msg.wParam==MENU_OPEN_DISCORD||msg.wParam==MENU_OPEN_GITHUB){
                const wchar_t *url=msg.wParam==MENU_OPEN_PARSECTAGON?L"https://parsectagon.cc":msg.wParam==MENU_OPEN_DISCORD?L"https://discord.gg/a84pBw2Ff":L"https://github.com/thyaguster/ufc6-parsectagon-overlay";
                ShellExecuteW(NULL,L"open",url,NULL,NULL,SW_SHOWNORMAL);
                status(msg.wParam==MENU_OPEN_PARSECTAGON?L"Opened parsectagon.cc in browser.":msg.wParam==MENU_OPEN_DISCORD?L"Opened Discord invite in browser.":L"Opened GitHub repository in browser.");
            }
            else if(msg.wParam==MENU_FPV_CAMERA_CHANGED){
                EnterCriticalSection(&lock);int m=menu.fpv_mode;LeaveCriticalSection(&lock);
                photo_mode_fpv_set(m);
                int d=photo_mode_fpv_diag();
                wchar_t sbuf[128];
                static const wchar_t *cam_n[]={L"Off",L"Fighter 1",L"Fighter 2",L"Ref-Cam",L"Ringside"};
                swprintf(sbuf,128,L"Camera %ls (diag=%d).",cam_n[(m>=0&&m<5)?m:0],d);
                status(sbuf);
            }
            else if(msg.wParam==MENU_FPV_TUNE_CHANGED){
                EnterCriticalSection(&lock);int p=menu.fpv_pitch_deg,h=menu.fpv_height_offset_cm,f=menu.fpv_fwd_offset_cm,fov=menu.fpv_fov_deg,grp=menu.fpv_grapple_cm,hh=menu.fpv_hide_head,at=menu.fpv_auto_trigger,feel=menu.fpv_head_feel,cage=menu.fpv_show_cage;LeaveCriticalSection(&lock);
                int fov_v=(fov>=60&&fov<=110)?fov:90;
                float grp_m=grp<0?0.f:(grp==0?0.65f:grp*0.01f);
                photo_mode_fpv_adjust((float)p,(float)h*0.01f,(float)f*0.01f,fov_v,grp_m);
                photo_mode_fpv_set_extras(hh,at);
                photo_mode_fpv_set_feel(feel);
                photo_mode_fpv_set_cage(cage);
                save_settings();
                static const wchar_t *an[]={L"Manual",L"Replays",L"Live Fight",L"Fight+Replays"};
                static const wchar_t *fn[]={L"Gimbal",L"Natural",L"Helmet"};
                wchar_t sbuf[180];swprintf(sbuf,180,L"FPV %ls | %ls | Head %ls | FOV %d\x00B0.",an[at&3],fn[(feel>=0&&feel<3)?feel:0],hh?L"Hidden":L"Visible",fov_v);
                status(sbuf);
            }
            else if(msg.wParam==MENU_AVATAR_REPAIR_START)avatar_change_mode(AVATAR_READBACK_REPAIR);
            else if(msg.wParam==MENU_AVATAR_REPAIR_FINISH)avatar_change_mode(AVATAR_READBACK_OFF);
            else if(msg.wParam==MENU_AVATAR_ALWAYS_CHANGED){
                if(menu.avatar_mode==AVATAR_READBACK_REPAIR)status(L"Finish portrait repair first.");
                else avatar_change_mode(menu.avatar_mode==AVATAR_READBACK_ALWAYS?AVATAR_READBACK_OFF:AVATAR_READBACK_ALWAYS);
            }
            else if(msg.wParam==MENU_DECISION_REPLAY_CHANGED){save_settings();status(menu.decision_replays?L"Decision replays On for new offline fights.":L"Off for new fights; the current replay remains available.");}
            else if(msg.wParam==MENU_AUDIO_FOCUS_CHANGED){save_settings();status(menu.mute_background?L"Background audio muting On.":L"Background audio muting Off.");}
            else if(msg.wParam==MENU_STARTUP_CHANGED){save_settings();EnterCriticalSection(&lock);int skip_s=menu.skip_splashes;if(menu.startup_popups){startup_probe_deadline=GetTickCount64()+300000;startup_probe_seen=0;}else startup_release_confirm();LeaveCriticalSection(&lock);
#ifdef UFC4_OVERLAY
                ufc4_sync_skip_movies(skip_s);
                status(L"Intro skip saved for the next launch.");
#else
                (void)skip_s;
                status(L"Startup options saved. Online notice suppression updates immediately.");
#endif
            }
            else if(msg.wParam==MENU_ONLINE_NOTICES_CHANGED){save_settings();EnterCriticalSection(&lock);int enabled=menu.suppress_online_notices;LeaveCriticalSection(&lock);progression_notice_set(enabled);status(enabled?L"Offline post-fight notices suppressed.":L"Offline post-fight notices restored.");}
            else if(msg.wParam==MENU_FIGHT_REPORT_OPEN||msg.wParam==MENU_FIGHT_REPORT_REFRESH){
                refresh_fight_report_summary();
                if(msg.wParam==MENU_FIGHT_REPORT_REFRESH)status(latest_report.available?L"Fight report status refreshed.":L"No saved fight reports found.");
            }
            else if(msg.wParam==MENU_FIGHT_REPORT_RETRY){
                refresh_fight_report_summary();
                EnterCriticalSection(&lock);FightReportSummary rep=latest_report;LeaveCriticalSection(&lock);
                if(!rep.available){status(L"No saved fight report found to upload.");}
#ifdef QUIT_MENU_TEST
                else if(test_mode){
                    EnterCriticalSection(&lock);latest_report.upload_state=REPORT_UPLOAD_WAITING;latest_report.upload_error[0]=0;LeaveCriticalSection(&lock);
                    status(L"Retrying fight report upload...");
                }
#endif
                else{
                    wchar_t err_path[MAX_PATH],helper[LAUNCH_PATH+40];
                    swprintf(err_path,MAX_PATH,L"%ls.upload-error.txt",rep.file_path);
                    DeleteFileW(err_path);
                    swprintf(helper,LAUNCH_PATH+40,L"%ls\\ufc6_menu_icons.exe",performance_bin);
                    EnterCriticalSection(&lock);latest_report.upload_state=REPORT_UPLOAD_WAITING;latest_report.upload_error[0]=0;LeaveCriticalSection(&lock);
                    launch_fight_report_upload(helper,rep.file_path);
                    status(L"Retrying fight report upload...");
                }
            }
            else if(msg.wParam==MENU_FIGHT_EXPORT){
#ifdef QUIT_MENU_TEST
                if(test_mode)status(L"Test fight report action; no game data or files read.");
                else
#endif
                {
                    if(InterlockedCompareExchange(&fight_report_busy,1,0))status(L"Fight report capture is already running.");
                    else{
                        EnterCriticalSection(&lock);
                        lstrcpyW(fight_report_last_status,L"Capturing fight report...");
                        LeaveCriticalSection(&lock);
                        HANDLE thread=CreateThread(NULL,0,fight_report_worker,NULL,0,NULL);
                        if(thread){CloseHandle(thread);status(L"Capturing fight report in the background...");}
                        else{InterlockedExchange(&fight_report_busy,0);status(L"Could not start the report capture.");}
                    }
                }
            }
            else if(msg.wParam==MENU_OPEN_SCREENSHOTS)open_screenshots_folder();
            else if(msg.wParam==MENU_RESET_SETTINGS)reset_overlay_settings();
            else if(msg.wParam==MENU_NEXT_HIT_KO){
                int ok=0;EnterCriticalSection(&lock);
#ifdef QUIT_MENU_TEST
                if(test_mode){ko_status=ko_status==1?3:1;ok=1;}else
#endif
                {ReplaySnapshot replay;replay_snapshot(&replay);if(foreground()&&!menu.photo_active&&!replay.available)ok=live_ko_toggle();}
                LeaveCriticalSection(&lock);refresh_live_cheats();
                status(!ok?L"Cannot arm yet. Resume a fight with Player 1, then try again.":ko_status==1?L"Next hit KO armed for 25 seconds. Land a head strike.":L"Next hit KO cancelled.");
            }
            else if(msg.wParam==MENU_CHEAT_STAMINA||msg.wParam==MENU_CHEAT_HEALTH)change_live_cheat(msg.wParam==MENU_CHEAT_STAMINA?LIVE_STAMINA:LIVE_HEALTH);
            else if(msg.wParam==MENU_SPARRING_CLOCK){
                live_cheats_sparring_clock_toggle();
                status(live_cheats_sparring_clock_get()?L"Sparring clock paused (Training_TimeRemaining).":L"Sparring clock resumed.");
            }
            else if(msg.wParam==MENU_BIND_KEY_CAPTURE){key_capture_ready=0;captured_key=0;}
            else if(msg.wParam==MENU_BIND_CLEAR_KEY)save_binding(menu.binding_action,1,0);
            else if(msg.wParam==MENU_BIND_CLEAR_PAD)save_binding(menu.binding_action,0,menu.binding_action==BIND_OPEN?OPEN_CHORD:0);
            else if(msg.wParam==MENU_BIND_PAD_CHANGED)save_binding(menu.capture_target,0,menu.assigned_chord);
            else if(msg.wParam==MENU_WINDOW_SIZE_CHANGED){EnterCriticalSection(&lock);preferences.window_size=menu.window_size;LeaveCriticalSection(&lock);save_settings();status(L"Window size saved.");}
            else if(msg.wParam==MENU_FONT_CHANGED){EnterCriticalSection(&lock);preferences.font_size=16+menu.font_index*2;LeaveCriticalSection(&lock);save_settings();status(L"Font size saved.");}
            else if(msg.wParam==MENU_BOX_STYLE_CHANGED){EnterCriticalSection(&lock);preferences.box_style=menu.box_style;LeaveCriticalSection(&lock);save_settings();status(L"Box style saved.");}
            else if(msg.wParam==MENU_LAYOUT_STYLE_CHANGED){EnterCriticalSection(&lock);preferences.layout_style=menu.layout_style;preferences.master_preset=PRESET_CUSTOM;LeaveCriticalSection(&lock);save_settings();}
            else if(msg.wParam==MENU_BACKDROP_STYLE_CHANGED){EnterCriticalSection(&lock);preferences.backdrop_style=menu.backdrop_style;preferences.scrim_mode=menu.scrim_mode;preferences.scrim_opacity=menu.scrim_opacity;preferences.scrim_preset=menu.scrim_preset;preferences.master_preset=PRESET_CUSTOM;LeaveCriticalSection(&lock);save_settings();}
            else if(msg.wParam==MENU_MASTER_PRESET_CHANGED){EnterCriticalSection(&lock);preferences.master_preset=menu.master_preset;preferences.layout_style=menu.layout_style;preferences.backdrop_style=menu.backdrop_style;preferences.box_style=menu.box_style;preferences.theme_choice=menu.theme_selection;LeaveCriticalSection(&lock);apply_theme();save_settings();status(L"Preset updated.");}
            else if(msg.wParam==MENU_THEME_CHANGED){EnterCriticalSection(&lock);preferences.theme_choice=menu.theme_selection;LeaveCriticalSection(&lock);apply_theme();save_settings();}
            else if(msg.wParam==MENU_TRAINING_MULTIPLIER){
                EnterCriticalSection(&lock);int factor=menu_training_multiplier(&menu);
#ifdef QUIT_MENU_TEST
                if(test_mode)career.training_multiplier=(uint32_t)factor;else
#endif
                {career_cheats_training_multiplier(factor);career_cheats_snapshot(&career);}
                LeaveCriticalSection(&lock);save_settings();status(L"Training reward multiplier saved.");
            }
            else if(msg.wParam==MENU_MOVE_XP_MULTIPLIER){
                EnterCriticalSection(&lock);int factor=menu_move_xp_multiplier(&menu);
#ifdef QUIT_MENU_TEST
                if(test_mode)career.move_xp_multiplier=(uint32_t)factor;else
#endif
                {career_cheats_move_xp_multiplier(factor);career_cheats_snapshot(&career);}
                LeaveCriticalSection(&lock);save_settings();status(L"Move XP multiplier saved.");
            }
            else if(msg.wParam==MENU_CAREER_LONGEVITY){
                EnterCriticalSection(&lock);int enabled=!career.longevity_requested,ok=0;
#ifdef QUIT_MENU_TEST
                if(test_mode){career.longevity_enabled=enabled;career.longevity_requested=enabled;ok=1;}else
#endif
                {ok=career_cheats_protect_longevity(enabled);career_cheats_snapshot(&career);}
                LeaveCriticalSection(&lock);
                if(ok)save_settings();
                status(ok?(enabled?L"Longevity protection On. Choice saved.":L"Longevity protection Off. Choice saved."):L"Open a verified career hub to enable protection.");
            }
            else if(msg.wParam==MENU_CAREER_ADD)add_career_value();
            else if(msg.wParam==MENU_CAREER_STAT_ADJUST){
                EnterCriticalSection(&lock);
                int idx=menu.stat_edit_index,delta=menu.stat_edit_delta,ok=0,nv=0;
                if(idx>=0&&idx<CAREER_STAT_COUNT&&career.stats_ready&&career.stats_present[idx]){
                    nv=(int)career.stats[idx]+delta;
                    if(nv<1)nv=1;
                    if(nv>100)nv=100;
                    ok=career_cheats_set_stat(idx,nv);
                    if(ok)career_cheats_snapshot(&career);
                }
                LeaveCriticalSection(&lock);
                if(ok){wchar_t buf[96];swprintf(buf,96,L"Stat set to %d.",nv);status(buf);}
                else status(L"Open a UFC 6 Career hub to edit fighter stats.");
            }
            else if(msg.wParam==MENU_CAREER_STATS_MAX){
                EnterCriticalSection(&lock);
                int ok=career_cheats_boost_all_stats(100);
                if(ok)career_cheats_snapshot(&career);
                LeaveCriticalSection(&lock);
                status(ok?L"All fighter stats set to 100.":L"Open a UFC 6 Career hub to edit fighter stats.");
            }
            else if(msg.wParam==MENU_CAREER_STATS_BOOST){
                EnterCriticalSection(&lock);
                int ok=career_cheats_boost_all_stats(5);
                if(ok)career_cheats_snapshot(&career);
                LeaveCriticalSection(&lock);
                status(ok?L"Boosted all fighter stats by +5.":L"Open a UFC 6 Career hub to edit fighter stats.");
            }
            else if(msg.wParam==MENU_GAMEBAR_CHANGED)change_gamebar();
            else if(msg.wParam==MENU_PERFORMANCE_OPEN)open_performance();
            else if(msg.wParam==MENU_PERFORMANCE_SAVE)save_performance(0);
            else if(msg.wParam==MENU_PERFORMANCE_RESTART)save_performance(1);
            else if(msg.wParam==MENU_SCREENSHOT_UI_CHANGED){save_settings();log_timeline("screenshot_ui_setting_changed");status(menu.screenshot_include_ui?L"Screenshots include the overlay. Turn Off for clean photos.":L"Screenshots exclude the overlay.");}
            else if(msg.wParam==MENU_PHOTO_EFFECTS_CHANGED){save_settings();EnterCriticalSection(&lock);PhotoEffects settings=menu.effects;LeaveCriticalSection(&lock);char line[200];snprintf(line,sizeof(line),"Photo effects changed: filter=%d strength=%d exposure=%d contrast=%d saturation=%d vignette=%d grain=%d bars=%d watermark=%d",settings.preset,settings.strength,settings.exposure,settings.contrast,settings.saturation,settings.vignette,settings.grain,settings.bars,settings.watermark);log_line(line);}
            else if(msg.wParam==MENU_PHOTO_SPEED_CHANGED){save_settings();}
#ifdef UFC4_OVERLAY
            else if(msg.wParam==MENU_PERFORMANCE_OPEN||msg.wParam==MENU_TRAINING_MULTIPLIER||msg.wParam==MENU_MOVE_XP_MULTIPLIER||msg.wParam==MENU_CAREER_LONGEVITY||msg.wParam==MENU_DECISION_REPLAY_CHANGED||msg.wParam==MENU_INSTANT_REPLAY_CHANGED||msg.wParam==MENU_NO_SLOWMO_CHANGED||msg.wParam==MENU_BLOOD_GORE_CHANGED||msg.wParam==MENU_NO_DOCTOR_STOPPAGE_CHANGED||msg.wParam==MENU_HIDE_GAME_HUD_CHANGED||msg.wParam==MENU_FIGHT_SPEED_CHANGED||msg.wParam==MENU_REF_STOPPAGE_CHANGED||msg.wParam==MENU_FIGHT_RULESET_CHANGED||msg.wParam==MENU_REMOVE_GLOVES_CHANGED||msg.wParam==MENU_AI_STYLE_CHANGED||msg.wParam==MENU_BROADCAST_FOV_CHANGED||msg.wParam==MENU_HIDE_REFEREE_CHANGED||msg.wParam==MENU_STARTUP_PATCH_OPEN||msg.wParam==MENU_CHECK_UPDATES||msg.wParam==MENU_EXPORT_DIAGNOSTICS){status(L"Not yet available in UFC 4.");}
#endif
            else if(msg.wParam==MENU_PHOTO_ENTER){if(!photo_mode_blocks_input())start_photo();}
            else if(msg.wParam==MENU_PHOTO_FREEZE){if(photo_mode_blocks_input())photo_freeze_action();else status(L"Enter Photo Mode first.");}
            else if(msg.wParam==MENU_PHOTO_HUD){if(photo_mode_blocks_input())photo_mode_command(PHOTO_HUD);else status(L"Enter Photo Mode first.");}
            else if(msg.wParam==MENU_PHOTO_CAGE){PhotoSnapshot snap;photo_mode_snapshot(&snap);if(!snap.cage_available)status(L"Cage control is unavailable on this session.");else if(photo_mode_blocks_input())photo_mode_command(PHOTO_CAGE);else status(L"Enter Photo Mode first.");}
            else if(msg.wParam==MENU_PHOTO_HELP){EnterCriticalSection(&lock);menu.photo_help_hidden=!menu.photo_help_hidden;LeaveCriticalSection(&lock);}
            else if(msg.wParam==MENU_PHOTO_RESET){if(photo_mode_blocks_input())photo_mode_command(PHOTO_RESET);else status(L"Enter Photo Mode first.");}
            else if(msg.wParam==MENU_PHOTO_EXIT)photo_mode_command(PHOTO_STOP);
            else if(msg.wParam==MENU_SCREENSHOT)request_screenshot();
            else if(msg.wParam==MENU_SCREENSHOT_OVERLAY)request_screenshot();
            else if(msg.wParam==MENU_RESTART) {
                ShowWindow(overlay,SW_HIDE);
#ifdef QUIT_MENU_TEST
                log_line("Test restart requested; no game was closed.");
                status(L"Test restart requested.");
#else
                if(!menu_restart_game(game_window,instance)) {
                    EnterCriticalSection(&lock);menu.draining=0;menu_show(&menu);LeaveCriticalSection(&lock);
                    status(L"Restart could not start; the game is still running.");
                }
#endif
            }
            else if(msg.wParam==MENU_SHUTDOWN||msg.wParam==MENU_REBOOT) {
                ShowWindow(overlay,SW_HIDE);
                if(!test_mode&&(!foreground()||input_redirected())){
                    EnterCriticalSection(&lock);menu.draining=0;menu_show(&menu);LeaveCriticalSection(&lock);
                    status(L"Power action cancelled because controller input is unavailable.");continue;
                }
#ifdef QUIT_MENU_TEST
                log_line("Test shutdown requested; no Windows power operation was called.");
#else
                EnterCriticalSection(&lock);BOOL auto_launch=menu_auto_launch(&menu);LeaveCriticalSection(&lock);
                if(!(msg.wParam==MENU_REBOOT?menu_reboot_pc(game_window,instance,auto_launch):menu_shutdown_pc(game_window,instance))){
                    EnterCriticalSection(&lock);menu.draining=0;menu_show(&menu);LeaveCriticalSection(&lock);
                    status(L"Power action could not start; the game is still running.");
                }
#endif
            }
            InvalidateRect(overlay, NULL, FALSE);
        } else if(msg.message==WM_BINDING_ACTION){if(msg.wParam==BIND_PHOTO)photo_shortcut_entry_queued=0;run_binding((int)msg.wParam);
        } else if(msg.message==WM_FIGHT_REPORT_READY){
            refresh_fight_report_summary();
            EnterCriticalSection(&lock);
            lstrcpynW(fight_report_last_status,fight_report_message,120);
            LeaveCriticalSection(&lock);
            status(fight_report_message);InvalidateRect(overlay,NULL,FALSE);
        } else if(msg.message==WM_SCREENSHOT_READY){
            EnterCriticalSection(&lock);
            if(menu.visible&&menu.page==PAGE_MAIN&&menu.selection==MAIN_SCREENSHOT){menu.page=PAGE_SCREENSHOT;menu.selection=1;menu.armed=0;}
            LeaveCriticalSection(&lock);InvalidateRect(overlay,NULL,FALSE);
        } else if (msg.message == WM_MENU_TOGGLE && (test_mode||foreground())) toggle_menu();
        else { TranslateMessage(&msg); DispatchMessageW(&msg); }
    }
    lobby_bridge_stop();
    stop_live_cheats();
    if(!test_mode)audio_session_mute_close();
    gamebar_monitor_stop();
    DestroyWindow(overlay);
    /* Keep hooks and their code mapped until the engine exits. Never unload this DLL live. */
    return 0;
}

#ifdef QUIT_MENU_TEST
static void fake_button(void *c,int id,uint32_t button,bool down) {(void)c;(void)id;(void)button;(void)down;}
static void fake_disconnect(void *c,int id){(void)c;(void)id;}
static void fake_axis(void *c,int id,int a,int v) {(void)c;(void)id;(void)a;(void)v;}
__declspec(dllexport) void MenuTestStart(HWND owner) {
    test_mode = 1; game_window = owner; original_button = fake_button; original_axis = fake_axis;original_disconnect=fake_disconnect;
    HANDLE h = CreateThread(NULL,0,worker,NULL,0,NULL); if (h) CloseHandle(h);
}
__declspec(dllexport) void MenuTestButton(uint32_t button,int down) {hooked_button((void*)1,1,button,down != 0);}
__declspec(dllexport) void MenuTestButtonDevice(int id,uint32_t button,int down){hooked_button((void*)1,id,button,down!=0);}
__declspec(dllexport) void MenuTestPlayers(int primary,int secondary){EnterCriticalSection(&lock);test_primary_id=primary;test_secondary_id=secondary;refresh_native_players();LeaveCriticalSection(&lock);}
__declspec(dllexport) int MenuTestTextClips(int reset){int value=test_text_clips;if(reset)test_text_clips=0;return value;}
__declspec(dllexport) int MenuTestGameIcons(void){return test_game_icons|(test_game_icon_applies<<8);}
__declspec(dllexport) int MenuTestLongevity(void){return career.longevity_requested;}
__declspec(dllexport) int MenuTestCheatEnabled(int which){return which>=0&&which<LIVE_COUNT?live_enabled[which]:-1;}
__declspec(dllexport) int MenuTestCheatStatus(int which,int value){if(which<0||which>=LIVE_COUNT)return -1;EnterCriticalSection(&lock);if(value>=0&&value<=LIVE_GAME){test_live_status[which]=value;if(value==LIVE_OFF)test_live_requested[which]=0;else if(value==LIVE_ON)test_live_requested[which]=1;}LeaveCriticalSection(&lock);refresh_live_cheats();return live_status[which];}
__declspec(dllexport) int MenuTestFolderRequests(void){return test_folder_requests;}
__declspec(dllexport) void MenuTestScreenshotName(wchar_t *out,int count){EnterCriticalSection(&lock);if(count>0)lstrcpynW(out,last_screenshot_name,count);LeaveCriticalSection(&lock);}
__declspec(dllexport) void MenuTestSettingsMode(int legacy){EnterCriticalSection(&lock);menu.settings_legacy=legacy!=0;LeaveCriticalSection(&lock);}
__declspec(dllexport) void MenuTestLayoutStyle(int style){EnterCriticalSection(&lock);if(style>=0&&style<LAYOUT_COUNT)menu.layout_style=style;LeaveCriticalSection(&lock);}
__declspec(dllexport) void MenuTestCapturePage(int page,int tab,int selection,int fpv){
    EnterCriticalSection(&lock);
    if(page>=PAGE_MAIN&&page<=PAGE_FAVORITE_SEARCH&&tab>=0&&tab<TOPBAR_COUNT){
        menu.page=page;menu.topbar_tab=tab;menu.selection=selection;menu.fpv_mode=fpv;
        menu.visible=1;menu.draining=0;menu.armed=0;
        menu.settings_subtab=0;menu.cheats_subtab=0;menu.photo_subtab=0;menu.stat_category=0;
        if(menu_is_top_edge_layout(&menu)){
            const int sections[]={PAGE_APPEARANCE,PAGE_CONTROLS,PAGE_GAME_SETTINGS,PAGE_TOOLS};
            for(int i=0;i<4;++i)if(page==sections[i]){
                menu.page=PAGE_MAIN;menu.topbar_tab=TOPBAR_SETTINGS;menu.settings_subtab=i;
            }
        }
    }
    LeaveCriticalSection(&lock);
}
__declspec(dllexport) void MenuTestCaptureSubtabs(int cheats,int stats){
    EnterCriticalSection(&lock);
    if(cheats>=0&&cheats<=4)menu.cheats_subtab=cheats;
    if(stats>=0&&stats<=3)menu.stat_category=stats;
    LeaveCriticalSection(&lock);
}
__declspec(dllexport) void MenuTestLegacySettings(void){EnterCriticalSection(&lock);menu.settings_legacy=1;menu.page=PAGE_SETTINGS;menu.selection=0;menu.visible=1;menu.armed=0;LeaveCriticalSection(&lock);}
__declspec(dllexport) void MenuTestRendererGate(int required){test_require_renderer=required;InterlockedExchange(&vulkan_active,0);}
__declspec(dllexport) void MenuTestWelcome(int older){EnterCriticalSection(&lock);menu_show(&menu);menu.page=PAGE_WELCOME;installed_game_version.known=1;installed_game_version.older_than_01006=older;wcscpy(installed_game_version.label,older?L"01.005.000":L"01.006.000");LeaveCriticalSection(&lock);}
__declspec(dllexport) int MenuTestWindowSize(void){return preferences.window_size;}
__declspec(dllexport) void MenuTestPhotoHelp(int active,int ps,int frozen){EnterCriticalSection(&lock);test_photo_help_override=active;menu.photo_active=active;menu.auto_icons=0;menu.photo_frozen=frozen;menu.photo_hud=1;menu.photo_cage=1;menu.photo_fov=55;menu.visible=0;menu.draining=0;menu.playstation_icons=ps;toast_until=0;LeaveCriticalSection(&lock);}
__declspec(dllexport) int MenuTestVisibleRows(void){return menu_visible_rows(&menu);}
__declspec(dllexport) int MenuTestLobbyStatus(void){EnterCriticalSection(&lock);int state=lobby_view.connected?1:lobby_view.error[0]?-1:0;LeaveCriticalSection(&lock);return state;}
__declspec(dllexport) void MenuTestLobbyHome(void){EnterCriticalSection(&lock);menu.page=PAGE_LOBBY_HOME;menu.selection=0;menu.online_takeover=1;menu.lobby_columns=4;menu.visible=1;menu.armed=1;LeaveCriticalSection(&lock);}
__declspec(dllexport) void MenuTestLobbyCompact(void){EnterCriticalSection(&lock);menu.online_takeover=0;menu.lobby_columns=0;LeaveCriticalSection(&lock);}
__declspec(dllexport) int MenuTestPage(void){EnterCriticalSection(&lock);int page=menu.page;LeaveCriticalSection(&lock);return page;}
__declspec(dllexport) int MenuTestSelection(void){EnterCriticalSection(&lock);int row=menu.selection;LeaveCriticalSection(&lock);return row;}
__declspec(dllexport) int MenuTestSetting(void){EnterCriticalSection(&lock);int id=menu_setting_page(menu.page)&&menu.selection<menu_rows(&menu)?menu_setting_id(menu.page,menu.selection):-1;LeaveCriticalSection(&lock);return id;}
__declspec(dllexport) void MenuTestPhotoHudStyle(int style){EnterCriticalSection(&lock);if(style>=0&&style<=4)menu.photo_hud_style=style;LeaveCriticalSection(&lock);}
__declspec(dllexport) int MenuTestLobbyCount(void){EnterCriticalSection(&lock);int count=menu.lobby_room_count;LeaveCriticalSection(&lock);return count;}
__declspec(dllexport) void MenuTestLobbyAge(unsigned seconds,int connected,wchar_t *out,int count){if(!out||count<=0)return;LobbySnapshot sample={.connected=connected,.updated_at=1000};lobby_age_label(&sample,1000ULL+seconds*1000ULL,out,(size_t)count);}
__declspec(dllexport) int MenuTestLobbyHover(int x,int y){EnterCriticalSection(&lock);int hovered=lobby_hit_logical(x,y);if(hovered>=0)menu.selection=hovered;LeaveCriticalSection(&lock);return hovered;}
__declspec(dllexport) int MenuTestLobbyClick(int x,int y){EnterCriticalSection(&lock);int clicked=lobby_click_logical(x,y);LeaveCriticalSection(&lock);return clicked;}
__declspec(dllexport) void MenuTestLobbyOpenURL(wchar_t *out,int count){if(count<=0||!out)return;EnterCriticalSection(&lock);lstrcpynW(out,test_lobby_url,count);LeaveCriticalSection(&lock);}
__declspec(dllexport) int MenuTestFontSize(void){return preferences.font_size;}
__declspec(dllexport) int MenuTestBoxStyle(void){return preferences.box_style;}
__declspec(dllexport) void MenuTestStatus(const wchar_t *message){status(message);}
__declspec(dllexport) int MenuTestThemeChoice(void){return preferences.theme_choice;}
__declspec(dllexport) uint32_t MenuTestThemeAccent(void){return current_theme.accent;}
__declspec(dllexport) void MenuTestKey(int vk,int down){if(vk>=0&&vk<256)test_keys[vk]=(unsigned char)(down!=0);}
__declspec(dllexport) uint32_t MenuTestBinding(int id,int keyboard){return id>=0&&id<BIND_COUNT?(keyboard?preferences.actions[id].key:preferences.actions[id].pad):0;}
__declspec(dllexport) void MenuTestInvokeBinding(int id){PostThreadMessageW(ui_thread,WM_BINDING_ACTION,id,0);}
__declspec(dllexport) int MenuTestBackendPreferences(void){CareerSnapshot value;career_cheats_snapshot(&value);return value.longevity_requested|((int)value.training_multiplier<<8);}
__declspec(dllexport) int MenuTestAccess(void){EnterCriticalSection(&lock);int value=menu.first_player_only;LeaveCriticalSection(&lock);return value;}
__declspec(dllexport) int MenuTestPlayer(void){EnterCriticalSection(&lock);int value=raw_navigation&&raw_owner>=0?raw_owner+1:menu_device>=0?native_player(&devices[menu_device]):0;LeaveCriticalSection(&lock);return value;}
__declspec(dllexport) void MenuTestRedirected(int value){InterlockedExchange(&test_gamebar_redirected,value!=0);PostThreadMessageW(ui_thread,WM_TIMER,1,0);}
__declspec(dllexport) int MenuTestConflict(void){EnterCriticalSection(&lock);int value=gamebar_conflict;LeaveCriticalSection(&lock);return value;}
__declspec(dllexport) int MenuTestGameBar(void){EnterCriticalSection(&lock);int value=menu.gamebar_shortcut;LeaveCriticalSection(&lock);return value;}
__declspec(dllexport) void MenuTestAxisDevice(int id,int axis,int value){hooked_axis((void*)1,id,axis,value);}
__declspec(dllexport) void MenuTestDisconnect(int id){hooked_disconnect((void*)1,id);}
__declspec(dllexport) void MenuTestRawPad(int slot,int buttons,int connected){if(slot<0||slot>=4)return;test_raw_input=1;raw_states[slot].Gamepad.wButtons=(WORD)buttons;raw_connected[slot]=connected;PostThreadMessageW(ui_thread,WM_TIMER,1,0);}
__declspec(dllexport) void MenuTestGuide(int down){test_guide=down;PostThreadMessageW(ui_thread,WM_TIMER,1,0);}
__declspec(dllexport) int MenuTestOwner(void){return menu_device;}
__declspec(dllexport) void MenuTestToggle(void) {PostThreadMessageW(ui_thread,WM_MENU_TOGGLE,0,0);}
__declspec(dllexport) int MenuTestSnapshot(void) {
    EnterCriticalSection(&lock);
    int result=menu.selection|(menu.playstation_icons<<4)|(menu.visible<<8)|(menu.page<<12)|(menu.capturing<<20);
    LeaveCriticalSection(&lock);return result;
}
__declspec(dllexport) uint32_t MenuTestShortcut(void){EnterCriticalSection(&lock);uint32_t result=menu_shortcut(&menu);LeaveCriticalSection(&lock);return result;}
__declspec(dllexport) void MenuTestScreenshot(void){request_screenshot();}
__declspec(dllexport) void MenuTestScreenshotOverlay(void){request_screenshot_mode(1);}
__declspec(dllexport) int MenuTestPerformanceSaves(void){return test_performance_saves;}
__declspec(dllexport) int MenuTestPerformanceRestarts(void){return test_performance_restarts;}
__declspec(dllexport) int MenuTestScreenshotUI(void){EnterCriticalSection(&lock);int value=menu.screenshot_include_ui;LeaveCriticalSection(&lock);return value;}
__declspec(dllexport) void MenuTestScreenshotPath(wchar_t *out,int size){EnterCriticalSection(&lock);if(size>0)lstrcpynW(out,last_screenshot_path?last_screenshot_path:L"",size);LeaveCriticalSection(&lock);}
__declspec(dllexport) int MenuTestShutdownRemaining(void){EnterCriticalSection(&lock);int seconds=menu.shutdown_countdown?menu.shutdown_seconds:0;LeaveCriticalSection(&lock);return seconds;}
__declspec(dllexport) int MenuTestInputIconMode(void){EnterCriticalSection(&lock);int result=menu_display_icons(&menu)|(menu.auto_icons<<4)|(menu.playstation_icons<<8);LeaveCriticalSection(&lock);return result;}
__declspec(dllexport) void MenuTestSonyIconInput(void){EnterCriticalSection(&lock);if(menu.auto_icons)menu.detected_icons=input_icon_choice(menu.detected_icons,0,0,1,1);LeaveCriticalSection(&lock);}
__declspec(dllexport) int MenuTestGuideEnabled(void){EnterCriticalSection(&lock);int value=menu_guide_enabled(&menu);LeaveCriticalSection(&lock);return value;}
__declspec(dllexport) int MenuTestAutoLaunch(void){EnterCriticalSection(&lock);int value=menu_auto_launch(&menu);LeaveCriticalSection(&lock);return value;}
__declspec(dllexport) int MenuTestScale(void){EnterCriticalSection(&lock);int scale=menu_scale(&menu);LeaveCriticalSection(&lock);return scale;}
#endif
#ifndef QUIT_MENU_TEST
#include "overlay_bootstrap.h"
#endif
BOOL WINAPI DllMain(HINSTANCE dll, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        instance = dll;
        InitializeCriticalSection(&lock);
        DisableThreadLibraryCalls(dll);
#ifndef QUIT_MENU_TEST
#ifndef UFC4_OVERLAY
        overlay_bootstrap(dll);
#endif
        HANDLE h = CreateThread(NULL,0,worker,NULL,0,NULL);
        if (h) CloseHandle(h);
#endif
    }
    return TRUE;
}

#ifdef QUIT_MENU_TEST
__declspec(dllexport) void MenuTestReplayHelp(int page,int paused){EnterCriticalSection(&lock);test_photo_help_override=1;menu.photo_active=1;menu.photo_help_hidden=0;menu.visible=0;menu.draining=0;menu.replay_ready=1;menu.replay_paused=paused;menu.photo_frozen=paused;menu.replay_position_ms=1250;menu.replay_duration_ms=4011;menu.photo_panel_page=page;menu.photo_replay_row=1;toast_until=0;LeaveCriticalSection(&lock);}
__declspec(dllexport) void MenuTestReplayCoverage(int milliseconds){EnterCriticalSection(&lock);menu.replay_coverage_known=milliseconds>0;menu.replay_coverage_ms=milliseconds;LeaveCriticalSection(&lock);}

#endif

#ifdef QUIT_MENU_TEST
__declspec(dllexport) void MenuTestReplayUnavailable(void){EnterCriticalSection(&lock);menu.replay_ready=0;menu.photo_panel_page=3;LeaveCriticalSection(&lock);}
__declspec(dllexport) void MenuTestReplayRange(int extended,int failed){EnterCriticalSection(&lock);menu.replay_extended=extended;menu.replay_range_failed=failed;menu.photo_replay_row=3;LeaveCriticalSection(&lock);}
#endif

#ifdef UFC4_OVERLAY
static int ufc4_menu_visible_cb(void){EnterCriticalSection(&lock);int v=menu.visible||menu.photo_active;LeaveCriticalSection(&lock);return v;}
__declspec(dllexport) void Ufc4MenuExtent(uint32_t vw,uint32_t vh,uint32_t *w,uint32_t *h){ufc4_install_sdl_hooks(ufc4_menu_visible_cb);Ufc6MenuExtent(vw,vh,w,h);}
__declspec(dllexport) BOOL Ufc4RenderMenu(void *dest,uint32_t size){return Ufc6RenderMenu(dest,size);}
__declspec(dllexport) void Ufc4OverlayPosition(uint32_t vw,uint32_t vh,uint32_t *x,uint32_t *y){Ufc6OverlayPosition(vw,vh,x,y);}
__declspec(dllexport) BOOL Ufc4ScreenshotRequest(void){return Ufc6ScreenshotRequest();}
__declspec(dllexport) void Ufc4ScreenshotResult(BOOL saved){Ufc6ScreenshotResult(saved);}
__declspec(dllexport) void Ufc4ScreenshotResultPath(BOOL saved,const wchar_t *path){Ufc6ScreenshotResultPath(saved,path);}
__declspec(dllexport) void Ufc4ScreenshotCapability(BOOL supported){Ufc6ScreenshotCapability(supported);}
#endif
#ifdef QUIT_MENU_TEST
__declspec(dllexport) int MenuTestKoState(void){return ko_status;}
__declspec(dllexport) int MenuTestFightReport(const wchar_t *folder){
    EnterCriticalSection(&lock);
    if(!folder){test_fight_report_override=0;memset(&latest_report,0,sizeof(latest_report));LeaveCriticalSection(&lock);return 0;}
    test_fight_report_override=1;
    FightReportSummary snap={0};
    int ok=fight_report_read_from_folder(folder,&snap);
    latest_report=snap;
    int state=latest_report.upload_state;
    LeaveCriticalSection(&lock);
    return ok?state:-1;
}
#endif
