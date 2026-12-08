#ifndef UFC6_BLOOD_GORE_MOD_H
#define UFC6_BLOOD_GORE_MOD_H
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

/*
 * Live UFC 6 Blood / Gore level preset controller.
 * Locates the NOA ECS Tuneable_* float fields (vtable 0x909c227f0) on a
 * background thread, caches each field's stock default value before any write,
 * and applies one of 5 presets:
 *   0 = Off (Clean), 1 = Low, 2 = Normal (Stock), 3 = Heavy, 4 = Brutal
 */

enum {
    BLOOD_GORE_OFF = 0,
    BLOOD_GORE_LOW = 1,
    BLOOD_GORE_NORMAL = 2,
    BLOOD_GORE_HEAVY = 3,
    BLOOD_GORE_BRUTAL = 4,
    BLOOD_GORE_COUNT = 5
};

typedef struct {
    const char *name;
    float values[BLOOD_GORE_COUNT]; /* index 2 (Normal) uses captured stock default */
} BloodGoreRule;

static const BloodGoreRule blood_gore_rules[] = {
    { "Tuneable_Injury_Blood_Amount_Min",                                   { 0.000f, 0.025f, 0.050f, 0.150f, 0.350f } },
    { "Tuneable_Injury_Blood_Amount_Max",                                   { 0.000f, 0.050f, 0.100f, 0.280f, 0.650f } },
    { "Tuneable_FX_Blood_Particle_Probability_0",                           { 0.000f, 0.100f, 0.200f, 0.550f, 0.950f } },
    { "Tuneable_FX_Blood_Particle_Probability_1",                           { 0.000f, 0.450f, 0.900f, 1.000f, 1.000f } },
    { "Tuneable_Cloth_Blood_Soak_Rate",                                     { 0.000f, 0.015f, 0.030f, 0.100f, 0.250f } },
    { "Tuneable_Injury_Blood_Self_Transfer_Rate",                           { 0.000f, 0.020f, 0.040f, 0.120f, 0.300f } },
    { "Tuneable_Injury_Blood_Transfer_Rate",                                { 0.000f, 0.005f, 0.010f, 0.040f, 0.120f } },
    { "Tuneable_Injury_Blood_Transfer_Threshold",                           { 1.000f, 0.350f, 0.200f, 0.080f, 0.020f } },
    { "Tuneable_Injury_Blood_Transfer_ToBody_CutThreshold",                 { 1.000f, 0.350f, 0.200f, 0.080f, 0.020f } },
    { "Tuneable_Injury_Blood_Transfer_ToClothing_CutThreshold",             { 1.000f, 0.600f, 0.400f, 0.150f, 0.040f } },
    { "Tuneable_Injury_Blood_Transfer_ToGlove_CutThreshold",                { 1.000f, 0.600f, 0.400f, 0.150f, 0.040f } },
    { "Tuneable_Injury_Blood_Self_Transfer_FaceToChest_DripThreshold",      { 1.000f, 0.350f, 0.200f, 0.080f, 0.020f } },
    { "Tuneable_Injury_Blood_Self_Transfer_FaceToInnerChest_DripThreshold", { 1.000f, 0.600f, 0.400f, 0.150f, 0.040f } },
    { "Tuneable_Injury_Blood_Self_Transfer_Clothing_DripThreshold",         { 1.000f, 0.600f, 0.400f, 0.150f, 0.040f } },
    { "Tuneable_BetweenRound_Regen_Injury_Blood",                           { 1.000f, 0.350f, 0.180f, 0.050f, 0.000f } },
    { "Tuneable_Pres_MatDamage_BloodSwapThreshold",                         { 999.f,  20.00f, 10.00f, 4.000f, 1.500f } },
    { "Tuneable_Injury_Probability_Multiplier_Cuts_Attribute_At_0",         { 0.000f, 0.450f, 0.900f, 2.200f, 4.000f } },
    { "Tuneable_Injury_Probability_Multiplier_Cuts_Attribute_At_100",       { 0.000f, 0.160f, 0.330f, 1.400f, 3.000f } },
    { "Tuneable_Injury_Bruise_Amount_Min",                                  { 0.000f, 0.050f, 0.100f, 0.220f, 0.400f } },
    { "Tuneable_Injury_Bruise_Amount_Max",                                  { 0.000f, 0.090f, 0.180f, 0.400f, 0.700f } },
    { "GameplaySlider_CutSusceptibility",                                   { 1.000f, 0.500f, 0.000f, -1.00f, -1.00f } },
    { "Tunable_GameplaySlider_CutSusceptibility_Min",                       { 0.000f, 0.350f, 0.200f, 6.000f, 12.00f } },
    { "Tunable_GameplaySlider_CutSusceptibility_Max",                       { 0.000f, 0.350f, 3.000f, 6.000f, 12.00f } },
};

