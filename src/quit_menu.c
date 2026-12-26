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
#include "community_links.h"
#include <shellapi.h>
#include <objbase.h>
#include "exact_hooks.h"
#include "kyty_fork.h"
#include "menu_state.h"
#include "keyboard_navigation.h"
#include "southpaw_input.h"
#include "southpaw_avatar.h"
#include "input_icons.h"
#include "input_icon_policy.h"
#include "lobby_bridge.h"
#include "fight_report_export.h"
#include "log_file.h"
#ifdef UFC4_OVERLAY
#define DEBUG_LOG_SETTINGS L"ufc4-quit-menu.ini"
#define DEBUG_LOG_FILE L"ufc4-overlay-debug.log"
#endif
#include "debug_log.h"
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
#include "engine_report.h"
#else
int engine_fingerprint(void){return 0;}
static EngineKytyLayout engine_kyty_layout(void){EngineKytyLayout none={0};return none;}
static EngineKytyLayout engine_pro_layout(void){EngineKytyLayout none={0};return none;}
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
/* Counts worker timer ticks so tests can wait for the worker instead of guessing a delay. */
static volatile LONG test_worker_ticks;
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

static void log_line(const char *line) {log_file_append(log_path,line);debug_log_write("overlay",line);}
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
    if(!engine_base||engine_profile<1||engine_profile>4)return;
    HANDLE self=GetCurrentProcess();void *manager=NULL;int primary=-1;
    /* Profiles 3 and 4 find their player objects by searching; 0 means the search failed. */
    EngineKytyLayout found={0};
    if(engine_profile>=3){found=engine_profile==4?engine_kyty_layout():engine_pro_layout();if(!found.first)return;}
    uintptr_t controller_rva=engine_profile>=3?found.first:CONTROLLER_RVA;
    if(!ReadProcessMemory(self,(void*)(engine_base+controller_rva),&manager,sizeof(manager),NULL)||!manager)return;
    if(!ReadProcessMemory(self,(BYTE*)manager+(engine_profile>=3?0x30:0x28),&primary,sizeof(primary),NULL))return;
    native_manager=manager;native_primary_id=primary;
    if(engine_parsec){int state[2];if(ReadProcessMemory(self,(void*)(engine_base+0x3c04008),state,sizeof(state),NULL)&&state[1])native_secondary_id=state[0];}
    if(engine_profile>=3){
        void *second=NULL;int id=-1;
        if(ReadProcessMemory(self,(void*)(engine_base+found.second),&second,sizeof(second),NULL)&&second&&
           ReadProcessMemory(self,(void*)(engine_base+found.second_id),&id,sizeof(id),NULL)){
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
    /* Not gated on live_cheats_fight_ready(): the main menu keeps fighters loaded behind it, so that reports a
       fight there and the Online tab was never seen. The probe no longer stalls the GPU, so fights do not need it. */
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
#if !defined(QUIT_MENU_TEST) && !defined(UFC4_OVERLAY)
#include "engine_ping.h"
#endif
#include "debug_details.h"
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
#include "menu_lobby_draw.h"
#include "menu_layouts_draw.h"
#include "menu_pages_draw.h"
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
#include "overlay_presentation.h"
#include "overlay_raster.h"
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
    uint32_t width,height;compute_extent((uint32_t)(r.right-r.left),(uint32_t)(r.bottom-r.top),&width,&height);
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
#include "menu_shortcuts.h"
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
    if(!test_mode){if(engine_profile==3||engine_profile==4||southpaw_input_is_host())audio_session_mute_poll(mute_background,active&&!IsIconic(game_window));else audio_focus_poll(mute_background,active&&!IsIconic(game_window));}
    int controller_active=active&&!input_redirected();
    if(GetTickCount64()>=next_gamebar_read){refresh_gamebar();next_gamebar_read=GetTickCount64()+1000;}
    /* Tests ignore the real keyboard: someone typing on the PC must not drive the menu. */
    int f10 = !test_mode && (GetAsyncKeyState(VK_F10) & 0x8000) != 0;
    uint32_t keyboard_held=0;
    const int navigation_keys[]={VK_UP,VK_DOWN,VK_LEFT,VK_RIGHT,VK_RETURN,VK_ESCAPE,VK_BACK,VK_PRIOR,VK_NEXT};
    const uint32_t navigation_buttons[]={PAD_UP,PAD_DOWN,PAD_LEFT,PAD_RIGHT,PAD_A,PAD_B,PAD_B,PAD_LT,PAD_RT};
    if(!test_mode){
        for(unsigned i=0;i<sizeof(navigation_keys)/sizeof(navigation_keys[0]);++i)
            if((GetAsyncKeyState(navigation_keys[i])&0x8000)&&!(navigation_keys[i]==VK_BACK&&menu.page==PAGE_FAVORITE_SEARCH))keyboard_held|=navigation_buttons[i];
        if(GetAsyncKeyState(VK_TAB)&0x8000)keyboard_held|=(GetAsyncKeyState(VK_SHIFT)&0x8000)?PAD_LB:PAD_RB;
    }
    int tab_key_down=!test_mode&&((GetAsyncKeyState('Q')|GetAsyncKeyState('E'))&0x8000)!=0;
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
    /* The warnings come before the title screen and never come back: stop at the title screen. Five samples a
       second still answers a popup well within its own animation. */
    if(menu.startup_popups&&!menu.visible&&!menu.draining&&!startup_probe_press_until&&(startup_probe_seen&3)!=3&&!(startup_probe_seen&4)&&
       now<startup_probe_deadline&&now>=startup_probe_next&&foreground()&&!IsIconic(game_window)){
        ready=TRUE;startup_probe_next=now+200;
    }
    LeaveCriticalSection(&lock);return ready;
}
__declspec(dllexport) void Ufc6StartupProbeFrame(const void *pixels,uint32_t width,uint32_t height){
#ifdef QUIT_MENU_TEST
    /* The Vulkan layer copies only the pixels the recognizer reads, so sample inside its text block (960x540 grid). */
    if(test_mode){++test_startup_frames;if(test_startup_probe&&pixels&&width&&height){const unsigned char *p=pixels,*first=NULL;int dirty=0;static const int xs[]={160,480,799},ys[]={325,370,414};
        for(int j=0;j<3;++j)for(int i=0;i<3;++i){size_t x=((uint64_t)xs[i]*width+width/2)/960,y=((uint64_t)ys[j]*height+height/2)/540;if(x>=width||y>=height)continue;const unsigned char *v=p+(y*width+x)*4;if(!first)first=v;else if(memcmp(v,first,3))dirty=1;}
        test_startup_dirty+=dirty;}return;}
#endif
    int id=startup_prompt_identify(pixels,width,height);if(!id)return;
    EnterCriticalSection(&lock);uint64_t now=GetTickCount64();int held=0;
    /* After a warning the title screen is left to the player (startup_prompt_can_confirm), so reaching it ends the search. */
    if(id==3&&(startup_probe_seen&3)){startup_probe_seen|=4;LeaveCriticalSection(&lock);return;}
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
    EngineKytyLayout pro=profile==3?engine_pro_layout():(EngineKytyLayout){0};
    if(profile==3&&pro.button){
        static const unsigned char nb[]={0x55,0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x48,0x81,0xec,0xc8,0,0,0};
        static const unsigned char na[]={0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xec,0xc8,0,0,0};
        static const unsigned char nd[]={0x55,0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x20,0x48,0x8d,0x6c,0x24,0x20};
        ExactHook hooks[]={
            {base+pro.button,hooked_button,(void**)&original_button,nb,sizeof(nb)},
            {base+pro.axis,hooked_axis,(void**)&original_axis,na,sizeof(na)},
            {base+pro.disconnect,hooked_disconnect,(void**)&original_disconnect,nd,sizeof(nd)}
        };
        const char *error;
        if(!install_exact_hooks(hooks,3,&error)){log_line(error);return 0;}
        log_line(pro.first?"Controller hooks installed for verified PORTHEON new engine.":"Controller hooks installed for verified PORTHEON new engine; player slots unknown.");return 1;
    }
    if(profile==4){
        static const unsigned char kb[]={0x55,0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x48,0x81,0xec,0xd8,0,0,0,0x48,0x8d,0xac,0x24,0x80,0,0,0};
        static const unsigned char ka[]={0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xec,0xd8,0,0,0,0x48,0x8d,0xac,0x24,0x80,0,0,0};
        EngineKytyLayout layout=engine_kyty_layout();
        ExactHook hooks[]={
            {base+layout.button,hooked_button,(void**)&original_button,kb,sizeof(kb)},
            {base+layout.axis,hooked_axis,(void**)&original_axis,ka,sizeof(ka)},
            {base+layout.disconnect,hooked_disconnect,(void**)&original_disconnect,disconnect_bytes,sizeof(disconnect_bytes)}
        };
        const char *error;
        if(!install_exact_hooks(hooks,3,&error)){log_line(error);return 0;}
        log_line(layout.first?"Controller hooks installed for KytyPS5-UFC6.":"Controller hooks installed for KytyPS5-UFC6; player slots unknown.");return 1;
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
    /* A registry entry loads the layer into every Vulkan program and outlives the game folder.
     * KytyPS5-UFC6 does not need one: the startup bridge already loads the layer in this process. */
    if(!kyty_fork_host()){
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
    if(!test_mode&&debug_log_start(instance))debug_session();
    log_line("Overlay build " UFC6_OVERLAY_VERSION ".");
    if(!test_mode)renderer_startup_status();
    if (!test_mode) progression_notice_prime_engine();
    int engine_known=test_mode||install_hooks();
    if(!test_mode&&!southpaw_input_is_host())debug_engine_start(engine_known);
    if (!engine_known) {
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
    for(unsigned tries=0;!game_window;++tries){
        EnumWindows(find_window, 0);if(game_window)break;
        if(!test_mode&&tries==600)log_line("Still waiting for the game window. This is normal in a launcher.");
        if(tries==50||(tries&&tries%600==0&&tries<=6000))debug_windows();
        Sleep(100);
    }
    if(!test_mode){
        debug_window("Game window",game_window);debug_modules();
        if(southpaw_input_is_host())southpaw_input_describe(debug_southpaw_line);
        int input=southpaw_input_install();
        if(southpaw_input_is_host())debug_engine_start(input>0);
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
#ifdef QUIT_MENU_TEST
            InterlockedIncrement(&test_worker_ticks);
#endif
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
            debug_state();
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
                if(msg.wParam==MENU_OPEN_DISCORD)community_open_discord();
                else ShellExecuteW(NULL,L"open",msg.wParam==MENU_OPEN_PARSECTAGON?L"https://parsectagon.cc":L"https://github.com/thyaguster/ufc6-parsectagon-overlay",NULL,NULL,SW_SHOWNORMAL);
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
#include "menu_test_exports.h"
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
        if(kyty_fork_overlay_off()){
            if(debug_log_start(dll))debug_log_write("overlay","Overlay is off: Online mode (Parsectagon) is turned off in UFC6-Launcher.");
            return TRUE;
        }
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
