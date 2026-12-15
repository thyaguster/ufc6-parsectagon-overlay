#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "photo_mode.h"
#include "photo_math.h"
#include "exact_hooks.h"

extern uintptr_t ufc4_resolve_guest_base(uintptr_t hint);

#define U4_CAM_SOLVER_RVA   0x0116a100ULL
#define U4_HUD_RENDER_RVA   0x00c70ef0ULL
#define U4_DRAW_LAYERS_RVA  0x0124eb60ULL
#define U4_FADE_APPLY_RVA   0x003d5bc0ULL
#define U4_FADE_CLEAR_RVA   0x003d5ef0ULL
#define U4_ETSP_PTR_RVA     0x02cac940ULL
#define U4_PAUSE_TICK_RVA   0x002b0650ULL
#define U4_PAUSE_GUARD_RVA  0x027dc898ULL
#define U4_PAUSE_PUSH_RVA   0x002b0830ULL
#define U4_PAUSE_POP_RVA    0x002b0870ULL
#define U4_PAUSE_CHANNEL    8

#define VC_FOV_OFF        0x214
#define VC_EYE_OFF        0x240
#define VC_QUAT_OFF       0x250
#define VC_EYE_VEL_OFF    0x260
#define VC_ANG_VEL_OFF    0x280

typedef void (__attribute__((sysv_abi)) *CamSolverFn)(uintptr_t vc, uintptr_t rsi, uintptr_t rdx, float dt);
typedef void (__attribute__((sysv_abi)) *HudRenderFn)(uintptr_t mgr, uintptr_t view);
typedef void (__attribute__((sysv_abi)) *DrawLayersFn)(uintptr_t rlm, uintptr_t rsi, uint32_t pass_idx, uint32_t ecx, uintptr_t r8);
typedef void (__attribute__((sysv_abi)) *FadeApplyFn)(uintptr_t comp, uintptr_t ctx);
typedef void (__attribute__((sysv_abi)) *PauseTickFn)(uintptr_t ps);
typedef void (__attribute__((sysv_abi)) *PauseChannelFn)(uintptr_t ps_ctl, int channel);

static CamSolverFn orig_cam_solver;
static HudRenderFn orig_hud_render;
static DrawLayersFn orig_draw_layers;
static FadeApplyFn orig_fade_apply;
static PauseTickFn orig_pause_tick;
static uintptr_t guest_base_cached;
static int pause_pushed;

static SRWLOCK photo_guard = SRWLOCK_INIT;
static volatile LONG installed;
static volatile LONG install_attempted;
static volatile LONG state;
static volatile LONG requested;
static volatile LONG commands;
static volatile LONG frozen;
static volatile LONG hud_requested;
static volatile LONG cage_visible = 1;
static volatile LONG focused = 1;
static volatile LONG target_fov;
static volatile LONG64 last_vc_tick;

static uintptr_t owner;
static ULONGLONG deadline;
static ULONGLONG input_tick;
static ULONGLONG last_camera_tick;
static PhotoInput published_input;
static float initial_pose[16];
static float test_pose[16];
static float saved_eye[4];
static float saved_quat[4];
static float saved_fov = 45.0f;
static float current_fov = 45.0f;

static int readable(uintptr_t address, size_t size) {
    MEMORY_BASIC_INFORMATION mbi;
    if (!address || !VirtualQuery((LPCVOID)address, &mbi, sizeof(mbi))) return 0;
    if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return 0;
    uintptr_t end = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
    return address + size <= end;
}

