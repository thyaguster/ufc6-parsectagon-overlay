#include <stdint.h>
static uintptr_t scan_begin, scan_end;
#define BLOOD_GORE_SCAN_BEGIN scan_begin
#define BLOOD_GORE_SCAN_END scan_end
#include "../src/blood_gore_mod.h"
#undef NDEBUG
#include <assert.h>
#include <stdio.h>

/* One page per fake field so single objects can be decommitted. */
typedef struct { unsigned char header[0x68]; char name[0x98]; unsigned char data[0x40]; } Field;
static unsigned char *heap;
static const size_t page = 0x1000;

static Field *field(int i) { return (Field*)(heap + (size_t)i * page); }
static float *value(int i) { return (float*)(field(i)->data + 0x20); }
static const char *field_name(int i) {
    if (i < BLOOD_GORE_RULE_COUNT) return blood_gore_rules[i].name;
    i -= BLOOD_GORE_RULE_COUNT;
    if (i < FIGHT_RULESET_RULE_COUNT) return fight_ruleset_rules[i].name;
    i -= FIGHT_RULESET_RULE_COUNT;
    if (i < AI_STYLE_RULE_COUNT) return ai_style_rules[i].name;
    return blood_gore_specials[i - AI_STYLE_RULE_COUNT].name;
}
static void create(int i, float stock) {
    assert(VirtualAlloc(field(i), page, MEM_COMMIT, PAGE_READWRITE));
    Field *f = field(i);
    memset(f, 0, sizeof(*f));
    uintptr_t name = (uintptr_t)f->name, data = (uintptr_t)f->data;
    uint32_t size = 4; uint16_t offset = 0x20;
    strcpy(f->name, field_name(i));
    memcpy(f->header, &blood_gore_field_vtable, 8); memcpy(f->header + 8, &name, 8);
    memcpy(f->header + 0x58, &size, 4); memcpy(f->header + 0x60, &data, 8);
    memcpy(f->data + 0x1c, &offset, 2);
    for (int e = 0; e < 3; ++e) value(i)[e] = stock;
}
static void destroy(int i) { assert(VirtualFree(field(i), page, MEM_DECOMMIT)); }
static void wait_scan(void) { while (InterlockedCompareExchange(&blood_gore_scanning, 0, 0)) Sleep(1); }
static void tick(int gore) { blood_gore_tick(gore, 0, 0, 0, 0, 0, 1); wait_scan(); }

static volatile LONG churn_stop;
static DWORD WINAPI churn(void *unused) {
    (void)unused;
    while (!InterlockedCompareExchange(&churn_stop, 0, 0)) {
        unsigned char *p = heap + 100 * page;
        if (VirtualAlloc(p, 64 * page, MEM_COMMIT, PAGE_READWRITE)) VirtualFree(p, 64 * page, MEM_DECOMMIT);
    }
    return 0;
}

int main(void) {
    const int n = BLOOD_GORE_FIELD_COUNT;
    assert(n < 100);
    heap = VirtualAlloc(NULL, 256 * page, MEM_RESERVE, PAGE_READWRITE); assert(heap);
    scan_begin = (uintptr_t)heap; scan_end = scan_begin + 256 * page;
    int total = 0;
    for (int g = 0; g < BLOOD_GROUP_COUNT; ++g) total += blood_gore_group_total(g);
    assert(total == n);

    for (int i = 0; i < n; ++i) create(i, 0.5f);
    blood_gore_set(BLOOD_GORE_BRUTAL, 0, 0, 0, 0, 0); wait_scan(); /* Menu change with an empty cache. */
    assert(blood_gore_slot_count == n && value(0)[0] == blood_gore_rules[0].values[BLOOD_GORE_BRUTAL]);
    tick(BLOOD_GORE_BRUTAL);
    assert(blood_gore_slot_count == n && blood_gore_applied[BLOOD_GROUP_GORE] == BLOOD_GORE_RULE_COUNT);
    for (int i = 0; i < BLOOD_GORE_RULE_COUNT; ++i) assert(value(i)[0] == blood_gore_rules[i].values[BLOOD_GORE_BRUTAL]);
    assert(value(BLOOD_GORE_RULE_COUNT)[0] == 0.5f); /* Inactive groups stay stock. */

    /* Recreating only some fields must be noticed while the others stay live. */
    destroy(3); destroy(7);
    blood_gore_tick(BLOOD_GORE_BRUTAL, 0, 0, 0, 0, 0, 1);
    wait_scan();
    create(3, 0.25f); create(7, 0.25f);
    blood_gore_next_scan = 0; tick(BLOOD_GORE_BRUTAL);
    assert(value(3)[0] == blood_gore_rules[3].values[BLOOD_GORE_BRUTAL]);
    assert(value(7)[0] == blood_gore_rules[7].values[BLOOD_GORE_BRUTAL]);
    assert(blood_gore_applied[BLOOD_GROUP_GORE] == BLOOD_GORE_RULE_COUNT);

    /* Normal restores each object's own stock value. */
    tick(BLOOD_GORE_NORMAL);
    assert(value(0)[0] == 0.5f && value(3)[0] == 0.25f && value(7)[0] == 0.25f);
    assert(!blood_gore_applied[BLOOD_GROUP_GORE]);

    /* A temporarily invisible object keeps its stock value, not our override. */
    tick(BLOOD_GORE_HEAVY);
    uintptr_t vtable = 0; memcpy(field(5)->header, &vtable, 8);
    blood_gore_tick(BLOOD_GORE_HEAVY, 0, 0, 0, 0, 0, 0);
    AcquireSRWLockExclusive(&blood_gore_lock); int lost = 0; blood_gore_apply_locked(&lost); ReleaseSRWLockExclusive(&blood_gore_lock);
    assert(lost == 1);
    memcpy(field(5)->header, &blood_gore_field_vtable, 8);
    tick(BLOOD_GORE_HEAVY); tick(BLOOD_GORE_NORMAL);
    assert(value(5)[0] == 0.5f);

    /* Integer features, including the two names sharing one rule. */
    blood_gore_tick(2, 1, 2, 1, 1, 1, 1); wait_scan();
    for (int g = 1; g < BLOOD_GROUP_COUNT; ++g) assert(blood_gore_applied[g] == blood_gore_group_total(g));
    tick(BLOOD_GORE_NORMAL);
    for (int i = 0; i < n; ++i) assert(value(i)[0] == (i == 3 || i == 7 ? 0.25f : 0.5f));

    /* A field the game never creates: bounded retries, then the goal adapts. */
    destroy(2);
    int scans = 0; ULONGLONG now = 1000000;
    blood_gore_goal = n; blood_gore_retries = 0; blood_gore_next_scan = 0;
    for (int i = 0; i < 1000; ++i, now += 1000) scans += blood_gore_scan_due(n - 1, 0, now);
    assert(scans == BLOOD_GORE_MAX_RETRIES + 1 && blood_gore_goal == n - 1);
    assert(blood_gore_scan_due(n - 2, 1, now)); /* A later loss still rescans. */

    /* Memory disappearing under the scanner must never fault. */
    HANDLE thread = CreateThread(NULL, 0, churn, NULL, 0, NULL); assert(thread);
    for (int i = 0; i < 200; ++i) blood_gore_scan_worker(NULL);
    InterlockedExchange(&churn_stop, 1); WaitForSingleObject(thread, INFINITE); CloseHandle(thread);
    assert(blood_gore_slot_count == n - 1);
    puts("PASS: gore/ruleset apply, partial recreation, stock restore, bounded rescans and concurrent decommit.");
    return 0;
}
