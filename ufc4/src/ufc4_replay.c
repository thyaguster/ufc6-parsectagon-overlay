#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include "replay_controls.h"
#include "exact_hooks.h"

extern uintptr_t ufc4_resolve_guest_base(uintptr_t hint);

#define U4_REPLAY_UPDATE_RVA    0x012a8fa0ULL
#define U4_REPLAY_SET_RANGE_RVA 0x012a8e60ULL

#define U4_REPLAY_OFF_RANGE_MIN 0xe0
#define U4_REPLAY_OFF_RANGE_MAX 0xe8
#define U4_REPLAY_OFF_REQ_MODE  0xc0
#define U4_REPLAY_OFF_MODE      0xc4
#define U4_REPLAY_OFF_PAUSED    0xdc
#define U4_REPLAY_OFF_CUR_TIME  0x100
#define U4_REPLAY_OFF_CLIP_MIN  0x118
#define U4_REPLAY_OFF_CLIP_MAX  0x120
#define U4_REPLAY_OFF_SPEED     0x134

#define U4_REPLAY_VT_START      0x88
#define U4_REPLAY_VT_SET_PAUSED 0xa0
#define U4_REPLAY_VT_SET_SPEED  0xb0
#define U4_REPLAY_VT_STOP       0xd0
#define U4_REPLAY_VT_CREATE     0xe0

typedef void (__attribute__((sysv_abi)) *ReplayUpdateFn)(uintptr_t svc, float delta);
typedef void (__attribute__((sysv_abi)) *ReplayCreateClipFn)(uintptr_t *out_clip, uintptr_t svc);
typedef uint8_t (__attribute__((sysv_abi)) *ReplayStartFn)(uintptr_t svc, uintptr_t *clip_ptr, int loop, int paused);
typedef int (__attribute__((sysv_abi)) *ReplaySetPausedFn)(uintptr_t svc, int pause);
typedef void (__attribute__((sysv_abi)) *ReplaySetSpeedFn)(uintptr_t svc, float speed);
typedef void (__attribute__((sysv_abi)) *ReplayStopFn)(uintptr_t svc);
typedef void (__attribute__((sysv_abi)) *ReplaySetRangeFn)(uintptr_t svc, int64_t start_ns, int64_t end_ns);

static const float speed_presets[6] = { 1.0f, 0.1f, 0.25f, 0.5f, 1.0f, 2.0f };

static ReplayUpdateFn orig_replay_update;
static uintptr_t guest_base_cached;
static SRWLOCK replay_guard = SRWLOCK_INIT;

static volatile LONG installed;
static volatile LONG install_attempted;
static volatile LONG pending_enter;
static volatile LONG pending_exit;
static volatile LONG pending_pause = -1;
static volatile LONG pending_speed_idx = -1;
static volatile LONG pending_range_toggle;
static volatile LONG64 pending_seek_delta_ns;

static uintptr_t last_svc;
static int overlay_owned;
static int cur_available;
static int cur_paused;
static int cur_extended;
static int64_t cur_time_ns;
static int64_t cur_clip_min_ns;
static int64_t cur_clip_max_ns;
static int64_t cur_range_min_ns;
static int64_t cur_range_max_ns;
static int64_t saved_clip_min_ns;
static int64_t saved_clip_max_ns;
static ULONGLONG last_tick_ms;

static void start_instant_replay(uintptr_t svc) {
    int mode = *(int *)(svc + U4_REPLAY_OFF_MODE);
    if (mode != 2) return;
    int64_t rmin = *(int64_t *)(svc + U4_REPLAY_OFF_RANGE_MIN);
    int64_t rmax = *(int64_t *)(svc + U4_REPLAY_OFF_RANGE_MAX);
    if (rmax <= rmin) return;

    uintptr_t vt = *(uintptr_t *)svc;
    uintptr_t clip = 0;
    ReplayCreateClipFn create_clip = (ReplayCreateClipFn)(*(uintptr_t *)(vt + U4_REPLAY_VT_CREATE));
    create_clip(&clip, svc);
    if (!clip) return;

    int64_t window_ns = 15000000000LL;
    int64_t start_ns = (rmax - window_ns > rmin) ? (rmax - window_ns) : rmin;
    *(int64_t *)(clip + 0x38) = start_ns;
    *(int64_t *)(clip + 0x40) = rmax;

    ReplayStartFn start_fn = (ReplayStartFn)(*(uintptr_t *)(vt + U4_REPLAY_VT_START));
    if (start_fn(svc, &clip, 1, 0)) {
        ReplaySetSpeedFn speed_fn = (ReplaySetSpeedFn)(*(uintptr_t *)(vt + U4_REPLAY_VT_SET_SPEED));
        speed_fn(svc, 1.0f);
        overlay_owned = 1;
        cur_extended = 0;
    }
}