#define BLOOD_GORE_RULE_COUNT ((int)(sizeof(blood_gore_rules) / sizeof(blood_gore_rules[0])))

typedef struct {
    const char *name;
    float values[5]; /* 0=Normal(stock), 1=Bare-Knuckle, 2=Glass Cannon, 3=Iron Chin, 4=Rampage Slams */
} FightRulesetRule;

static const FightRulesetRule fight_ruleset_rules[] = {
    { "Tunable_GameplaySlider_Damage_Multiplier_Min",                                { 1.00f, 1.85f, 3.25f, 0.40f, 1.35f } },
    { "Tunable_GameplaySlider_Damage_Multiplier_Max",                                { 1.00f, 1.85f, 3.25f, 0.40f, 1.35f } },
    { "Tunable_GameplaySlider_StaminaCost_Multiplier_Min",                           { 1.00f, 0.65f, 0.85f, 0.50f, 0.70f } },
    { "Tunable_GameplaySlider_StaminaCost_Multiplier_Max",                           { 1.00f, 0.65f, 0.85f, 0.50f, 0.70f } },
    { "Tunable_GameplaySlider_HealthRecovery_BetweenRounds_Multiplier_Min",          { 1.00f, 0.25f, 0.50f, 1.50f, 1.00f } },
    { "Tunable_GameplaySlider_HealthRecovery_BetweenRounds_Multiplier_Max",          { 1.00f, 0.25f, 0.50f, 1.50f, 1.00f } },
    { "Tunable_GameplaySlider_StaminaRecovery_BetweenRounds_Multiplier_Min",         { 1.00f, 1.15f, 1.00f, 1.50f, 1.25f } },
    { "Tunable_GameplaySlider_StaminaRecovery_BetweenRounds_Multiplier_Max",         { 1.00f, 1.15f, 1.00f, 1.50f, 1.25f } },
    { "Tunable_GameplaySlider_SubmissionSpeed_Multiplier_Min",                       { 1.00f, 1.00f, 1.50f, 0.65f, 1.35f } },
    { "Tunable_GameplaySlider_SubmissionSpeed_Multiplier_Max",                       { 1.00f, 1.00f, 1.50f, 0.65f, 1.35f } },
    { "Tuneable_SubmissionSlamDamage_Base",                                          { 20.0f, 25.0f, 40.0f, 10.0f, 80.0f } },
    { "Tuneable_SlamDamage_HeadToBodyDistribution",                                  { 0.50f, 0.65f, 0.75f, 0.40f, 0.85f } },
};

#define FIGHT_RULESET_RULE_COUNT ((int)(sizeof(fight_ruleset_rules) / sizeof(fight_ruleset_rules[0])))

static const FightRulesetRule ai_style_rules[] = {
    { "GameplaySlider_AI_TakedownFrequency",   { 0.00f, -1.00f, -0.50f,  1.00f,  0.80f } },
    { "GameplaySlider_AI_ClinchFrequency",     { 0.00f, -1.00f, -0.30f,  1.00f,  0.50f } },
    { "GameplaySlider_AI_SubmissionFrequency", { 0.00f, -1.00f, -0.50f,  0.50f,  1.00f } },
    { "GameplaySlider_AI_StrikeOutput_Standup",{ 0.00f,  1.00f,  1.00f, -0.40f,  0.00f } },
    { "GameplaySlider_AI_StrikeOutput_Grapple",{ 0.00f,  0.00f,  1.00f,  1.00f,  0.50f } },
};

