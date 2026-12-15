/* UFC 3 compatibility adapter for the shared Parsectagon Overlay UI. */
#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "live_cheats.h"
#include "career_cheats.h"
#include "fight_report_export.h"
#include "game_icons.h"
#include "game_version.h"
#include "restart_client.h"
#include "avatar_readback.h"
#include "photo_mode.h"
#include "replay_controls.h"
#include "audio_focus.h"
#include "startup_options.h"
#include "startup_prompts.h"
#include "progression_notice.h"
#include "instant_replay_gate.h"
#include "exact_hooks.h"
#include "performance_settings.h"
#include "photo_effects.h"

static void ufc3_module_dir(wchar_t *dir, DWORD count) {
    HMODULE mod = NULL;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCWSTR)(uintptr_t)&ufc3_module_dir, &mod);
    if (!mod || !GetModuleFileNameW(mod, dir, count)) { *dir = 0; return; }
    wchar_t *slash = wcsrchr(dir, L'\\');
    if (slash) *slash = 0; else *dir = 0;
}

/* --- Live Cheats (stubbed in UFC 3 v1) --- */
void ufc4_set_unlock_enabled(int enabled) { (void)enabled; }
void live_cheats_init(LiveCheats *state, uintptr_t guest_base) { (void)guest_base; if (state) memset(state, 0, sizeof(*state)); }
void live_cheats_tick(LiveCheats *state) {
    if (!state) return;
    state->flags[LIVE_STAMINA].status = LIVE_UNSUPPORTED;
    state->flags[LIVE_HEALTH].status = LIVE_UNSUPPORTED;
}
int live_cheats_toggle(LiveCheats *state, int which) { (void)state; (void)which; return 0; }
int live_cheats_fight_ready(void) { return 0; }
int live_ko_toggle(void) { return 0; }
int live_ko_poll(int allowed) { (void)allowed; return 0; }
void live_cheats_stop(LiveCheats *state) { (void)state; }
void live_cheats_sparring_clock_toggle(void) {}
int live_cheats_sparring_clock_get(void) { return 0; }
void live_cheats_sparring_clock_tick(void) {}

/* --- Career Cheats (unavailable in UFC 3 v1) --- */
void career_cheats_init(uintptr_t base) { (void)base; }
void career_cheats_tick(void) {}
void career_cheats_cancel(void) {}
void career_cheats_snapshot(CareerSnapshot *out) { if (out) memset(out, 0, sizeof(*out)); }
void career_cheats_diagnostics(CareerDiagnostics *out) { if (out) memset(out, 0, sizeof(*out)); }
const char *career_cheats_diagnostic_name(int reason) { (void)reason; return "unavailable_ufc3"; }
int career_cheats_add(int kind, uint32_t amount) { (void)kind; (void)amount; return 0; }
int career_cheats_restore_fitness(void) { return 0; }
int career_cheats_restore_days(void) { return 0; }
int career_cheats_protect_longevity(int enabled) { (void)enabled; return 0; }
int career_cheats_training_multiplier(int value) { (void)value; return 0; }
int career_cheats_move_xp_multiplier(int value) { (void)value; return 0; }
int career_cheats_grade_a(void) { return 0; }
int career_cheats_max_moves(void) { return 0; }
int career_cheats_max_moves_group(int group) { (void)group; return 0; }
int career_cheats_set_stat(int stat_idx, int value) { (void)stat_idx; (void)value; return 0; }
int career_cheats_boost_all_stats(int delta) { (void)delta; return 0; }

