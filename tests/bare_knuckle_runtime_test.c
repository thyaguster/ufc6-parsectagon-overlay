/* Exercise the actual asynchronous worker and VirtualQuery scanner in private
 * synthetic guest memory; no game/emulator process is opened. */
#define UFC6_ENGINE_COMPAT_SHARED
#include "../src/bare_knuckle.c"
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include "bare_knuckle_fixture.h"
int engine_fingerprint(void){return 1;}
int southpaw_input_is_host(void){return 0;}
static void wait_worker(void){
    for(unsigned i=0;i<10000&&InterlockedCompareExchange(&busy,0,0);++i)Sleep(1);
    assert(!InterlockedCompareExchange(&busy,0,0));
}
int main(void){
    unsigned char *mem=VirtualAlloc((void*)0x1000200000ULL,BARE_CHUNK*2,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);assert(mem==(void*)0x1000200000ULL);
    Fixture *f[3]={(Fixture*)(mem+BARE_CHUNK-0x40),(Fixture*)(mem+BARE_CHUNK+0x2000),(Fixture*)(mem+BARE_CHUNK+0x4000)};
    for(int i=0;i<3;++i)init(f[i],i);
    bare_knuckle_tick(0,0);wait_worker();
    assert(bare_knuckle_state()==BARE_OFF&&cached_count==3&&!owned_count);
    assert((uint32_t)f[0]->code[0]==0x004000c6); /* Off discovers without changing fighters. */
    bare_knuckle_tick(1,1);assert(!busy&&!owned_count); /* Never scan/write in a fight. */
    bare_knuckle_tick(1,0);assert(!busy&&bare_knuckle_state()==BARE_READY&&owned_count==3);
    assert((uint32_t)f[0]->code[0]==0x008000c3); /* Header crossed a scan chunk boundary. */
    bare_knuckle_tick(1,0);assert(!busy); /* Valid cache does not restart a scan. */
    bare_knuckle_tick(0,1);assert(!busy&&owned_count==3); /* Restore waits for menus too. */
    bare_knuckle_tick(0,0);wait_worker();assert(bare_knuckle_state()==BARE_OFF&&!owned_count);
    assert((uint32_t)f[0]->code[0]==0x004000c6);
    /* A scan interrupted by selection must retry on returning to menus,
     * even if its previous retry deadline has not expired. */
    cached_count=0;InterlockedExchange(&requested,1);
    InterlockedExchange(&in_fight,1);bare_worker(NULL);
    assert(bare_knuckle_state()==BARE_WAITING&&!owned_count);
    assert((uint32_t)f[0]->code[0]==0x004000c6);
    previous_fight=1;retry_at=GetTickCount64()+60000;
    bare_knuckle_tick(1,0);wait_worker();
    assert(bare_knuckle_state()==BARE_READY&&owned_count==3);
    bare_knuckle_tick(0,0);retry_at=0;bare_knuckle_tick(0,0);wait_worker();
    assert(!owned_count&&bare_knuckle_state()==BARE_OFF);
    bare_knuckle_tick(1,0);wait_worker();assert(bare_knuckle_state()==BARE_READY);
    init(f[0],0);check_at=0;retry_at=0;
    bare_knuckle_tick(1,0);wait_worker();assert(bare_knuckle_state()==BARE_READY);
    assert((uint32_t)f[0]->code[0]==0x008000c3);
    bare_knuckle_tick(0,0);retry_at=0;bare_knuckle_tick(0,0);wait_worker();assert(!owned_count);
    put32(f[1]->code,0xdeadbeef);
    bare_knuckle_tick(1,0);wait_worker();assert(bare_knuckle_state()==BARE_CONFLICT&&!owned_count);
    assert((uint32_t)f[0]->code[0]==0x004000c6); /* Failed set never partially applies. */
    bare_knuckle_tick(0,0);assert(bare_knuckle_state()==BARE_OFF);
    assert(VirtualFree(mem,0,MEM_RELEASE));
    puts("PASS: read-only Off discovery, immediate warm-cache activation, native asynchronous Lua scan, chunk boundary, menu/fight gating, cached readiness, refresh, preset disable and conflict rejection.");return 0;
}
