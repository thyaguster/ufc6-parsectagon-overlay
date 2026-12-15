#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include "progression_notice.h"
#include "exact_hooks.h"
#ifndef PROGRESSION_NOTICE_TEST
#include "engine_fingerprint.h"
#include "southpaw_input.h"
#endif

/* UFC 6 01.006 global-progression post-fight status response.  The response
   contains showPopup, sourced from this service object's +0xc8 preference.
   The game's own "Don't show again" handler clears precisely this byte. */
#define GUEST_BASE 0x900000000ULL
#define PROGRESSION_STATUS_RVA 0x59c2970ULL
#define PROGRESSION_SERVICE_VTABLE_RVA 0x9c195a8ULL
#define PROGRESSION_POPUP_OFFSET 0xc8ULL

typedef void (__attribute__((sysv_abi)) *ProgressionStatus)(uintptr_t,uintptr_t);
static ProgressionStatus progression_status_original;
static volatile LONG progression_enabled;
static volatile LONG progression_state;
static volatile LONG progression_calls;
static volatile LONG progression_suppressed;
static volatile LONG progression_unmatched;
static const char *progression_last_error;
/* Guest code and service identity observed on UFC 6 01.006 in Southpaw.
   Keep the copied hook entry at 15 bytes, before the RIP-relative load. */
static const unsigned char southpaw_guest_head[]={0x55,0x48,0x89,0xe5,0x41,0x57,0x41,0x56,0x41,0x54,0x53,0x48,0x83,0xec,0x10,0x4c,0x8b,0x25,0x2a,0x59,0x37,0x04,0x49,0x89,0xff,0x49,0x89,0xf6,0x48,0x8d,0x7d,0xd0,0x4c,0x89,0xfe,0x49,0x8b,0x04,0x24,0x48,0x89,0x45,0xd8,0xe8,0x90,0xca,0xef,0xff};
static const uintptr_t southpaw_guest_vtable[]={GUEST_BASE+0x59c3570ULL,GUEST_BASE+0x59c37b0ULL,GUEST_BASE+0x59c3a10ULL,GUEST_BASE+0x58c0370ULL};
static int verified_southpaw_guest(void){
    unsigned char head[sizeof(southpaw_guest_head)];uintptr_t table[4];SIZE_T got;
    return ReadProcessMemory(GetCurrentProcess(),(void*)(GUEST_BASE+PROGRESSION_STATUS_RVA),head,sizeof(head),&got)&&got==sizeof(head)&&!memcmp(head,southpaw_guest_head,sizeof(head))&&
        ReadProcessMemory(GetCurrentProcess(),(void*)(GUEST_BASE+PROGRESSION_SERVICE_VTABLE_RVA),table,sizeof(table),&got)&&got==sizeof(table)&&!memcmp(table,southpaw_guest_vtable,sizeof(table));
}

int progression_notice_prime_engine(void){
    /* Controller hooks replace the new engine's verified signature. Cache the
       fingerprint in this translation unit before those hooks are installed. */
    int profile=engine_fingerprint();
    return profile==1||profile==2||profile==3||profile==4||southpaw_input_is_host();
}

static void __attribute__((sysv_abi)) progression_status(uintptr_t service,uintptr_t response){
    InterlockedIncrement(&progression_calls);
    uintptr_t vtable=0;
    if(InterlockedCompareExchange(&progression_enabled,0,0)){
      if(ReadProcessMemory(GetCurrentProcess(),(const void*)service,&vtable,sizeof(vtable),NULL)&&
         vtable==GUEST_BASE+PROGRESSION_SERVICE_VTABLE_RVA){
        /* This callback is the producer of showPopup; a single-byte store is
           sufficient here and matches the game's own native handler. */
        *(volatile unsigned char*)(service+PROGRESSION_POPUP_OFFSET)=0;
        InterlockedIncrement(&progression_suppressed);
        InterlockedExchange(&progression_state,1);
      }else InterlockedIncrement(&progression_unmatched);
    }
    progression_status_original(service,response);
}

int progression_notice_prepare(void){
    if(InterlockedCompareExchange(&progression_state,0,0)<0)return 0;
    if(InterlockedCompareExchange(&progression_state,0,0)>0)return 1;
    int profile=engine_fingerprint();int southpaw=southpaw_input_is_host();
    if(profile!=1&&profile!=2&&profile!=3&&profile!=4&&!southpaw){InterlockedExchange(&progression_state,-1);return 0;}
    static const unsigned char head[]={0x55,0x48,0x89,0xe5,0x41,0x57,0x41,0x56,0x41,0x54,0x53,0x48,0x83,0xec,0x10};
    MEMORY_BASIC_INFORMATION memory;
    void *target=(void*)(GUEST_BASE+PROGRESSION_STATUS_RVA);
    /* This service is mapped after the controller hooks during boot. ExactHook
       validates by reading its target, so never call it before the page exists. */
    if(!VirtualQuery(target,&memory,sizeof(memory))||memory.State!=MEM_COMMIT||
       memory.Protect&PAGE_GUARD||!(memory.Protect&(PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY)))return 0;
    if(southpaw&&!verified_southpaw_guest()){
        progression_last_error="Post-fight notice: Southpaw guest signature differs; no hook installed.";return 0;
    }
    ExactHook hook={(unsigned char*)target,(void*)progression_status,(void**)&progression_status_original,head,sizeof(head)};
    const char *error=NULL;
    if(!install_exact_hooks(&hook,1,&error)){
        /* Boot can expose the code page before its threads are stable enough
           for ExactHook's stop-the-world install. Retry on the UI worker. */
        progression_last_error=error;
        return 0;
    }
    progression_last_error=NULL;
    InterlockedExchange(&progression_state,1);
    return 1;
}

void progression_notice_set(int enabled){InterlockedExchange(&progression_enabled,enabled!=0);}
int progression_notice_state(void){return InterlockedCompareExchange(&progression_state,0,0);}
const char *progression_notice_error(void){return progression_last_error;}
void progression_notice_counts(unsigned long *calls,unsigned long *suppressed,unsigned long *unmatched){
    if(calls)*calls=(unsigned long)InterlockedCompareExchange(&progression_calls,0,0);
    if(suppressed)*suppressed=(unsigned long)InterlockedCompareExchange(&progression_suppressed,0,0);
    if(unmatched)*unmatched=(unsigned long)InterlockedCompareExchange(&progression_unmatched,0,0);
}