/* --- Fight Reports (stubbed in UFC 3 v1) --- */
void ufc4_start_report_watcher(void) {}
int fight_report_match_state(void) { return -1; }
/* Overlay changes are only recorded in UFC 6 reports. */
void fight_mods_merge(FightMods *seen, const FightMods *now) { (void)seen; (void)now; }
int fight_mods_json(const FightMods *mods, char *out, size_t capacity) { (void)mods; if (out && capacity) out[0] = 0; return 0; }
void fight_report_set_overlay_changes(const char *json) { (void)json; }
int fight_report_format(const FightReportRaw *raw, const char *version, const char *engine, const char *id, unsigned long long captured_at, char *json, size_t capacity) {
    (void)raw; (void)version; (void)engine; (void)id; (void)captured_at; (void)json; (void)capacity; return 0;
}
int fight_report_format_result(const FightReportRaw *raw, const char *version, const char *engine, const char *id, unsigned long long captured_at, char *json, size_t capacity) {
    (void)raw; (void)version; (void)engine; (void)id; (void)captured_at; (void)json; (void)capacity; return 0;
}
int fight_report_read_from_folder(const wchar_t *folder, FightReportSummary *out) { (void)folder; if (out) memset(out, 0, sizeof(*out)); return 0; }
int fight_report_read_latest(FightReportSummary *out) { if (out) memset(out, 0, sizeof(*out)); return 0; }
int fight_report_export(const wchar_t *game_version, int new_engine, wchar_t *path, size_t path_count, wchar_t *error, size_t error_count) {
    (void)game_version; (void)new_engine; (void)path; (void)path_count;
    if (error && error_count) lstrcpynW(error, L"Fight report export is not yet supported in UFC 3.", (int)error_count);
    return 0;
}
int fight_report_export_result(const wchar_t *game_version, int new_engine, wchar_t *path, size_t path_count, wchar_t *error, size_t error_count) {
    return fight_report_export(game_version, new_engine, path, path_count, error, error_count);
}

/* --- Photo Mode & Replay (stubbed in UFC 3 v1) --- */
void photo_mode_prepare(void) {}
int photo_mode_start(int fight_ready) { (void)fight_ready; return PHOTO_START_BUILD; }
void photo_mode_command(unsigned command) { (void)command; }
void photo_mode_set_fov(int degrees) { (void)degrees; }
void photo_mode_poll(int focused, int menu_open, const PhotoInput *input) { (void)focused; (void)menu_open; (void)input; }
int photo_mode_blocks_input(void) { return 0; }
int photo_mode_stop_pending(void) { return 0; }
void photo_mode_snapshot(PhotoSnapshot *out) { if (out) memset(out, 0, sizeof(*out)); }
void photo_mode_fpv_set(int target) { (void)target; }
int photo_mode_fpv_get(void) { return 0; }
void photo_mode_fpv_adjust(float pitch_deg, float height_offset_m, float fwd_offset_m, int fov_deg, float grapple_dist_m) {
    (void)pitch_deg; (void)height_offset_m; (void)fwd_offset_m; (void)fov_deg; (void)grapple_dist_m;
}
void photo_mode_fpv_get_tune(float *pitch_deg, float *height_offset_m, float *fwd_offset_m, int *fov_deg, float *grapple_dist_m) {
    if (pitch_deg) *pitch_deg = 0.0f;
    if (height_offset_m) *height_offset_m = 0.0f;
    if (fwd_offset_m) *fwd_offset_m = 0.0f;
    if (fov_deg) *fov_deg = 70;
    if (grapple_dist_m) *grapple_dist_m = 0.0f;
}
int photo_mode_fpv_diag(void) { return 0; }
int photo_mode_fpv_active(void) { return 0; }
int photo_mode_fpv_switch_fighter(void) { return 0; }
int photo_mode_fpv_eye_locked(void) { return 0; }
void photo_mode_fpv_get_extras(int *hide_head, int *auto_trigger) { if (hide_head) *hide_head = 1; if (auto_trigger) *auto_trigger = 0; }
void photo_mode_fpv_set_extras(int hide_head, int auto_trigger) { (void)hide_head; (void)auto_trigger; }
int photo_mode_fpv_get_feel(void) { return 0; }
void photo_mode_fpv_set_feel(int feel) { (void)feel; }
int photo_mode_fpv_get_cage(void) { return 1; }
void photo_mode_fpv_set_cage(int show_cage) { (void)show_cage; }
void photo_mode_fpv_tick_auto(int fight_ready, int replay_active, int match_state) { (void)fight_ready; (void)replay_active; (void)match_state; }
void photo_mode_set_assist_timing(int mode, int speed_percent, int duration_percent) { (void)mode; (void)speed_percent; (void)duration_percent; }
void photo_mode_set_live_hide_hud(int hide, int fight_ready) { (void)hide; (void)fight_ready; }
void photo_mode_set_fight_speed(int preset, int fight_ready) { (void)preset; (void)fight_ready; }
void photo_mode_set_broadcast_fov(int preset, int fight_ready) { (void)preset; (void)fight_ready; }

