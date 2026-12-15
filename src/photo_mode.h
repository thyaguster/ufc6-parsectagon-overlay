#ifndef UFC6_PHOTO_MODE_H
#define UFC6_PHOTO_MODE_H
#include <stdint.h>
enum { PHOTO_START_NO_FIGHT=0,PHOTO_START_OK=1,PHOTO_START_BUILD=-1,PHOTO_START_HOOKS=-2 };
enum { PHOTO_FREEZE=1,PHOTO_RESET=2,PHOTO_STOP=4,PHOTO_HUD=8,PHOTO_CAGE=16,PHOTO_FOV=32 };
typedef struct {float right,up,forward,yaw,pitch,zoom;int fast;float speed;} PhotoInput;
typedef struct {int state,frozen,fov,hud_hidden,cage_visible,cage_available,cage_count,cage_writes,cage_restores;} PhotoSnapshot;
/* UI thread publishes input; native mutations run on the camera update thread. */
void photo_mode_prepare(void);
int photo_mode_start(int fight_ready);
void photo_mode_command(unsigned command);
void photo_mode_set_fov(int degrees);
void photo_mode_poll(int focused,int menu_open,const PhotoInput *input);
int photo_mode_blocks_input(void);
int photo_mode_stop_pending(void);
void photo_mode_snapshot(PhotoSnapshot *out);
void photo_mode_fpv_set(int target);
int photo_mode_fpv_get(void);
/* Swap Fighter 1 and Fighter 2. Returns the new fighter, or 0 when neither is followed. */
int photo_mode_fpv_switch_fighter(void);
void photo_mode_fpv_adjust(float pitch_deg,float height_offset_m,float fwd_offset_m,int fov_deg,float grapple_dist_m);
void photo_mode_fpv_get_tune(float *pitch_deg,float *height_offset_m,float *fwd_offset_m,int *fov_deg,float *grapple_dist_m);
void photo_mode_fpv_set_extras(int hide_head,int auto_trigger);
void photo_mode_fpv_get_extras(int *hide_head,int *auto_trigger);
void photo_mode_fpv_tick_auto(int fight_ready,int replay_active,int match_state);
int photo_mode_fpv_diag(void);
int photo_mode_fpv_active(void);
int photo_mode_fpv_eye_locked(void);
void photo_mode_fpv_set_feel(int feel);
int photo_mode_fpv_get_feel(void);
void photo_mode_fpv_set_cage(int show_cage);
int photo_mode_fpv_get_cage(void);
void photo_mode_set_no_slowmo_assists(int mode);
void photo_mode_set_assist_timing(int mode,int speed_percent,int duration_percent);
void photo_mode_set_live_hide_hud(int hide, int fight_ready);
void photo_mode_set_fight_speed(int preset, int fight_ready);
void photo_mode_set_broadcast_fov(int preset, int fight_ready);
#endif