#define AI_STYLE_RULE_COUNT ((int)(sizeof(ai_style_rules) / sizeof(ai_style_rules[0])))
#define BLOOD_GORE_MAX_SLOTS 96

typedef struct {
    uintptr_t obj;
    uintptr_t value_addr;
    int rule_idx; /* >=0: float blood_gore_rules index; -1: doc_disabled; -2: doc_override; -3: cut_stop_req/check; -4: ref_disable_stoppage; -5: ref_stop_delay; -6: ref_disable_idle_sep */
    int elem_count;
    uint32_t stock_bits[3];
    int modified;
} BloodGoreSlot;

static SRWLOCK blood_gore_lock = SRWLOCK_INIT;
static BloodGoreSlot blood_gore_slots[BLOOD_GORE_MAX_SLOTS];
static int blood_gore_slot_count;
static volatile LONG blood_gore_target = BLOOD_GORE_NORMAL;
static volatile LONG blood_gore_no_doc_target = 0;
static volatile LONG blood_gore_ref_stop_target = 0;
static volatile LONG blood_gore_ruleset_target = 0;
static volatile LONG blood_gore_ai_style_target = 0;
static volatile LONG blood_gore_hide_ref_target = 0;
static volatile LONG blood_gore_scanning;
static volatile LONG blood_gore_ever_modified;
static ULONGLONG blood_gore_last_scan_tick;

static int blood_gore_readable_rw(uintptr_t addr, size_t n) {
    MEMORY_BASIC_INFORMATION m;
    if (addr < 0x10000ULL || !VirtualQuery((void*)addr, &m, sizeof(m))) return 0;
    return m.State == MEM_COMMIT && (m.Protect & 0xff) == PAGE_READWRITE &&
           !(m.Protect & (PAGE_GUARD | PAGE_NOACCESS)) &&
           addr + n >= addr && addr + n <= (uintptr_t)m.BaseAddress + m.RegionSize;
}

static int blood_gore_readable_any(uintptr_t addr, size_t n) {
    MEMORY_BASIC_INFORMATION m;
    if (addr < 0x10000ULL || !VirtualQuery((void*)addr, &m, sizeof(m))) return 0;
    DWORD p = m.Protect & 0xff;
    return m.State == MEM_COMMIT && !(m.Protect & (PAGE_GUARD | PAGE_NOACCESS)) &&
           (p == PAGE_READONLY || p == PAGE_READWRITE || p == PAGE_WRITECOPY ||
            p == PAGE_EXECUTE_READ || p == PAGE_EXECUTE_READWRITE || p == PAGE_EXECUTE_WRITECOPY) &&
           addr + n >= addr && addr + n <= (uintptr_t)m.BaseAddress + m.RegionSize;
}

static int blood_gore_slot_valid(const BloodGoreSlot *s) {
    static const uintptr_t field_vtable = 0x909c227f0ULL;
    if (!s->obj || !s->value_addr || !blood_gore_readable_rw(s->obj, 0x68)) return 0;
    if (*(uintptr_t*)s->obj != field_vtable) return 0;
    if (*(uint32_t*)(s->obj + 0x58) != 4) return 0;
    uintptr_t buf = *(uintptr_t*)(s->obj + 0x60);
    if (!blood_gore_readable_rw(buf, 0x24)) return 0;
    uint16_t doff = *(uint16_t*)(buf + 0x1c);
    if (doff < 0x18 || doff > 0x40 || buf + doff != s->value_addr) return 0;
    return blood_gore_readable_rw(s->value_addr, (size_t)(s->elem_count > 0 ? s->elem_count : 1) * 4);
}