int replay_prepare(void) { return 0; }
int ufc4_replay_enter(void) { return 0; }
void ufc4_replay_exit(void) {}
void replay_offer_decisions(int enabled) { (void)enabled; }
unsigned replay_decision_events(void) { return 0; }
void replay_poll(int focused, int photo_active) { (void)focused; (void)photo_active; }
void replay_snapshot(ReplaySnapshot *out) { if (out) memset(out, 0, sizeof(*out)); }
void replay_request_coverage(void) {}
int replay_toggle_pause(void) { return 0; }
int replay_toggle_range(void) { return 0; }
int replay_set_speed(int index) { (void)index; return 0; }
int replay_step(int direction) { (void)direction; return 0; }
int replay_step_ms(int direction, int milliseconds) { (void)direction; (void)milliseconds; return 0; }

/* --- Game Icons, Restart & Startup (UFC 3 native helpers) --- */
static int u3_icon_style = 1;
void game_icons_init(HMODULE module) { (void)module; game_icons_check(); }
void game_icons_check(void) {
    wchar_t dir[MAX_PATH], ini[MAX_PATH];
    ufc3_module_dir(dir, MAX_PATH);
    swprintf(ini, MAX_PATH, L"%ls\\ufc3-quit-menu.ini", dir);
    u3_icon_style = (int)GetPrivateProfileIntW(L"Appearance", L"GameButtonStyle", 1, ini);
    if (u3_icon_style < 0 || u3_icon_style > 2) u3_icon_style = 1;
}
int game_icons_status(wchar_t *message, size_t count) {
    if (message && count) lstrcpynW(message, L"Applies Xbox, PlayStation, or Keyboard prompts on restart.", (int)count);
    return u3_icon_style == 0 ? GAME_ICONS_XBOX : u3_icon_style == 2 ? GAME_ICONS_KEYBOARD : GAME_ICONS_PS;
}
static BOOL u3_launch_restart(HWND game, int icon_style) {
    wchar_t dir[MAX_PATH], helper[MAX_PATH], ev[110], cmd[500];
    ufc3_module_dir(dir, MAX_PATH);
    if (!game || !*dir) return FALSE;
    swprintf(helper, MAX_PATH, L"%ls\\ufc3_actions_restart.exe", dir);
    wsprintfW(ev, L"Local\\UFC3ActionsRestart_%lu_%lu", GetCurrentProcessId(), GetTickCount());
    HANDLE ready = CreateEventW(NULL, TRUE, FALSE, ev);
    if (!ready) return FALSE;
    if (icon_style < 0) wsprintfW(cmd, L"\"%ls\" %lu \"%ls\"", helper, GetCurrentProcessId(), ev);
    else wsprintfW(cmd, L"\"%ls\" %lu \"%ls\" %ls", helper, GetCurrentProcessId(), ev, icon_style == 2 ? L"keyboard" : icon_style == 0 ? L"xbox" : L"ps");
    STARTUPINFOW si = { .cb = sizeof(si) };
    PROCESS_INFORMATION pi = { 0 };
    BOOL ok = CreateProcessW(helper, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    if (ok) { CloseHandle(pi.hThread); ok = WaitForSingleObject(ready, 5000) == WAIT_OBJECT_0; CloseHandle(pi.hProcess); }
    CloseHandle(ready);
    if (ok) PostMessageW(game, WM_CLOSE, 0, 0);
    return ok;
}
BOOL game_icons_apply(HWND game, int style) { return u3_launch_restart(game, style); }
BOOL game_icons_edit_bindings(HWND game) { (void)game; return FALSE; }
BOOL menu_restart_game(HWND game, HMODULE module) { (void)module; return u3_launch_restart(game, -1); }
BOOL menu_shutdown_pc(HWND game, HMODULE module) { (void)game; (void)module; return FALSE; }
BOOL menu_reboot_pc(HWND game, HMODULE module, BOOL auto_launch) { (void)game; (void)module; (void)auto_launch; return FALSE; }
void startup_assets_check(void) {}
int ufc4_sync_skip_movies(int change) {
    wchar_t path[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", path, MAX_PATH);
    if (!n || n >= MAX_PATH - 34) return -1;
    lstrcatW(path, L"\\UFC3Native\\sacredfire.ini");
    HANDLE file = CreateFileW(path, change >= 0 ? GENERIC_READ | GENERIC_WRITE : GENERIC_READ,
                              FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return -1;
    char data[16384];
    DWORD size = 0; int value = -1; DWORD at = 0; int found = 0;
    if (ReadFile(file, data, sizeof(data), &size, NULL) && size < sizeof(data)) {
        const char key[] = "skip_movies=";
        for (DWORD i = 0; i + sizeof(key) <= size; i++) {
            if ((i == 0 || data[i - 1] == '\n') && !memcmp(data + i, key, sizeof(key) - 1) &&
                (data[i + sizeof(key) - 1] == '0' || data[i + sizeof(key) - 1] == '1') &&
                (i + sizeof(key) == size || data[i + sizeof(key)] == '\r' || data[i + sizeof(key)] == '\n')) {
                at = i + sizeof(key) - 1; value = data[at] - '0'; found++;
            }
        }
        if (found != 1) value = -1;
        if (value >= 0 && change >= 0 && value != change) {
            DWORD done = 0; char digit = (char)('0' + (change ? 1 : 0));
            if (SetFilePointer(file, (LONG)at, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER ||
                !WriteFile(file, &digit, 1, &done, NULL) || done != 1 || !FlushFileBuffers(file)) value = -1;
            else value = change ? 1 : 0;
        }
    }
    CloseHandle(file);
    return value;
}
int startup_assets_status(wchar_t *message, size_t count) {
    if (message && count) lstrcpynW(message, L"Not needed in UFC 3 (use Skip intros in Settings).", (int)count);
    return 0;
}
BOOL startup_assets_apply(HWND game, int enabled) { (void)game; (void)enabled; return FALSE; }

GameVersion game_version_detect(void) { return (GameVersion){1, 0, L"1.14"}; }
int game_version_parse_json(const char *json, size_t length, GameVersion *out) { (void)json; (void)length; if (out) *out = game_version_detect(); return 1; }
int avatar_readback_mode(const wchar_t *engine_dir) {
    if (!engine_dir || !*engine_dir) return AVATAR_READBACK_OFF;
    wchar_t ini[MAX_PATH];
    swprintf(ini, MAX_PATH, L"%ls\\ufc3-quit-menu.ini", engine_dir);
    int mode = GetPrivateProfileIntW(L"Menu", L"AvatarReadback", AVATAR_READBACK_OFF, ini);
    return (mode >= AVATAR_READBACK_OFF && mode <= AVATAR_READBACK_ALWAYS) ? mode : AVATAR_READBACK_OFF;
}
BOOL avatar_readback_set(const wchar_t *engine_dir, int mode, wchar_t *error, size_t count) {
    if (!engine_dir || !*engine_dir || mode < AVATAR_READBACK_OFF || mode > AVATAR_READBACK_ALWAYS) {
        if (error && count) lstrcpynW(error, L"Invalid avatar readback setting.", (int)count);
        return FALSE;
    }
    wchar_t ini[MAX_PATH], value[8];
    swprintf(ini, MAX_PATH, L"%ls\\ufc3-quit-menu.ini", engine_dir);
    swprintf(value, 8, L"%d", mode);
    if (!WritePrivateProfileStringW(L"Menu", L"AvatarReadback", value, ini)) {
        if (error && count) lstrcpynW(error, L"Could not save avatar readback setting.", (int)count);
        return FALSE;
    }
    if (error && count) lstrcpynW(error, L"Avatar readback setting saved for the next launch.", (int)count);
    return TRUE;
}
int audio_focus_prepare(void) { return 0; }
void audio_focus_poll(int enabled, int focused) { (void)enabled; (void)focused; }
int startup_options_tick(StartupOptions *options, uintptr_t guest, int short_movie, int skip_splashes) { (void)options; (void)guest; (void)short_movie; (void)skip_splashes; return 0; }
int startup_prompt_can_confirm(int id, const StartupPromptContext *context) { (void)id; (void)context; return 0; }
int startup_prompt_identify(const unsigned char *pixels, uint32_t width, uint32_t height) { (void)pixels; (void)width; (void)height; return 0; }
int progression_notice_prime_engine(void) { return 0; }
int progression_notice_prepare(void) { return 0; }
void progression_notice_set(int enabled) { (void)enabled; }
int progression_notice_state(void) { return 0; }
const char *progression_notice_error(void) { return ""; }
void progression_notice_counts(unsigned long *calls, unsigned long *suppressed, unsigned long *unmatched) {
    if (calls) *calls = 0; if (suppressed) *suppressed = 0; if (unmatched) *unmatched = 0;
}
int instant_replay_gate_tick(InstantReplayGate *gate, uintptr_t guest_base, int enabled) { (void)gate; (void)guest_base; (void)enabled; return 0; }
int performance_load(const wchar_t *engine_dir, PerformanceSettings *out) { (void)engine_dir; if (out) memset(out, 0, sizeof(*out)); return 0; }
int performance_save(const wchar_t *bin, const PerformanceSettings *expected, const PerformanceSettings *desired) { (void)bin; (void)expected; (void)desired; return 0; }
int apply_parsec_preset(int preset_id) { (void)preset_id; return 0; }
void version_proxy_initialize(HMODULE module) { (void)module; }

/* --- UFC 3 SDL3 IAT Input Blocker --- */
typedef int (*SdlPollEventFn)(void *);
typedef int (*SdlGamepadButtonFn)(void *, int);
typedef short (*SdlGamepadAxisFn)(void *, int);
typedef const unsigned char *(*SdlKeyboardStateFn)(int *);
static SdlPollEventFn real_poll_event;
static SdlGamepadButtonFn real_gamepad_button;
static SdlGamepadAxisFn real_gamepad_axis;
static SdlKeyboardStateFn real_keyboard_state;
static int (*u3_menu_open_fn)(void);
static volatile LONG u3_sdl_hooked;

static int hook_poll_event(void *event) {
    if (!u3_menu_open_fn || !u3_menu_open_fn() || !event) return real_poll_event(event);
    while (real_poll_event(event)) {
        uint32_t type = *(uint32_t *)event;
        if (type == 0x100 || (type >= 0x200 && type < 0x300)) return 1;
    }
    return 0;
}
static int hook_gamepad_button(void *pad, int button) {
    return (u3_menu_open_fn && u3_menu_open_fn()) ? 0 : (real_gamepad_button ? real_gamepad_button(pad, button) : 0);
}
static short hook_gamepad_axis(void *pad, int axis) {
    return (u3_menu_open_fn && u3_menu_open_fn()) ? 0 : (real_gamepad_axis ? real_gamepad_axis(pad, axis) : 0);
}
static const unsigned char *hook_keyboard_state(int *numkeys) {
    static unsigned char blocked[512];
    const unsigned char *keys = real_keyboard_state ? real_keyboard_state(numkeys) : NULL;
    if (!u3_menu_open_fn || !u3_menu_open_fn()) return keys;
    return blocked;
}
void ufc4_install_sdl_hooks(int (*is_open)(void)) {
    u3_menu_open_fn = is_open;
    if (InterlockedCompareExchange(&u3_sdl_hooked, 1, 0) != 0) return;
    HMODULE exe = GetModuleHandleW(NULL);
    if (!exe) return;
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)exe;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)((unsigned char *)exe + dos->e_lfanew);
    DWORD rva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    if (!rva) return;
    for (IMAGE_IMPORT_DESCRIPTOR *imp = (IMAGE_IMPORT_DESCRIPTOR *)((unsigned char *)exe + rva); imp->Name; ++imp) {
        const char *dll = (const char *)((unsigned char *)exe + imp->Name);
        if (_stricmp(dll, "SDL3.dll")) continue;
        IMAGE_THUNK_DATA *names = (IMAGE_THUNK_DATA *)((unsigned char *)exe + (imp->OriginalFirstThunk ? imp->OriginalFirstThunk : imp->FirstThunk));
        IMAGE_THUNK_DATA *slots = (IMAGE_THUNK_DATA *)((unsigned char *)exe + imp->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++slots) {
            if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal)) continue;
            const char *name = (const char *)((IMAGE_IMPORT_BY_NAME *)((unsigned char *)exe + names->u1.AddressOfData))->Name;
            void *hook = NULL; void **save = NULL;
            if (!strcmp(name, "SDL_PollEvent")) { hook = (void *)hook_poll_event; save = (void **)&real_poll_event; }
            else if (!strcmp(name, "SDL_GetGamepadButton")) { hook = (void *)hook_gamepad_button; save = (void **)&real_gamepad_button; }
            else if (!strcmp(name, "SDL_GetGamepadAxis")) { hook = (void *)hook_gamepad_axis; save = (void **)&real_gamepad_axis; }
            else if (!strcmp(name, "SDL_GetKeyboardState")) { hook = (void *)hook_keyboard_state; save = (void **)&real_keyboard_state; }
            if (hook && !*save) {
                DWORD old = 0;
                if (VirtualProtect(&slots->u1.Function, sizeof(slots->u1.Function), PAGE_READWRITE, &old)) {
                    *save = (void *)(uintptr_t)slots->u1.Function;
                    slots->u1.Function = (ULONG_PTR)hook;
                    VirtualProtect(&slots->u1.Function, sizeof(slots->u1.Function), old, &old);
                }
            }
        }
    }
}
