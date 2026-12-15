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

/* rule_idx: >=200 ai_style_rules, >=100 fight_ruleset_rules, >=0 blood_gore_rules,
 * <0 one of the integer/special fields below. */
static const struct { const char *name; int rule_idx, elem_count; } blood_gore_specials[] = {
    { "Global_DoctorStoppages_Disabled",          -1, 1 },
    { "Global_DoctorStoppages_Disabled_Override", -2, 1 },
    { "Fighter_Cut_Stoppage_Required",            -3, 3 },
    { "Fighter_Cut_Stoppage_Is_Doctor_Check",     -3, 3 },
    { "Referee_DisableStoppage",                  -4, 1 },
    { "Referee_Stop_Delay",                       -5, 1 },
    { "Referee_Disable_Idle_Seperation",          -6, 1 },
    { "Global_RefTransparency",                   -7, 1 },
    { "Global_RefTransparencyOffScreen",          -8, 1 },
    { "Global_RefTransparencyReAppear",           -9, 1 },
};
#define BLOOD_GORE_SPECIAL_COUNT ((int)(sizeof(blood_gore_specials) / sizeof(blood_gore_specials[0])))
#define BLOOD_GORE_FIELD_COUNT (BLOOD_GORE_RULE_COUNT + FIGHT_RULESET_RULE_COUNT + AI_STYLE_RULE_COUNT + BLOOD_GORE_SPECIAL_COUNT)

enum { BLOOD_GROUP_GORE, BLOOD_GROUP_DOCTOR, BLOOD_GROUP_REF_STOP, BLOOD_GROUP_HIDE_REF,
       BLOOD_GROUP_RULESET, BLOOD_GROUP_AI, BLOOD_GROUP_COUNT };

#ifndef BLOOD_GORE_SCAN_BEGIN
#define BLOOD_GORE_SCAN_BEGIN 0x1000000000ULL
#define BLOOD_GORE_SCAN_END   0x1400000000ULL
#endif
#define BLOOD_GORE_CHUNK (1024u * 1024u)
#define BLOOD_GORE_MAX_RETRIES 4
static const uintptr_t blood_gore_field_vtable = 0x909c227f0ULL;

typedef struct {
    uintptr_t obj;
    uintptr_t name_addr;
    uintptr_t value_addr;
    int field; /* unique per field name */
    int rule_idx;
    int elem_count;
    uint32_t stock_bits[3];
    uint32_t written_bits[3];
    int modified;
    int lost; /* Object went away; kept until the next scan so stock values survive. */
} BloodGoreSlot;

typedef struct { int level, no_doc, ref_stop, ruleset, ai_style, hide_ref; } BloodGoreTargets;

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
/* Distinct fields currently overridden, per BLOOD_GROUP_*. Read by the menu. */
static volatile LONG blood_gore_applied[BLOOD_GROUP_COUNT];

static int blood_gore_group(int rule_idx) {
    return rule_idx >= 200 ? BLOOD_GROUP_AI : rule_idx >= 100 ? BLOOD_GROUP_RULESET :
           rule_idx >= 0 ? BLOOD_GROUP_GORE : rule_idx >= -3 ? BLOOD_GROUP_DOCTOR :
           rule_idx >= -6 ? BLOOD_GROUP_REF_STOP : BLOOD_GROUP_HIDE_REF;
}

static int blood_gore_group_total(int group) {
    static const int special[] = { 0, 4, 3, 3 };
    return group == BLOOD_GROUP_GORE ? BLOOD_GORE_RULE_COUNT : group == BLOOD_GROUP_RULESET ? FIGHT_RULESET_RULE_COUNT :
           group == BLOOD_GROUP_AI ? AI_STYLE_RULE_COUNT : special[group];
}

/* The game can free or decommit a page at any time, so a VirtualQuery check
 * followed by a direct access can still fault. These calls fail instead. */
static int blood_gore_read(uintptr_t addr, void *out, size_t n) {
    SIZE_T got = 0;
    return addr >= 0x10000ULL && addr <= UINTPTR_MAX - n &&
           ReadProcessMemory(GetCurrentProcess(), (const void*)addr, out, n, &got) && got == n;
}