static void quat_to_pose(const float *q_in, const float *eye, float *pose) {
    /* [vc + 0x250] is camera-to-world with +X=Forward, +Y=Up, +Z=Right. */
    float x = q_in[0], y = q_in[1], z = q_in[2], w = q_in[3];
    float len = sqrtf(x * x + y * y + z * z + w * w);
    x /= len; y /= len; z /= len; w /= len;

    float xx = x * x, yy = y * y, zz = z * z;
    float xy = x * y, xz = x * z, yz = y * z;
    float wx = w * x, wy = w * y, wz = w * z;

    memset(pose, 0, 64);
    /* Right = col2 = q * (0, 0, 1) */
    pose[0] = 2.0f * (xz + wy);
    pose[1] = 2.0f * (yz - wx);
    pose[2] = 1.0f - 2.0f * (xx + yy);
    /* Up = col1 = q * (0, 1, 0) */
    pose[4] = 2.0f * (xy - wz);
    pose[5] = 1.0f - 2.0f * (xx + zz);
    pose[6] = 2.0f * (yz + wx);
    /* Back = -Forward = -col0 = -(q * (1, 0, 0)) */
    pose[8]  = -(1.0f - 2.0f * (yy + zz));
    pose[9]  = -2.0f * (xy + wz);
    pose[10] = -2.0f * (xz - wy);

    pose[12] = eye[0];
    pose[13] = eye[1];
    pose[14] = eye[2];
    pose[15] = 1.0f;
}

static void pose_to_quat(const float *pose, float *q_out) {
    /* Inverse of quat_to_pose: col0=-Back, col1=Up, col2=Right */
    float m00 = -pose[8], m10 = -pose[9],  m20 = -pose[10];
    float m01 =  pose[4], m11 =  pose[5],  m21 =  pose[6];
    float m02 =  pose[0], m12 =  pose[1],  m22 =  pose[2];
    float tr = m00 + m11 + m22;
    float x, y, z, w;
    if (tr > 0.0f) {
        float s = sqrtf(tr + 1.0f) * 2.0f;
        w = 0.25f * s;
        x = (m21 - m12) / s;
        y = (m02 - m20) / s;
        z = (m10 - m01) / s;
    } else if (m00 > m11 && m00 > m22) {
        float s = sqrtf(1.0f + m00 - m11 - m22) * 2.0f;
        w = (m21 - m12) / s;
        x = 0.25f * s;
        y = (m01 + m10) / s;
        z = (m02 + m20) / s;
    } else if (m11 > m22) {
        float s = sqrtf(1.0f + m11 - m00 - m22) * 2.0f;
        w = (m02 - m20) / s;
        x = (m01 + m10) / s;
        y = 0.25f * s;
        z = (m12 + m21) / s;
    } else {
        float s = sqrtf(1.0f + m22 - m00 - m11) * 2.0f;
        w = (m10 - m01) / s;
        x = (m02 + m20) / s;
        y = (m12 + m21) / s;
        z = 0.25f * s;
    }
    float len = sqrtf(x * x + y * y + z * z + w * w);
    if (isfinite(len) && len > 1e-5f) {
        q_out[0] = x / len; q_out[1] = y / len; q_out[2] = z / len; q_out[3] = w / len;
    } else {
        q_out[0] = 0.0f; q_out[1] = 0.0f; q_out[2] = 0.0f; q_out[3] = 1.0f;
    }
}

static void level_pose(float *pose) {
    float back[3] = { pose[8], pose[9], pose[10] };
    float blen = sqrtf(back[0] * back[0] + back[1] * back[1] + back[2] * back[2]);
    if (!isfinite(blen) || blen < 1e-5f) return;
    back[0] /= blen; back[1] /= blen; back[2] /= blen;
    /* Keep horizon level (zero roll) around world Y-up. */
    float right[3] = { back[2], 0.0f, -back[0] };
    float rlen = sqrtf(right[0] * right[0] + right[2] * right[2]);
    if (rlen < 1e-4f) {
        right[0] = pose[0]; right[1] = 0.0f; right[2] = pose[2];
        rlen = sqrtf(right[0] * right[0] + right[2] * right[2]);
        if (rlen < 1e-4f) { right[0] = 1.0f; right[2] = 0.0f; rlen = 1.0f; }
    }
    right[0] /= rlen; right[2] /= rlen;
    float up[3] = {
        back[1] * right[2] - back[2] * right[1],
        back[2] * right[0] - back[0] * right[2],
        back[0] * right[1] - back[1] * right[0]
    };
    pose[0] = right[0]; pose[1] = 0.0f; pose[2] = right[2];
    pose[4] = up[0];    pose[5] = up[1]; pose[6] = up[2];
    pose[8] = back[0];  pose[9] = back[1]; pose[10] = back[2];
}

