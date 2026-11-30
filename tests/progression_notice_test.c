#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
static int host,profile=-1,installs,forwarded;
static int engine_fingerprint(void){return profile;}
static int southpaw_input_is_host(void){return host;}
#define PROGRESSION_NOTICE_TEST
#include "../src/progression_notice.c"
static void __attribute__((sysv_abi)) original(uintptr_t service,uintptr_t response){(void)service;assert(response==123);++forwarded;}
int install_exact_hooks(ExactHook *hooks,size_t count,const char **error){
    assert(count==1&&hooks[0].length==15);
    assert(!memcmp(hooks[0].target,hooks[0].expected,15));
    *hooks[0].original=(void*)original;*error=NULL;++installs;return 1;
}
int main(void){
    unsigned char *code=VirtualAlloc((void*)0x9059c0000ULL,65536,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE);
    unsigned char *table=VirtualAlloc((void*)0x909c10000ULL,65536,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    assert(code==(void*)0x9059c0000ULL&&table==(void*)0x909c10000ULL);
    unsigned char *target=(void*)(GUEST_BASE+PROGRESSION_STATUS_RVA);
    uintptr_t *vtable=(void*)(GUEST_BASE+PROGRESSION_SERVICE_VTABLE_RVA);
    memcpy(target,southpaw_guest_head,sizeof(southpaw_guest_head));memcpy(vtable,southpaw_guest_vtable,sizeof(southpaw_guest_vtable));
    assert(!progression_notice_prime_engine()&&!progression_notice_prepare()&&!installs);
    host=1;progression_state=0;assert(progression_notice_prime_engine());
    target[20]^=1;assert(!progression_notice_prepare()&&!installs);target[20]^=1;
    vtable[2]^=1;assert(!progression_notice_prepare()&&!installs);vtable[2]^=1;
    assert(progression_notice_prepare()&&installs==1&&progression_notice_prepare()&&installs==1);
    struct {uintptr_t vtable;unsigned char fields[0xc8];} service={.vtable=GUEST_BASE+PROGRESSION_SERVICE_VTABLE_RVA};
    unsigned char *show=(unsigned char*)&service+0xc8;*show=1;
    progression_notice_set(0);progression_status((uintptr_t)&service,123);assert(*show==1);
    progression_notice_set(1);progression_status((uintptr_t)&service,123);assert(*show==0);
    service.vtable=0;*show=1;progression_status((uintptr_t)&service,123);assert(*show==1);
    assert(forwarded==3&&progression_suppressed==1&&progression_unmatched==1);
    VirtualFree(code,0,MEM_RELEASE);VirtualFree(table,0,MEM_RELEASE);
    puts("PASS: Southpaw guest signature/vtable validation, foreign-byte rejection, 15-byte hook boundary, notice suppression On/Off, foreign service pass-through and original callback forwarding.");
    return 0;
}