static int blood_gore_write(uintptr_t addr, const void *in, size_t n) {
    SIZE_T put = 0;
    return WriteProcessMemory(GetCurrentProcess(), (void*)addr, in, n, &put) && put == n;
}

static int blood_gore_writable(uintptr_t addr, size_t n) {
    MEMORY_BASIC_INFORMATION m;
    if (addr < 0x10000ULL || !VirtualQuery((void*)addr, &m, sizeof(m))) return 0;
    return m.State == MEM_COMMIT && (m.Protect & 0xff) == PAGE_READWRITE &&
           !(m.Protect & (PAGE_GUARD | PAGE_NOACCESS)) &&
           addr + n >= addr && addr + n <= (uintptr_t)m.BaseAddress + m.RegionSize;
}

/* Resolve a field object header to its value address; 0 when it is not usable. */
static uintptr_t blood_gore_value_addr(const unsigned char *header, int elem_count) {
    uintptr_t vtable, buf;
    uint32_t elem_size;
    uint16_t offset;
    memcpy(&vtable, header, 8);
    memcpy(&elem_size, header + 0x58, 4);
    memcpy(&buf, header + 0x60, 8);
    if (vtable != blood_gore_field_vtable || elem_size != 4 || buf > UINTPTR_MAX - 0x100) return 0;
    if (!blood_gore_read(buf + 0x1c, &offset, 2) || offset < 0x18 || offset > 0x40) return 0;
    return blood_gore_writable(buf + offset, (size_t)elem_count * 4) ? buf + offset : 0;
}

static int blood_gore_slot_valid(const BloodGoreSlot *s) {
    unsigned char header[0x68];
    uintptr_t name;
    if (s->lost || !blood_gore_read(s->obj, header, sizeof(header))) return 0;
    memcpy(&name, header + 8, 8);
    return name == s->name_addr && blood_gore_value_addr(header, s->elem_count) == s->value_addr;
}

/* Returns 1 and the wanted bits when the slot's feature is active. */
static int blood_gore_desired(const BloodGoreSlot *s, int e, const BloodGoreTargets *t, uint32_t *bits) {
    float v = 0.f;
    int r = s->rule_idx;
    if (r >= 200) {
        if (!t->ai_style) return 0;
        v = ai_style_rules[r - 200].values[t->ai_style];
    } else if (r >= 100) {
        if (!t->ruleset) return 0;
        v = fight_ruleset_rules[r - 100].values[t->ruleset];
    } else if (r >= 0) {
        if (t->level == BLOOD_GORE_NORMAL) return 0;
        v = blood_gore_rules[r].values[t->level];
    } else if (r >= -3) {
        if (!t->no_doc) return 0;
        *bits = r == -3 ? 0u : 1u;
        return 1;
    } else if (r >= -6) {
        if (r == -4 ? t->ref_stop != 2 : t->ref_stop < 1) return 0;
        if (r != -5) { *bits = 1u; return 1; }
        v = t->ref_stop == 2 ? 10.0f : 5.0f;
    } else {
        if (!t->hide_ref) return 0;
        /* Global_RefTransparency inverts stock; OffScreen is 1; ReAppear is 0. */
        *bits = r == -7 ? (s->stock_bits[e] == 0u) : r == -8 ? 1u : 0u;
        return 1;
    }
    memcpy(bits, &v, 4);
    return 1;
}

static BloodGoreTargets blood_gore_targets(void) {
    BloodGoreTargets t = {
        (int)InterlockedCompareExchange(&blood_gore_target, 0, 0),
        (int)InterlockedCompareExchange(&blood_gore_no_doc_target, 0, 0),
        (int)InterlockedCompareExchange(&blood_gore_ref_stop_target, 0, 0),
        (int)InterlockedCompareExchange(&blood_gore_ruleset_target, 0, 0),
        (int)InterlockedCompareExchange(&blood_gore_ai_style_target, 0, 0),
        (int)InterlockedCompareExchange(&blood_gore_hide_ref_target, 0, 0)
    };
    return t;
}

