#ifndef UFC6_OVERLAY_PREFERENCES_H
#define UFC6_OVERLAY_PREFERENCES_H
#include <windows.h>
#include <stdint.h>
enum { BIND_OPEN,BIND_SCREENSHOT,BIND_CHEATS,BIND_SETTINGS,BIND_BACKUP,BIND_RESTART,BIND_QUIT,BIND_REBOOT,BIND_SHUTDOWN,BIND_PHOTO,BIND_SEARCH,BIND_FIGHT_SPEED,BIND_CAMERA,BIND_HIDE_HUD,BIND_PHOTO_PAGE,BIND_HUD_STYLE,BIND_HUD_GLASS,BIND_FPV_FEEL,BIND_FPV_HEAD,BIND_FPV_SWITCH,BIND_COUNT };
/* Actions that never apply at the same time may share a shortcut. */
enum { BIND_IN_FIGHT=1,BIND_IN_PHOTO=2,BIND_EVERYWHERE=3 };
enum { KEY_CTRL=0x100,KEY_ALT=0x200,KEY_SHIFT=0x400 };
enum { LAYOUT_CLASSIC, LAYOUT_TOPBAR, LAYOUT_ISLAND, LAYOUT_SIDEBLADE, LAYOUT_BOTTOMDOCK, LAYOUT_BENTO, LAYOUT_BROADCAST, LAYOUT_OCTAGON, LAYOUT_APEX_DROP, LAYOUT_CORNER_FLYOUT, LAYOUT_TOP_BENTO, LAYOUT_DYNAMIC_PILL, LAYOUT_COUNT };
enum { BACKDROP_GLASS, BACKDROP_OPAQUE, BACKDROP_COUNT };
enum { PRESET_CUSTOM, PRESET_APEX, PRESET_PILL, PRESET_OCTAGON, PRESET_GLASS, PRESET_CLASSIC, PRESET_SIDEBLADE, PRESET_BOTTOMDOCK, PRESET_BENTO, PRESET_BROADCAST, PRESET_OCTAGON_HUB, PRESET_APEX_DROP, PRESET_CORNER_FLYOUT, PRESET_TOP_BENTO, PRESET_DYNAMIC_PILL, PRESET_COUNT };
typedef struct {uint32_t key,pad;} ActionBinding;
typedef struct {ActionBinding actions[BIND_COUNT];int theme_choice,font_size,box_style,window_size,layout_style,backdrop_style,master_preset,scrim_mode,scrim_opacity,scrim_preset;} OverlayPreferences;
typedef struct {uint64_t since;int latched;} BindingLatch;
typedef struct {COLORREF background,surface,border,text,muted,accent,focus,focus_border;wchar_t name[32];} OverlayTheme;
extern const wchar_t *binding_names[BIND_COUNT];
extern const wchar_t *theme_choices[8];
extern const wchar_t *master_preset_names[PRESET_COUNT];
extern const wchar_t *layout_style_names[LAYOUT_COUNT];
int binding_set(OverlayPreferences *p,int action,int keyboard,uint32_t value);
int binding_key_valid(uint32_t key);
int binding_scope(int action);
int binding_poll_pad(BindingLatch *l,uint32_t chord,uint32_t buttons,uint64_t now,int enabled);
int binding_poll_key(BindingLatch *l,uint32_t key,const unsigned char down[256],int enabled);
int binding_poll_photo_key(BindingLatch *l,uint32_t key,const unsigned char down[256],int pressed,int enabled,int photo_active);
void binding_key_label(uint32_t key,wchar_t *out,size_t count);
/* Compact form for hints, for example Shift+F4. Empty when unassigned. */
void binding_key_hint(uint32_t key,wchar_t *out,size_t count);
void preferences_seed_appearance(const wchar_t *ini);
void preferences_load(OverlayPreferences *p,const wchar_t *ini,uint32_t open_pad);
int preferences_save(const OverlayPreferences *p,const wchar_t *ini);
void theme_load(OverlayTheme *out,const wchar_t *cfg,int choice);
void theme_create_default(const wchar_t *cfg);
#endif