static void stop_instant_replay(uintptr_t svc) {
    if (!overlay_owned) return;
    overlay_owned = 0;
    int mode = *(int *)(svc + U4_REPLAY_OFF_MODE);
    if (mode == 3) {
        uintptr_t vt = *(uintptr_t *)svc;
        ReplayStopFn stop_fn = (ReplayStopFn)(*(uintptr_t *)(vt + U4_REPLAY_VT_STOP));
        stop_fn(svc);
        *(int *)(svc + U4_REPLAY_OFF_REQ_MODE) = 2;
    }
}

static void __attribute__((sysv_abi)) u4_replay_update_hook(uintptr_t svc, float delta) {
    ULONGLONG now = GetTickCount64();
    float dt = delta;

    last_svc = svc;

    if (InterlockedExchange(&pending_exit, 0)) {
        stop_instant_replay(svc);
    }
    if (InterlockedExchange(&pending_enter, 0)) {
        start_instant_replay(svc);
    }

    int mode = *(int *)(svc + U4_REPLAY_OFF_MODE);
    if (mode == 3) {
        uintptr_t vt = *(uintptr_t *)svc;
        LONG p_req = InterlockedExchange(&pending_pause, -1);
        if (p_req >= 0) {
            ReplaySetPausedFn set_paused = (ReplaySetPausedFn)(*(uintptr_t *)(vt + U4_REPLAY_VT_SET_PAUSED));
            set_paused(svc, p_req ? 1 : 0);
        }
        LONG s_req = InterlockedExchange(&pending_speed_idx, -1);
        if (s_req >= 0 && s_req < 6) {
            ReplaySetSpeedFn set_speed = (ReplaySetSpeedFn)(*(uintptr_t *)(vt + U4_REPLAY_VT_SET_SPEED));
            set_speed(svc, speed_presets[s_req]);
        }
        if (InterlockedExchange(&pending_range_toggle, 0) && guest_base_cached) {
            ReplaySetRangeFn set_range = (ReplaySetRangeFn)(guest_base_cached + U4_REPLAY_SET_RANGE_RVA);
            int64_t rmin = *(int64_t *)(svc + U4_REPLAY_OFF_RANGE_MIN);
            int64_t rmax = *(int64_t *)(svc + U4_REPLAY_OFF_RANGE_MAX);
            if (!cur_extended && rmax > rmin) {
                saved_clip_min_ns = *(int64_t *)(svc + U4_REPLAY_OFF_CLIP_MIN);
                saved_clip_max_ns = *(int64_t *)(svc + U4_REPLAY_OFF_CLIP_MAX);
                set_range(svc, rmin, rmax);
                cur_extended = 1;
            } else if (cur_extended && saved_clip_max_ns > saved_clip_min_ns) {
                set_range(svc, saved_clip_min_ns, saved_clip_max_ns);
                cur_extended = 0;
            }
        }
        LONGLONG seek_ns = InterlockedExchange64(&pending_seek_delta_ns, 0);
        if (seek_ns != 0) {
            int64_t cmin = *(int64_t *)(svc + U4_REPLAY_OFF_CLIP_MIN);
            int64_t cmax = *(int64_t *)(svc + U4_REPLAY_OFF_CLIP_MAX);
            int64_t cur = *(int64_t *)(svc + U4_REPLAY_OFF_CUR_TIME);
            int64_t target = cur + seek_ns;
            if (target < cmin) target = cmin;
            if (target > cmax) target = cmax;
            *(int64_t *)(svc + U4_REPLAY_OFF_CUR_TIME) = target;
        }
        if (!*(int *)(svc + U4_REPLAY_OFF_PAUSED) && dt <= 0.0f) {
            float elapsed = (last_tick_ms && now > last_tick_ms) ? (float)(now - last_tick_ms) * 0.001f : (1.0f / 60.0f);
            if (elapsed > 0.05f) elapsed = 0.05f;
            dt = elapsed;
        }
    } else {
        cur_extended = 0;
    }
    last_tick_ms = now;

    orig_replay_update(svc, dt);

    AcquireSRWLockExclusive(&replay_guard);
    mode = *(int *)(svc + U4_REPLAY_OFF_MODE);
    cur_available = (mode == 3);
    cur_paused = cur_available ? (*(int *)(svc + U4_REPLAY_OFF_PAUSED) != 0) : 0;
    cur_time_ns = *(int64_t *)(svc + U4_REPLAY_OFF_CUR_TIME);
    cur_clip_min_ns = *(int64_t *)(svc + U4_REPLAY_OFF_CLIP_MIN);
    cur_clip_max_ns = *(int64_t *)(svc + U4_REPLAY_OFF_CLIP_MAX);
    cur_range_min_ns = *(int64_t *)(svc + U4_REPLAY_OFF_RANGE_MIN);
    cur_range_max_ns = *(int64_t *)(svc + U4_REPLAY_OFF_RANGE_MAX);
    ReleaseSRWLockExclusive(&replay_guard);
}