/* Applies the current targets. Returns how many distinct fields are live and
 * adds the number of objects that disappeared since the last call to *lost. */
static int blood_gore_apply_locked(int *lost) {
    BloodGoreTargets t = blood_gore_targets();
    unsigned char live[BLOOD_GORE_FIELD_COUNT] = {0}, applied[BLOOD_GORE_FIELD_COUNT] = {0};
    LONG groups[BLOOD_GROUP_COUNT] = {0};
    int live_count = 0;
    for (int i = 0; i < blood_gore_slot_count; ++i) {
        BloodGoreSlot *s = &blood_gore_slots[i];
        uint32_t current[3] = {0}, wanted[3] = {0};
        size_t bytes = (size_t)s->elem_count * 4;
        if (s->lost) continue;
        if (!blood_gore_slot_valid(s) || !blood_gore_read(s->value_addr, current, bytes)) {
            s->lost = 1;
            ++*lost;
            continue;
        }
        if (!live[s->field]) { live[s->field] = 1; ++live_count; }
        uint32_t probe;
        int active = blood_gore_desired(s, 0, &t, &probe);
        if (!active && !s->modified) continue;
        if (active && !s->modified) memcpy(s->stock_bits, current, bytes);
        for (int e = 0; e < s->elem_count; ++e)
            if (!active) wanted[e] = s->stock_bits[e];
            else blood_gore_desired(s, e, &t, &wanted[e]);
        if (memcmp(current, wanted, bytes) && !blood_gore_write(s->value_addr, wanted, bytes)) continue;
        memcpy(s->written_bits, wanted, bytes);
        s->modified = active;
        if (active) {
            InterlockedExchange(&blood_gore_ever_modified, 1);
            if (!applied[s->field]) { applied[s->field] = 1; ++groups[blood_gore_group(s->rule_idx)]; }
        }
    }
    for (int g = 0; g < BLOOD_GROUP_COUNT; ++g) InterlockedExchange(&blood_gore_applied[g], groups[g]);
    return live_count;
}

static int blood_gore_match(const char *name, BloodGoreSlot *out) {
    int field = 0;
    for (int r = 0; r < BLOOD_GORE_RULE_COUNT; ++r, ++field)
        if (!strcmp(name, blood_gore_rules[r].name)) {
            out->field = field; out->rule_idx = r; out->elem_count = name[0] == 'G' ? 3 : 1; return 1;
        }
    for (int r = 0; r < FIGHT_RULESET_RULE_COUNT; ++r, ++field)
        if (!strcmp(name, fight_ruleset_rules[r].name)) {
            out->field = field; out->rule_idx = 100 + r; out->elem_count = 1; return 1;
        }
    for (int r = 0; r < AI_STYLE_RULE_COUNT; ++r, ++field)
        if (!strcmp(name, ai_style_rules[r].name)) {
            out->field = field; out->rule_idx = 200 + r; out->elem_count = 3; return 1;
        }
    for (int r = 0; r < BLOOD_GORE_SPECIAL_COUNT; ++r, ++field)
        if (!strcmp(name, blood_gore_specials[r].name)) {
            out->field = field; out->rule_idx = blood_gore_specials[r].rule_idx;
            out->elem_count = blood_gore_specials[r].elem_count; return 1;
        }
    return 0;
}

static int blood_gore_read_name(uintptr_t addr, char *out, size_t size) {
    size_t n = size - 1;
    memset(out, 0, size);
    /* A short name can sit at the very end of a readable region. */
    size_t page = 0x1000 - (addr & 0xfff);
    if (blood_gore_read(addr, out, n)) return 1;
    return page < n && blood_gore_read(addr, out, page) && memchr(out, 0, page) != NULL;
}