static int seed_pose_from_vc(uintptr_t vc, float *pose, float *fov_out) {
    if (!readable(vc, 0x290)) return 0;
    const float *eye = (const float *)(vc + VC_EYE_OFF);
    const float *quat = (const float *)(vc + VC_QUAT_OFF);
    float fov = *(const float *)(vc + VC_FOV_OFF);
    for (int i = 0; i < 3; ++i) {
        if (!isfinite(eye[i]) || fabsf(eye[i]) > 100000.0f) return 0;
    }
    float qlen2 = 0.0f;
    for (int i = 0; i < 4; ++i) {
        if (!isfinite(quat[i])) return 0;
        qlen2 += quat[i] * quat[i];
    }
    if (qlen2 < 0.5f || qlen2 > 1.5f) return 0;
    quat_to_pose(quat, eye, pose);
    level_pose(pose);
    if (!isfinite(fov) || fov < 15.0f || fov > 130.0f) fov = 45.0f;
    *fov_out = fov;
    return 1;
}

static void apply_pose_to_vc(uintptr_t vc, const float *pose, float fov) {
    if (!readable(vc, 0x290)) return;
    float *eye = (float *)(vc + VC_EYE_OFF);
    float *quat = (float *)(vc + VC_QUAT_OFF);
    float *vel = (float *)(vc + VC_EYE_VEL_OFF);
    eye[0] = pose[12]; eye[1] = pose[13]; eye[2] = pose[14]; eye[3] = 1.0f;
    pose_to_quat(pose, quat);
    vel[0] = vel[1] = vel[2] = vel[3] = 0.0f;
    *(float *)(vc + VC_FOV_OFF) = fov;
}

static void restore_owner(void) {
    InterlockedExchange(&frozen, 0);
    InterlockedExchange(&hud_requested, 0);
    if (owner && readable(owner, 0x290)) {
        memcpy((void *)(owner + VC_EYE_OFF), saved_eye, sizeof(saved_eye));
        memcpy((void *)(owner + VC_QUAT_OFF), saved_quat, sizeof(saved_quat));
        *(float *)(owner + VC_FOV_OFF) = saved_fov;
        InterlockedExchange(&state, 3);
    } else {
        InterlockedExchange(&state, -3);
    }
    owner = 0;
}

static void camera_update(uintptr_t vc) {
    ULONGLONG now = GetTickCount64();
    InterlockedExchange64(&last_vc_tick, (LONG64)now);

    if (owner) {
        if (vc != owner) return;
        if (!focused || now >= deadline || now - input_tick > 1000 ||
            (InterlockedCompareExchange(&commands, 0, 0) & PHOTO_STOP)) {
            restore_owner();
            return;
        }
        unsigned command = (unsigned)InterlockedExchange(&commands, 0);
        if (command & PHOTO_RESET) {
            memcpy(test_pose, initial_pose, 64);
            current_fov = saved_fov;
        }
        if (command & PHOTO_FOV) {
            int fov = (int)InterlockedCompareExchange(&target_fov, 0, 0);
            if (fov >= 20 && fov <= 120) current_fov = (float)fov;
        }
        float camera_dt = (float)(now - last_camera_tick) * 0.001f;
        last_camera_tick = now;
        PhotoInput in = published_input;
        photo_step_scaled(test_pose, &current_fov, camera_dt, in.right, in.up, in.forward, in.yaw, in.pitch, in.zoom, in.fast, in.speed);
        level_pose(test_pose);
        apply_pose_to_vc(vc, test_pose, current_fov);
        return;
    }

    if (InterlockedCompareExchange(&requested, 0, 1) != 1) return;
    if (!focused || !seed_pose_from_vc(vc, test_pose, &saved_fov)) {
        InterlockedExchange(&state, -2);
        return;
    }
    owner = vc;
    memcpy(saved_eye, (const void *)(vc + VC_EYE_OFF), sizeof(saved_eye));
    memcpy(saved_quat, (const void *)(vc + VC_QUAT_OFF), sizeof(saved_quat));
    current_fov = saved_fov;
    memcpy(initial_pose, test_pose, 64);
    InterlockedExchange(&commands, 0);
    last_camera_tick = now;
    deadline = now + 1800000;
    apply_pose_to_vc(vc, test_pose, current_fov);
    InterlockedExchange(&state, 2);
}