static void blood_gore_apply_locked(int level, int no_doc, int ref_stop, int ruleset, int ai_style, int hide_ref) {
    if (level < 0 || level >= BLOOD_GORE_COUNT) level = BLOOD_GORE_NORMAL;
    if (ref_stop < 0 || ref_stop > 2) ref_stop = 0;
    if (ruleset < 0 || ruleset > 4) ruleset = 0;
    if (ai_style < 0 || ai_style > 4) ai_style = 0;
    hide_ref = hide_ref ? 1 : 0;
    int valid_count = 0;
    for (int i = 0; i < blood_gore_slot_count; ++i) {
        BloodGoreSlot *s = &blood_gore_slots[i];
        if (!blood_gore_slot_valid(s)) {
            s->obj = 0;
            s->value_addr = 0;
            continue;
        }
        ++valid_count;
        int n = (s->elem_count >= 1 && s->elem_count <= 3) ? s->elem_count : 1;
        uint32_t *udst = (uint32_t*)s->value_addr;
        if (s->rule_idx >= 200) {
            int ai = s->rule_idx - 200;
            if (ai_style != 0 || s->modified) {
                for (int e = 0; e < n; ++e) {
                    if (ai_style == 0) {
                        udst[e] = s->stock_bits[e];
                    } else {
                        float v = ai_style_rules[ai].values[ai_style];
                        memcpy(&udst[e], &v, 4);
                    }
                }
                s->modified = (ai_style != 0);
                if (ai_style != 0) InterlockedExchange(&blood_gore_ever_modified, 1);
            }
        } else if (s->rule_idx >= 100) {
            int ri = s->rule_idx - 100;
            if (ruleset != 0 || s->modified) {
                for (int e = 0; e < n; ++e) {
                    if (ruleset == 0) {
                        udst[e] = s->stock_bits[e];
                    } else {
                        float v = fight_ruleset_rules[ri].values[ruleset];
                        memcpy(&udst[e], &v, 4);
                    }
                }
                s->modified = (ruleset != 0);
                if (ruleset != 0) InterlockedExchange(&blood_gore_ever_modified, 1);
            }
        } else if (s->rule_idx >= 0) {
            if (level != BLOOD_GORE_NORMAL || s->modified) {
                for (int e = 0; e < n; ++e) {
                    if (level == BLOOD_GORE_NORMAL) {
                        udst[e] = s->stock_bits[e];
                    } else {
                        float v = blood_gore_rules[s->rule_idx].values[level];
                        memcpy(&udst[e], &v, 4);
                    }
                }
                s->modified = (level != BLOOD_GORE_NORMAL);
                if (level != BLOOD_GORE_NORMAL) InterlockedExchange(&blood_gore_ever_modified, 1);
            }
        } else if (s->rule_idx >= -3) {
            if (no_doc || s->modified) {
                for (int e = 0; e < n; ++e) {
                    if (!no_doc) udst[e] = s->stock_bits[e];
                    else if (s->rule_idx == -1 || s->rule_idx == -2) udst[e] = 1u;
                    else udst[e] = 0u;
                }
                s->modified = no_doc ? 1 : 0;
                if (no_doc) InterlockedExchange(&blood_gore_ever_modified, 1);
            }
        } else if (s->rule_idx <= -7) {
            if (hide_ref || s->modified) {
                for (int e = 0; e < n; ++e) {
                    if (!hide_ref) {
                        udst[e] = s->stock_bits[e];
                    } else if (s->rule_idx == -7) {
                        /* Global_RefTransparency: if stock is 1.0f or 1, set 0; if stock is 0, set 1 */
                        udst[e] = (s->stock_bits[e] == 0u) ? 1u : 0u;
                    } else if (s->rule_idx == -8) {
                        udst[e] = 1u; /* Global_RefTransparencyOffScreen */
                    } else {
                        udst[e] = 0u; /* Global_RefTransparencyReAppear */
                    }
                }
                s->modified = hide_ref ? 1 : 0;
                if (hide_ref) InterlockedExchange(&blood_gore_ever_modified, 1);
            }
        } else {
            int want = (s->rule_idx == -4) ? (ref_stop == 2) : (ref_stop >= 1);
            if (want || s->modified) {
                for (int e = 0; e < n; ++e) {
                    if (!want) {
                        udst[e] = s->stock_bits[e];
                    } else if (s->rule_idx == -5) {
                        float d = (ref_stop == 2) ? 10.0f : 5.0f;
                        memcpy(&udst[e], &d, 4);
                    } else {
                        udst[e] = 1u;
                    }
                }
                s->modified = want ? 1 : 0;
                if (want) InterlockedExchange(&blood_gore_ever_modified, 1);
            }
        }
    }
    if (valid_count == 0) blood_gore_slot_count = 0;
}