static int blood_gore_identify(uintptr_t obj, const unsigned char *header, BloodGoreSlot *out) {
    char name[80];
    memset(out, 0, sizeof(*out));
    memcpy(&out->name_addr, header + 8, 8);
    if (!blood_gore_read_name(out->name_addr, name, sizeof(name)) || !blood_gore_match(name, out)) return 0;
    out->obj = obj;
    out->value_addr = blood_gore_value_addr(header, out->elem_count);
    if (!out->value_addr || !blood_gore_read(out->value_addr, out->stock_bits, (size_t)out->elem_count * 4)) return 0;
    if (out->rule_idx >= 0) {
        float first;
        memcpy(&first, out->stock_bits, 4);
        if (!isfinite(first)) return 0;
    }
    return 1;
}

static void blood_gore_publish(BloodGoreSlot *found, int count) {
    int lost = 0;
    AcquireSRWLockExclusive(&blood_gore_lock);
    for (int j = 0; j < blood_gore_slot_count; ++j) {
        const BloodGoreSlot *old = &blood_gore_slots[j];
        int i = 0;
        while (i < count && !(found[i].obj == old->obj && found[i].value_addr == old->value_addr &&
                              found[i].field == old->field)) ++i;
        if (i == count) {
            /* A concurrent heap change can hide a field from one scan. */
            if (count < BLOOD_GORE_MAX_SLOTS && blood_gore_slot_valid(old)) found[count++] = *old;
            continue;
        }
        /* Same address but a value we did not write: a fresh object, so its
         * current value is the stock one. */
        if (old->lost && (!old->modified ||
            memcmp(found[i].stock_bits, old->written_bits, (size_t)old->elem_count * 4))) continue;
        found[i] = *old;
        found[i].lost = 0;
    }
    memcpy(blood_gore_slots, found, (size_t)count * sizeof(*found));
    blood_gore_slot_count = count;
    blood_gore_apply_locked(&lost);
    ReleaseSRWLockExclusive(&blood_gore_lock);
}

static DWORD WINAPI blood_gore_scan_worker(void *unused) {
    (void)unused;
    BloodGoreSlot found[BLOOD_GORE_MAX_SLOTS];
    int count = 0;
    const size_t overlap = 0x68;
    unsigned char *buffer = HeapAlloc(GetProcessHeap(), 0, BLOOD_GORE_CHUNK + overlap);
    uintptr_t addr = BLOOD_GORE_SCAN_BEGIN;
    MEMORY_BASIC_INFORMATION m;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    while (buffer && addr < BLOOD_GORE_SCAN_END && count < BLOOD_GORE_MAX_SLOTS &&
           VirtualQuery((void*)addr, &m, sizeof(m))) {
        uintptr_t end = (uintptr_t)m.BaseAddress + m.RegionSize;
        if (end <= addr) break;
        if (m.State == MEM_COMMIT && (m.Protect & 0xff) == PAGE_READWRITE &&
            !(m.Protect & (PAGE_GUARD | PAGE_NOACCESS)) && m.RegionSize <= 128u * 1024u * 1024u) {
            for (uintptr_t start = addr; start < end && count < BLOOD_GORE_MAX_SLOTS; start += BLOOD_GORE_CHUNK) {
                size_t step = end - start < BLOOD_GORE_CHUNK ? (size_t)(end - start) : BLOOD_GORE_CHUNK;
                size_t bytes = end - start < BLOOD_GORE_CHUNK + overlap ? (size_t)(end - start) : BLOOD_GORE_CHUNK + overlap;
                if (!blood_gore_read(start, buffer, bytes)) continue;
                for (size_t i = 0; i < step && i + overlap <= bytes && count < BLOOD_GORE_MAX_SLOTS; i += 8) {
                    uintptr_t vtable;
                    if (start + i - (uintptr_t)buffer < BLOOD_GORE_CHUNK + overlap) continue; /* Our own copy. */
                    memcpy(&vtable, buffer + i, 8);
                    if (vtable == blood_gore_field_vtable && blood_gore_identify(start + i, buffer + i, &found[count])) ++count;
                }
            }
        }
        addr = end;
    }
    if (buffer) {
        HeapFree(GetProcessHeap(), 0, buffer);
        blood_gore_publish(found, count);
    }
    InterlockedExchange(&blood_gore_scanning, 0);
    return 0;
}