static void __attribute__((sysv_abi)) u4_pause_tick_hook(uintptr_t ps) {
    int want = (int)InterlockedCompareExchange(&frozen, 0, 0);
    if (guest_base_cached && readable(ps, 0x40)) {
        if (want && !pause_pushed) {
            ((PauseChannelFn)(guest_base_cached + U4_PAUSE_PUSH_RVA))(ps + 8, U4_PAUSE_CHANNEL);
            pause_pushed = 1;
        } else if (!want && pause_pushed) {
            ((PauseChannelFn)(guest_base_cached + U4_PAUSE_POP_RVA))(ps + 8, U4_PAUSE_CHANNEL);
            pause_pushed = 0;
        }
    }
    orig_pause_tick(ps);
}

static int u4_photo_active(void) {
    return InterlockedCompareExchange(&state, 0, 0) == 2 &&
           InterlockedCompareExchange(&focused, 0, 0) &&
           !(InterlockedCompareExchange(&commands, 0, 0) & PHOTO_STOP);
}

static void u4_apply_cage_transparency(void) {
    static uintptr_t cached_etsp;
    static float *cached_val;
    if (!guest_base_cached) return;
    uintptr_t etsp = *(volatile uintptr_t *)(guest_base_cached + U4_ETSP_PTR_RVA);
    if (!etsp) return;
    if (etsp == cached_etsp && cached_val) {
        *cached_val = 0.0f;
        return;
    }
    if (!readable(etsp + 0x40, 0x18)) return;
    uintptr_t arr = *(uintptr_t *)(etsp + 0x40);
    uint32_t count = *(uint32_t *)(etsp + 0x50);
    if (!arr || count <= 5 || count > 64 || !readable(arr, count * sizeof(uintptr_t))) return;
    uintptr_t desc = *(uintptr_t *)(arr + 5 * sizeof(uintptr_t));
    if (!readable(desc + 0x60, sizeof(uintptr_t))) return;
    uintptr_t val = *(uintptr_t *)(desc + 0x60);
    if (!readable(val, sizeof(float))) return;
    cached_etsp = etsp;
    cached_val = (float *)val;
    *cached_val = 0.0f;
}

static void __attribute__((sysv_abi)) u4_hud_render_hook(uintptr_t mgr, uintptr_t view) {
    int hide = InterlockedCompareExchange(&hud_requested, 0, 0) && u4_photo_active();
    if (hide && readable(mgr + 0x1e0, 8)) {
        uintptr_t saved = *(uintptr_t *)(mgr + 0x1e0);
        *(uintptr_t *)(mgr + 0x1e0) = 0;
        orig_hud_render(mgr, view);
        *(uintptr_t *)(mgr + 0x1e0) = saved;
        return;
    }
    orig_hud_render(mgr, view);
}