static DWORD WINAPI blood_gore_scan_worker(void *unused) {
    (void)unused;
    static const uintptr_t field_vtable = 0x909c227f0ULL;
    BloodGoreSlot found[BLOOD_GORE_MAX_SLOTS];
    int count = 0;
    uintptr_t addr = 0x1000000000ULL, end = 0x1400000000ULL;
    MEMORY_BASIC_INFORMATION mbi;
    while (addr < end && count < BLOOD_GORE_MAX_SLOTS && VirtualQuery((void*)addr, &mbi, sizeof(mbi))) {
        uintptr_t base = (uintptr_t)mbi.BaseAddress;
        size_t size = mbi.RegionSize;
        if (mbi.State == MEM_COMMIT && (mbi.Protect & 0xff) == PAGE_READWRITE &&
            !(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) && size <= 128u * 1024u * 1024u) {
            for (size_t off = 0; off + 0x68 <= size && count < BLOOD_GORE_MAX_SLOTS; off += 8) {
                if (*(uintptr_t*)(base + off) != field_vtable) continue;
                uint32_t esz = *(uint32_t*)(base + off + 0x58);
                if (esz != 4) continue;
                uintptr_t name_p = *(uintptr_t*)(base + off + 8);
                if (!blood_gore_readable_any(name_p, 32)) continue;
                const char *ns = (const char*)name_p;
                if (ns[0] != 'T' && ns[0] != 'G' && ns[0] != 'F' && ns[0] != 'R') continue;
                int matched = -99, ec = 1;
                if (ns[0] == 'R' && blood_gore_readable_any(name_p, 24) && memcmp(ns, "Referee_DisableStoppage", 24) == 0) {
                    matched = -4; ec = 1;
                } else if (ns[0] == 'R' && blood_gore_readable_any(name_p, 19) && memcmp(ns, "Referee_Stop_Delay", 19) == 0) {
                    matched = -5; ec = 1;
                } else if (ns[0] == 'R' && blood_gore_readable_any(name_p, 32) && memcmp(ns, "Referee_Disable_Idle_Seperation", 32) == 0) {
                    matched = -6; ec = 1;
                } else if (ns[0] == 'G' && blood_gore_readable_any(name_p, 23) && memcmp(ns, "Global_RefTransparency", 23) == 0) {
                    matched = -7; ec = 1;
                } else if (ns[0] == 'G' && blood_gore_readable_any(name_p, 32) && memcmp(ns, "Global_RefTransparencyOffScreen", 32) == 0) {
                    matched = -8; ec = 1;
                } else if (ns[0] == 'G' && blood_gore_readable_any(name_p, 31) && memcmp(ns, "Global_RefTransparencyReAppear", 31) == 0) {
                    matched = -9; ec = 1;
                } else if (ns[0] == 'G' && blood_gore_readable_any(name_p, 41) && memcmp(ns, "Global_DoctorStoppages_Disabled_Override", 41) == 0) {
                    matched = -2; ec = 1;
                } else if (ns[0] == 'G' && blood_gore_readable_any(name_p, 32) && memcmp(ns, "Global_DoctorStoppages_Disabled", 32) == 0) {
                    matched = -1; ec = 1;
                } else if (ns[0] == 'F' && blood_gore_readable_any(name_p, 30) && memcmp(ns, "Fighter_Cut_Stoppage_Required", 30) == 0) {
                    matched = -3; ec = 3;
                } else if (ns[0] == 'F' && blood_gore_readable_any(name_p, 37) && memcmp(ns, "Fighter_Cut_Stoppage_Is_Doctor_Check", 37) == 0) {
                    matched = -3; ec = 3;
                } else {
                    for (int r = 0; r < BLOOD_GORE_RULE_COUNT; ++r) {
                        size_t len = strlen(blood_gore_rules[r].name);
                        if (blood_gore_readable_any(name_p, len + 1) && memcmp(ns, blood_gore_rules[r].name, len + 1) == 0) {
                            matched = r;
                            ec = (ns[0] == 'G') ? 3 : 1;
                            break;
                        }
                    }
                    if (matched == -99 && ns[0] == 'T') {
                        for (int r = 0; r < FIGHT_RULESET_RULE_COUNT; ++r) {
                            size_t len = strlen(fight_ruleset_rules[r].name);
                            if (blood_gore_readable_any(name_p, len + 1) && memcmp(ns, fight_ruleset_rules[r].name, len + 1) == 0) {
                                matched = 100 + r;
                                ec = 1;
                                break;
                            }
                        }
                    }
                    if (matched == -99 && ns[0] == 'G') {
                        for (int r = 0; r < AI_STYLE_RULE_COUNT; ++r) {
                            size_t len = strlen(ai_style_rules[r].name);
                            if (blood_gore_readable_any(name_p, len + 1) && memcmp(ns, ai_style_rules[r].name, len + 1) == 0) {
                                matched = 200 + r;
                                ec = 3;
                                break;
                            }
                        }
                    }
                }
                if (matched == -99) continue;
                uintptr_t buf = *(uintptr_t*)(base + off + 0x60);
                if (!blood_gore_readable_rw(buf, 0x24)) continue;
                uint16_t doff = *(uint16_t*)(buf + 0x1c);
                if (doff < 0x18 || doff > 0x40 || !blood_gore_readable_rw(buf + doff, (size_t)ec * 4)) continue;
                uint32_t *usrc = (uint32_t*)(buf + doff);
                if (matched >= 0) {
                    float cur0 = *(float*)usrc;
                    if (!isfinite(cur0)) continue;
                }
                BloodGoreSlot slot = {
                    .obj = base + off,
                    .value_addr = buf + doff,
                    .rule_idx = matched,
                    .elem_count = ec,
                    .stock_bits = { usrc[0], ec > 1 ? usrc[1] : 0u, ec > 2 ? usrc[2] : 0u },
                    .modified = 0
                };
                found[count++] = slot;
            }
        }
        addr = base + size;
    }
    AcquireSRWLockExclusive(&blood_gore_lock);
    /* Preserve previously captured stock values if re-scanning the same addresses */
    for (int i = 0; i < count; ++i) {
        for (int j = 0; j < blood_gore_slot_count; ++j) {
            if (blood_gore_slots[j].value_addr == found[i].value_addr && blood_gore_slots[j].obj == found[i].obj) {
                memcpy(found[i].stock_bits, blood_gore_slots[j].stock_bits, sizeof(found[i].stock_bits));
                found[i].modified = blood_gore_slots[j].modified;
                break;
            }
        }
    }
    memcpy(blood_gore_slots, found, (size_t)count * sizeof(BloodGoreSlot));
    blood_gore_slot_count = count;
    blood_gore_apply_locked((int)InterlockedCompareExchange(&blood_gore_target, 0, 0),
                            (int)InterlockedCompareExchange(&blood_gore_no_doc_target, 0, 0),
                            (int)InterlockedCompareExchange(&blood_gore_ref_stop_target, 0, 0),
                            (int)InterlockedCompareExchange(&blood_gore_ruleset_target, 0, 0),
                            (int)InterlockedCompareExchange(&blood_gore_ai_style_target, 0, 0),
                            (int)InterlockedCompareExchange(&blood_gore_hide_ref_target, 0, 0));
    ReleaseSRWLockExclusive(&blood_gore_lock);
    blood_gore_last_scan_tick = GetTickCount64();
    InterlockedExchange(&blood_gore_scanning, 0);
    return 0;
}

