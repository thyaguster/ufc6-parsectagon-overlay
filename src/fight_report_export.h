#ifndef UFC6_FIGHT_REPORT_EXPORT_H
#define UFC6_FIGHT_REPORT_EXPORT_H
#include <stddef.h>
#include <stdint.h>
#include <wchar.h>

enum {
    REPORT_STATE, REPORT_RESULT_TYPE, REPORT_ROUND, REPORT_ROUND_LENGTH,
    REPORT_ONLINE_RESULT, REPORT_ONLINE_RESULT_TYPE, REPORT_MATCH_TIME,
    REPORT_KNOCKDOWNS, REPORT_SIG_ATTEMPTED, REPORT_SIG_LANDED,
    REPORT_TOTAL_ATTEMPTED, REPORT_TOTAL_LANDED, REPORT_TD_ATTEMPTED,
    REPORT_TD_LANDED, REPORT_STUNS, REPORT_CONTROL, REPORT_FIELD_COUNT
};
typedef struct { uint32_t value[REPORT_FIELD_COUNT][2]; } FightReportRaw;

/* Returns -1 when the engine bindings are unavailable, otherwise the game's
   match state. This is a cheap read used to arm one automatic capture/fight. */
int fight_report_match_state(void);

/* Wait before automatic attempt failures+1; 0 means stop until the next fight. */
#define AUTO_REPORT_STOPPED (~0ULL)
static inline unsigned fight_report_retry_delay(int failures){
    /* Statistics appear only after the player opens them, so keep trying for about 25 minutes. */
    static const unsigned delays[]={15000,30000,60000,120000,300000,300000,300000,300000};
    return failures>=1&&failures<=8?delays[failures-1]:0;
}

/* What the overlay changed during one fight. Values stick once they were active. */
typedef struct {
    int stamina,no_damage,next_hit_ko_armed,no_doctor,remove_gloves;
    int speed_percent,ruleset,ai_style,ref_stoppage,assist_speed_percent,assist_duration_percent;
} FightMods; /* assist_speed_percent is 0 while the game's own slowdown is used. */
#define FIGHT_MODS_NONE {.speed_percent=100,.assist_duration_percent=100}
void fight_mods_merge(FightMods *seen,const FightMods *now);
int fight_mods_json(const FightMods *mods,char *out,size_t capacity);
/* JSON object added to later reports as "overlayChanges"; NULL or "" omits it. */
void fight_report_set_overlay_changes(const char *json);

int fight_report_format(const FightReportRaw *raw,const char *version,const char *engine,
                        const char *id,unsigned long long captured_at,
                        char *json,size_t capacity);
int fight_report_format_result(const FightReportRaw *raw,const char *version,const char *engine,
                               const char *id,unsigned long long captured_at,
                               char *json,size_t capacity);
enum {
    REPORT_UPLOAD_NONE, REPORT_UPLOAD_SAVED_LOCAL, REPORT_UPLOAD_WAITING,
    REPORT_UPLOAD_SUBMITTED, REPORT_UPLOAD_NEEDS_REVIEW
};
typedef struct {
    int available, has_stats, round, clock_seconds, upload_state;
    int red_kd, blue_kd, red_sig_l, red_sig_a, blue_sig_l, blue_sig_a;
    int red_tot_l, red_tot_a, blue_tot_l, blue_tot_a;
    int red_td_l, red_td_a, blue_td_l, blue_td_a;
    int red_stuns, blue_stuns, red_ctrl, blue_ctrl;
    wchar_t file_path[260], winner[64], method[48], capture_time[48], upload_error[160];
} FightReportSummary;

int fight_report_export(const wchar_t *game_version,int new_engine,
                        wchar_t *path,size_t path_count,wchar_t *error,size_t error_count);
int fight_report_export_result(const wchar_t *game_version,int new_engine,
                               wchar_t *path,size_t path_count,wchar_t *error,size_t error_count);
int fight_report_read_from_folder(const wchar_t *folder,FightReportSummary *out);
int fight_report_read_latest(FightReportSummary *out);
#endif