static void __attribute__((sysv_abi)) u4_fade_apply_hook(uintptr_t comp, uintptr_t ctx) {
    if (u4_photo_active() && InterlockedCompareExchange(&cage_visible, 0, 0) && guest_base_cached) {
        *(float *)(comp + 0x328) = 1.0f;
        ((FadeApplyFn)(guest_base_cached + U4_FADE_CLEAR_RVA))(comp, ctx);
        return;
    }
    orig_fade_apply(comp, ctx);
}

static void __attribute__((sysv_abi)) u4_draw_layers_hook(
    uintptr_t rlm, uintptr_t rsi, uint32_t pass_idx, uint32_t ecx, uintptr_t r8) {
    if (u4_photo_active() && InterlockedCompareExchange(&cage_visible, 0, 0)) {
        u4_apply_cage_transparency();
    }
    orig_draw_layers(rlm, rsi, pass_idx, ecx, r8);
}

static void __attribute__((sysv_abi)) u4_cam_hook(uintptr_t vc, uintptr_t rsi, uintptr_t rdx, float dt) {
    orig_cam_solver(vc, rsi, rdx, dt);
    if (u4_photo_active() && InterlockedCompareExchange(&cage_visible, 0, 0)) {
        u4_apply_cage_transparency();
    }
    if (TryAcquireSRWLockExclusive(&photo_guard)) {
        camera_update(vc);
        ReleaseSRWLockExclusive(&photo_guard);
    }
}

static int install_pause_tick_hook(uintptr_t base) {
    unsigned char *target = (unsigned char *)(base + U4_PAUSE_TICK_RVA);
    const unsigned char expected[20] = {
        0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x53, 0x48, 0x83, 0xec, 0x28,
        0x4c, 0x8b, 0x3d, 0x34, 0xc2, 0x52, 0x02
    };
    if (!readable((uintptr_t)target, 20) || memcmp(target, expected, 20) != 0) return 0;

    unsigned char *tramp = (unsigned char *)VirtualAlloc(NULL, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!tramp) return 0;

    size_t pos = 0;
    memcpy(tramp + pos, expected, 13); pos += 13;
    tramp[pos++] = 0x49; tramp[pos++] = 0xbf;
    uint64_t guard = (uint64_t)(base + U4_PAUSE_GUARD_RVA);
    memcpy(tramp + pos, &guard, 8); pos += 8;
    tramp[pos++] = 0x4d; tramp[pos++] = 0x8b; tramp[pos++] = 0x3f;
    tramp[pos++] = 0xff; tramp[pos++] = 0x25;
    memset(tramp + pos, 0, 4); pos += 4;
    uint64_t resume = (uint64_t)(target + 20);
    memcpy(tramp + pos, &resume, 8); pos += 8;

    DWORD old = 0;
    if (!VirtualProtect(target, 20, PAGE_EXECUTE_READWRITE, &old)) return 0;
    target[0] = 0xff; target[1] = 0x25;
    memset(target + 2, 0, 4);
    uint64_t hook = (uint64_t)(uintptr_t)u4_pause_tick_hook;
    memcpy(target + 6, &hook, 8);
    memset(target + 14, 0x90, 6);
    VirtualProtect(target, 20, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, 20);
    orig_pause_tick = (PauseTickFn)(void *)tramp;
    return 1;
}