/* Scan scheduling; UI thread only. A field that this game build never creates
 * must not cause endless scans, so the goal drops to what retries could find. */
static int blood_gore_goal = BLOOD_GORE_FIELD_COUNT;
static int blood_gore_retries, blood_gore_was_ready;
static ULONGLONG blood_gore_next_scan;

static int blood_gore_scan_due(int live, int lost, ULONGLONG now) {
    if (lost) { blood_gore_retries = 0; blood_gore_next_scan = now; }
    if (live > blood_gore_goal) blood_gore_goal = live;
    if (live >= blood_gore_goal || now < blood_gore_next_scan) return 0;
    if (live && blood_gore_retries > BLOOD_GORE_MAX_RETRIES) { blood_gore_goal = live; return 0; }
    blood_gore_next_scan = now + (2000ULL << (blood_gore_retries < 4 ? blood_gore_retries : 4));
    ++blood_gore_retries;
    return 1;
}

static void blood_gore_update(int level, int no_doc, int ref_stop, int ruleset, int ai_style, int hide_ref, int write, int scan) {
    if (level < 0 || level >= BLOOD_GORE_COUNT) level = BLOOD_GORE_NORMAL;
    if (ref_stop < 0 || ref_stop > 2) ref_stop = 0;
    if (ruleset < 0 || ruleset > 4) ruleset = 0;
    if (ai_style < 0 || ai_style > 4) ai_style = 0;
    InterlockedExchange(&blood_gore_target, level);
    InterlockedExchange(&blood_gore_no_doc_target, no_doc != 0);
    InterlockedExchange(&blood_gore_ref_stop_target, ref_stop);
    InterlockedExchange(&blood_gore_ruleset_target, ruleset);
    InterlockedExchange(&blood_gore_ai_style_target, ai_style);
    InterlockedExchange(&blood_gore_hide_ref_target, hide_ref != 0);
#if !defined(UFC4_OVERLAY) && !defined(QUIT_MENU_TEST)
    int active = level != BLOOD_GORE_NORMAL || no_doc || ref_stop || ruleset || ai_style || hide_ref, lost = 0;
    if (!write || (!active && !InterlockedCompareExchange(&blood_gore_ever_modified, 0, 0))) return;
    AcquireSRWLockExclusive(&blood_gore_lock);
    int live = blood_gore_apply_locked(&lost);
    ReleaseSRWLockExclusive(&blood_gore_lock);
    /* While a scan runs, leave any loss recorded in the table for the next pass. */
    if (lost) { blood_gore_retries = 0; blood_gore_next_scan = 0; }
    if (!active || !(scan || !live) || InterlockedCompareExchange(&blood_gore_scanning, 0, 0)) return;
    if (blood_gore_scan_due(live, 0, GetTickCount64())) {
        InterlockedExchange(&blood_gore_scanning, 1);
        HANDLE t = CreateThread(NULL, 0, blood_gore_scan_worker, NULL, 0, NULL);
        if (t) CloseHandle(t); else InterlockedExchange(&blood_gore_scanning, 0);
    }
#else
    (void)write; (void)scan; (void)blood_gore_scan_due; (void)blood_gore_apply_locked;
    (void)blood_gore_scan_worker; /* Worker is intentionally disabled in fixture/UFC4 builds. */
#endif
}

static void blood_gore_set(int level, int no_doc, int ref_stop, int ruleset, int ai_style, int hide_ref) {
    blood_gore_update(level, no_doc, ref_stop, ruleset, ai_style, hide_ref, 1, 0);
}

static void blood_gore_tick(int level, int no_doc, int ref_stop, int ruleset, int ai_style, int hide_ref, int fight_ready) {
    if (fight_ready && !blood_gore_was_ready) { blood_gore_retries = 0; blood_gore_next_scan = 0; }
    blood_gore_was_ready = fight_ready != 0;
    blood_gore_update(level, no_doc, ref_stop, ruleset, ai_style, hide_ref, fight_ready, 1);
}

#endif