static void blood_gore_set(int level, int no_doc, int ref_stop, int ruleset, int ai_style, int hide_ref) {
    if (level < 0 || level >= BLOOD_GORE_COUNT) level = BLOOD_GORE_NORMAL;
    no_doc = no_doc ? 1 : 0;
    if (ref_stop < 0 || ref_stop > 2) ref_stop = 0;
    if (ruleset < 0 || ruleset > 4) ruleset = 0;
    if (ai_style < 0 || ai_style > 4) ai_style = 0;
    hide_ref = hide_ref ? 1 : 0;
    InterlockedExchange(&blood_gore_target, level);
    InterlockedExchange(&blood_gore_no_doc_target, no_doc);
    InterlockedExchange(&blood_gore_ref_stop_target, ref_stop);
    InterlockedExchange(&blood_gore_ruleset_target, ruleset);
    InterlockedExchange(&blood_gore_ai_style_target, ai_style);
    InterlockedExchange(&blood_gore_hide_ref_target, hide_ref);
#if !defined(UFC4_OVERLAY) && !defined(QUIT_MENU_TEST)
    int active = (level != BLOOD_GORE_NORMAL) || no_doc || (ref_stop > 0) || (ruleset > 0) || (ai_style > 0) || hide_ref;
    if (!active && !InterlockedCompareExchange(&blood_gore_ever_modified, 0, 0)) return;
    AcquireSRWLockExclusive(&blood_gore_lock);
    blood_gore_apply_locked(level, no_doc, ref_stop, ruleset, ai_style, hide_ref);
    int have = blood_gore_slot_count;
    ReleaseSRWLockExclusive(&blood_gore_lock);
    if (have == 0 && active && InterlockedCompareExchange(&blood_gore_scanning, 1, 0) == 0) {
        HANDLE t = CreateThread(NULL, 0, blood_gore_scan_worker, NULL, 0, NULL);
        if (t) CloseHandle(t); else InterlockedExchange(&blood_gore_scanning, 0);
    }
#endif
}