static int ensure_hooks(void) {
    if (InterlockedCompareExchange(&installed, 0, 0) == 1) return 1;
    if (InterlockedCompareExchange(&install_attempted, 1, 0) != 0) return 0;
    uintptr_t base = ufc4_resolve_guest_base(0);
    if (!base) return 0;
    guest_base_cached = base;

    const unsigned char cam_expected[15] = {
        0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x53, 0x48, 0x83, 0xec, 0x10
    };
    const unsigned char hud_expected[17] = {
        0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x53, 0x48, 0x83, 0xec, 0x18
    };
    const unsigned char draw_expected[17] = {
        0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x53, 0x48, 0x83, 0xec, 0x18
    };
    const unsigned char fade_expected[20] = {
        0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x53, 0x48, 0x81, 0xec, 0x28, 0x01, 0x00, 0x00
    };
    ExactHook hooks[4] = {
        { (unsigned char *)(base + U4_CAM_SOLVER_RVA), (void *)u4_cam_hook, (void **)&orig_cam_solver, cam_expected, sizeof(cam_expected) },
        { (unsigned char *)(base + U4_HUD_RENDER_RVA), (void *)u4_hud_render_hook, (void **)&orig_hud_render, hud_expected, sizeof(hud_expected) },
        { (unsigned char *)(base + U4_DRAW_LAYERS_RVA), (void *)u4_draw_layers_hook, (void **)&orig_draw_layers, draw_expected, sizeof(draw_expected) },
        { (unsigned char *)(base + U4_FADE_APPLY_RVA), (void *)u4_fade_apply_hook, (void **)&orig_fade_apply, fade_expected, sizeof(fade_expected) }
    };
    const char *error = NULL;
    if (!install_exact_hooks(hooks, 4, &error)) return 0;
    install_pause_tick_hook(base);
    InterlockedExchange(&installed, 1);
    return 1;
}

int ufc4_photo_camera_ready(void) {
    ensure_hooks();
    LONG64 t = InterlockedCompareExchange64(&last_vc_tick, 0, 0);
    return t > 0 && (GetTickCount64() - (ULONGLONG)t) < 1000;
}

void photo_mode_prepare(void) {
    ensure_hooks();
}

int photo_mode_start(int fight_ready) {
    if (photo_mode_stop_pending()) return 0;
    if (photo_mode_blocks_input()) { photo_mode_command(PHOTO_STOP); return 1; }
    if (!ensure_hooks()) return PHOTO_START_HOOKS;
    if (!fight_ready && !ufc4_photo_camera_ready()) return PHOTO_START_NO_FIGHT;
    AcquireSRWLockExclusive(&photo_guard);
    ULONGLONG now = GetTickCount64();
    deadline = now + 1800000;
    input_tick = now;
    InterlockedExchange(&commands, 0);
    InterlockedExchange(&hud_requested, 1);
    InterlockedExchange(&cage_visible, 1);
    InterlockedExchange(&requested, 1);
    ReleaseSRWLockExclusive(&photo_guard);
    return PHOTO_START_OK;
}

void photo_mode_command(unsigned command) {
    if (command & PHOTO_FREEZE) {
        LONG cur = InterlockedCompareExchange(&frozen, 0, 0);
        InterlockedExchange(&frozen, cur ? 0 : 1);
    }
    if (command & PHOTO_HUD) {
        LONG cur = InterlockedCompareExchange(&hud_requested, 0, 0);
        InterlockedExchange(&hud_requested, cur ? 0 : 1);
    }
    if (command & PHOTO_CAGE) {
        LONG cur = InterlockedCompareExchange(&cage_visible, 0, 0);
        InterlockedExchange(&cage_visible, cur ? 0 : 1);
    }
    unsigned queued = command & ~(PHOTO_FREEZE | PHOTO_HUD | PHOTO_CAGE);
    if (queued) InterlockedOr(&commands, (LONG)queued);
    if (command & PHOTO_STOP) {
        AcquireSRWLockExclusive(&photo_guard);
        InterlockedExchange(&frozen, 0);
        InterlockedExchange(&hud_requested, 0);
        InterlockedExchange(&cage_visible, 1);
        if (requested) { InterlockedExchange(&requested, 0); InterlockedExchange(&state, 3); }
        ReleaseSRWLockExclusive(&photo_guard);
    }
}

void photo_mode_set_fov(int degrees) {
    if (degrees < 20 || degrees > 120) return;
    InterlockedExchange(&target_fov, degrees);
    InterlockedOr(&commands, PHOTO_FOV);
}