int replay_prepare(void) {
    if (InterlockedCompareExchange(&installed, 0, 0) == 1) return 1;
    if (InterlockedCompareExchange(&install_attempted, 1, 0) != 0) return 0;
    uintptr_t base = ufc4_resolve_guest_base(0);
    if (!base) return 0;
    guest_base_cached = base;

    const unsigned char expected[17] = {
        0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x53, 0x48, 0x83, 0xec, 0x28
    };
    ExactHook hooks[1] = {
        { (unsigned char *)(base + U4_REPLAY_UPDATE_RVA), (void *)u4_replay_update_hook, (void **)&orig_replay_update, expected, sizeof(expected) }
    };
    const char *error = NULL;
    if (!install_exact_hooks(hooks, 1, &error)) return 0;
    InterlockedExchange(&installed, 1);
    return 1;
}

void ufc4_replay_enter(void) {
    if (!replay_prepare()) return;
    InterlockedExchange(&pending_enter, 1);
}

void ufc4_replay_exit(void) {
    InterlockedExchange(&pending_exit, 1);
}

void replay_offer_decisions(int enabled) { (void)enabled; }
unsigned replay_decision_events(void) { return 0; }

void replay_poll(int focused, int photo_active) {
    if (!focused || !photo_active) {
        if (overlay_owned) InterlockedExchange(&pending_exit, 1);
    }
}

void replay_snapshot(ReplaySnapshot *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    AcquireSRWLockShared(&replay_guard);
    out->available = cur_available;
    out->paused = cur_paused;
    out->extended = cur_extended;
    if (cur_available && cur_clip_max_ns > cur_clip_min_ns) {
        int64_t pos = cur_time_ns - cur_clip_min_ns;
        int64_t dur = cur_clip_max_ns - cur_clip_min_ns;
        if (pos < 0) pos = 0;
        if (pos > dur) pos = dur;
        out->position_ms = (int)(pos / 1000000LL);
        out->duration_ms = (int)(dur / 1000000LL);
    }
    if (cur_range_max_ns > cur_range_min_ns) {
        out->coverage_known = 1;
        out->coverage_ms = (int)((cur_range_max_ns - cur_range_min_ns) / 1000000LL);
    }
    ReleaseSRWLockShared(&replay_guard);
}

void replay_request_coverage(void) {}

int replay_toggle_pause(void) {
    if (!cur_available) return 0;
    InterlockedExchange(&pending_pause, cur_paused ? 0 : 1);
    return 1;
}

int replay_toggle_range(void) {
    if (!cur_available) return 0;
    InterlockedExchange(&pending_range_toggle, 1);
    return 1;
}

int replay_set_speed(int index) {
    if (!cur_available || index < 0 || index >= 6) return 0;
    InterlockedExchange(&pending_speed_idx, index);
    return 1;
}

int replay_step(int direction) {
    return replay_step_ms(direction, 33);
}

int replay_step_ms(int direction, int milliseconds) {
    if (!cur_available || milliseconds <= 0) return 0;
    LONGLONG delta = (LONGLONG)(direction < 0 ? -milliseconds : milliseconds) * 1000000LL;
    InterlockedAdd64(&pending_seek_delta_ns, delta);
    return 1;
}