static void blood_gore_tick(int level, int no_doc, int ref_stop, int ruleset, int ai_style, int hide_ref, int fight_ready) {
    if (level < 0 || level >= BLOOD_GORE_COUNT) level = BLOOD_GORE_NORMAL;
    no_doc = no_doc ? 1 : 0;
    if (ref_stop < 0 || ref_stop > 2) ref_stop = 0;
    if (ruleset < 0 || ruleset > 4) ruleset = 0;
    if (ai_style < 0 || ai_style > 4) ai_style = 0;
    hide_ref = hide_ref ? 1 : 0;
    InterlockedExchange(&blood_gore_target, level);
    InterlockedExchange(&blood_gore_no_doc_target, no_doc);
    InterlockedExchange(&blood_gore_ref_stop_target, ref_stop);
    InterlockedExchange(&blood_gore_ruleset_target, ruleset);
    InterlockedExchange(&blood_gore_ai_style_target, ai_style);
    InterlockedExchange(&blood_gore_hide_ref_target, hide_ref);
#if !defined(UFC4_OVERLAY) && !defined(QUIT_MENU_TEST)
    int active = (level != BLOOD_GORE_NORMAL) || no_doc || (ref_stop > 0) || (ruleset > 0) || (ai_style > 0) || hide_ref;
    if (!active && !InterlockedCompareExchange(&blood_gore_ever_modified, 0, 0)) return;
    if (!fight_ready) return;
    AcquireSRWLockExclusive(&blood_gore_lock);
    blood_gore_apply_locked(level, no_doc, ref_stop, ruleset, ai_style, hide_ref);
    int have = blood_gore_slot_count;
    ReleaseSRWLockExclusive(&blood_gore_lock);
    if (have == 0 && active) {
        ULONGLONG now = GetTickCount64();
        if (now - blood_gore_last_scan_tick >= 2000 && InterlockedCompareExchange(&blood_gore_scanning, 1, 0) == 0) {
            HANDLE t = CreateThread(NULL, 0, blood_gore_scan_worker, NULL, 0, NULL);
            if (t) CloseHandle(t); else InterlockedExchange(&blood_gore_scanning, 0);
        }
    }
#else
    (void)fight_ready;
    (void)blood_gore_scan_worker; /* Worker is intentionally disabled in fixture/UFC4 builds. */
#endif
}

#endif