void photo_mode_poll(int focus, int menu_open, const PhotoInput *input) {
    InterlockedExchange(&focused, focus);
    if (!focus) InterlockedOr(&commands, PHOTO_STOP);
    if (TryAcquireSRWLockExclusive(&photo_guard)) {
        memset(&published_input, 0, sizeof(published_input));
        if (focus && !menu_open && input) published_input = *input;
        ULONGLONG now = GetTickCount64();
        input_tick = now;
        if (!focus) {
            InterlockedExchange(&frozen, 0);
            InterlockedExchange(&hud_requested, 0);
            InterlockedExchange(&cage_visible, 1);
            if (requested) { InterlockedExchange(&requested, 0); InterlockedExchange(&state, 3); }
        }
        if (requested && now >= deadline) {
            InterlockedExchange(&requested, 0);
            InterlockedExchange(&state, -5);
        }
        ReleaseSRWLockExclusive(&photo_guard);
    }
}

int photo_mode_blocks_input(void) {
    return (InterlockedCompareExchange(&state, 0, 0) == 2 && !photo_mode_stop_pending()) ||
           InterlockedCompareExchange(&requested, 0, 0) != 0;
}

int photo_mode_stop_pending(void) {
    return InterlockedCompareExchange(&state, 0, 0) == 2 &&
           (InterlockedCompareExchange(&commands, 0, 0) & PHOTO_STOP) != 0;
}

void photo_mode_snapshot(PhotoSnapshot *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->state = (int)InterlockedCompareExchange(&state, 0, 0);
    out->frozen = (int)InterlockedCompareExchange(&frozen, 0, 0);
    out->hud_hidden = (int)InterlockedCompareExchange(&hud_requested, 0, 0);
    out->cage_available = 1;
    out->cage_visible = (int)InterlockedCompareExchange(&cage_visible, 0, 0);
    AcquireSRWLockShared(&photo_guard);
    out->fov = (int)(current_fov + 0.5f);
    ReleaseSRWLockShared(&photo_guard);
}

void photo_mode_fpv_set(int target) { (void)target; }
int photo_mode_fpv_get(void) { return 0; }
void photo_mode_fpv_adjust(float p, float h, float f, int fov, float g) { (void)p; (void)h; (void)f; (void)fov; (void)g; }
void photo_mode_fpv_get_tune(float *p, float *h, float *f, int *fov, float *g) {
    if (p) *p = 0; if (h) *h = 0; if (f) *f = 0; if (fov) *fov = 90; if (g) *g = 0.65f;
}
void photo_mode_fpv_set_extras(int hide_head, int auto_trigger) { (void)hide_head; (void)auto_trigger; }
void photo_mode_fpv_get_extras(int *hide_head, int *auto_trigger) { if (hide_head) *hide_head = 1; if (auto_trigger) *auto_trigger = 0; }
void photo_mode_fpv_tick_auto(int fight_ready, int replay_active, int match_state) { (void)fight_ready; (void)replay_active; (void)match_state; }
int photo_mode_fpv_diag(void) { return 0; }
int photo_mode_fpv_active(void) { return 0; }
int photo_mode_fpv_switch_fighter(void) { return 0; }
int photo_mode_fpv_eye_locked(void) { return 0; }
void photo_mode_fpv_set_feel(int feel) { (void)feel; }
int photo_mode_fpv_get_feel(void) { return 0; }
void photo_mode_fpv_set_cage(int show_cage) { (void)show_cage; }
int photo_mode_fpv_get_cage(void) { return 1; }
void photo_mode_set_no_slowmo_assists(int enabled) { (void)enabled; }
void photo_mode_set_assist_timing(int mode, int speed_percent, int duration_percent) { (void)mode; (void)speed_percent; (void)duration_percent; }
void photo_mode_set_live_hide_hud(int hide, int fight_ready) { (void)hide; (void)fight_ready; }
void photo_mode_set_fight_speed(int preset, int fight_ready) { (void)preset; (void)fight_ready; }
void photo_mode_set_broadcast_fov(int preset, int fight_ready) { (void)preset; (void)fight_ready; }
