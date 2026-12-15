#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include "bare_knuckle.h"
#if !defined(BARE_KNUCKLE_TEST) && !defined(QUIT_MENU_TEST)
#include "engine_fingerprint.h"
#include "southpaw_input.h"
#endif

/* Verified fighter.lua 01.006 assembly functions. These are interpreter data,
 * not executable hooks. Every pointer is rediscovered and checked before use. */
enum { BARE_MAX=48, BARE_CHUNK=1024*1024 };
typedef struct {
    uintptr_t proto,code,address;
    int kind;
    unsigned size;
    uint64_t original,replacement;
} BarePatch;
static BarePatch owned[BARE_MAX];
static int owned_count;
/* Discovered while Off too, so selecting On need not wait for a heap scan.
 * Every cached identity and instruction value is revalidated before writing. */
static BarePatch cached[BARE_MAX];
static int cached_count;
static volatile LONG requested,in_fight,busy,state,revision;
static ULONGLONG retry_at,check_at;
static int previous_fight;

static int bare_read(uintptr_t address,void *out,size_t size){
    SIZE_T got=0;
    return address&&ReadProcessMemory(GetCurrentProcess(),(void*)address,out,size,&got)&&got==size;
}
static uint32_t bare_u32(const unsigned char *p){uint32_t x;memcpy(&x,p,4);return x;}
static uintptr_t bare_ptr(const unsigned char *p){uintptr_t x;memcpy(&x,p,8);return x;}
static int bare_writable(uintptr_t address,size_t size){
    MEMORY_BASIC_INFORMATION m;
    if(!size||address>UINTPTR_MAX-size||!VirtualQuery((void*)address,&m,sizeof(m)))return 0;
    DWORD p=m.Protect&0xff;
    return m.State==MEM_COMMIT&&!(m.Protect&(PAGE_GUARD|PAGE_NOACCESS))&&
        (p==PAGE_READWRITE||p==PAGE_WRITECOPY)&&
        address+size<=(uintptr_t)m.BaseAddress+m.RegionSize;
}
static int bare_identity(uintptr_t proto,int kind,BarePatch *out){
    static const unsigned first[]={1265,1304,1615},last[]={1302,1324,1692},counts[]={99,51,410};
    unsigned char b[0x80];char name[17];uint32_t nocull=0;
    if(kind<0||kind>2||(proto&7)||!bare_read(proto,b,sizeof(b))||b[12]!=9||
       bare_u32(b+0x2c)!=first[kind]||bare_u32(b+0x30)!=last[kind]||
       bare_u32(b+0x1c)!=counts[kind])return 0;
    uintptr_t source=bare_ptr(b+0x70),code=bare_ptr(b+0x40);
    if(!source||source>UINTPTR_MAX-0x20||!bare_read(source+0x20,name,sizeof(name))||
       memcmp(name,"@lua/fighter.lua",16)||name[16]!=0)return 0;
    if(!code||(code&7)||code>UINTPTR_MAX-counts[kind]*4)return 0;
    if(kind==2&&(!bare_read(code+328*4,&nocull,4)||nocull!=(36u|(30u<<6)|(3u<<23)|(2u<<14))))return 0;
    *out=(BarePatch){.proto=proto,.code=code,.address=code+(kind==2?383*4:0),.kind=kind,.size=kind==2?4:8,
        .original=kind==2?(10u|(1u<<6)|(291u<<23)|(31u<<14)):
            ((uint64_t)(7u|(3u<<6)|(3u<<23)|(257u<<14))<<32)|(6u|(3u<<6)|(256u<<14)),
        .replacement=kind==2?(10u|(1u<<6)|(291u<<23)|(30u<<14)):
            ((uint64_t)(38u|(3u<<6)|(2u<<23))<<32)|(3u|(3u<<6)|(1u<<23))};
    return bare_writable(out->address,out->size);
}
static int bare_same(const BarePatch *a,const BarePatch *b){
    return a->proto==b->proto&&a->code==b->code&&a->address==b->address&&a->kind==b->kind;
}
static int bare_value(const BarePatch *p,uint64_t *value){
    *value=0;return bare_read(p->address,value,p->size);
}
static int bare_valid(const BarePatch *p){
    BarePatch live;return bare_identity(p->proto,p->kind,&live)&&bare_same(p,&live);
}
static int bare_cache_valid(void){
    int kinds[3]={0};
    if(!cached_count)return 0;
    for(int i=0;i<cached_count;++i){
        uint64_t value=0;BarePatch *p=cached+i;
        if(!bare_valid(p)||!bare_value(p,&value)||
           (value!=p->original&&value!=p->replacement))return 0;
        ++kinds[p->kind];
    }
    return kinds[0]==kinds[1]&&kinds[1]==kinds[2];
}
static int bare_exchange(const BarePatch *p,uint64_t expected,uint64_t target){
    if(!bare_valid(p))return 0;
    if(p->size==8)return (uint64_t)InterlockedCompareExchange64((volatile LONG64*)p->address,(LONG64)target,(LONG64)expected)==expected;
    return (uint32_t)InterlockedCompareExchange((volatile LONG*)p->address,(LONG)target,(LONG)expected)==(uint32_t)expected;
}
static int bare_is_owned(const BarePatch *p){
    for(int i=0;i<owned_count;++i)if(bare_same(p,owned+i))return 1;
    return 0;
}
/* Expired/replaced Lua prototypes are dropped without touching their old bytes.
 * A live foreign modification is retained as a conflict, never overwritten. */
static int bare_restore(void){
    int left=0;
    for(int i=0;i<owned_count;++i){
        BarePatch p=owned[i];uint64_t value=0;
        if(!bare_valid(&p))continue;
        if(!bare_value(&p,&value)){owned[left++]=p;continue;}
        if(value==p.original)continue;
        if(value!=p.replacement||!bare_exchange(&p,p.replacement,p.original)){owned[left++]=p;continue;}
    }
    owned_count=left;return left==0;
}
static int bare_apply(BarePatch *patches,int count){
    int kinds[3]={0};
    if(count<=0||count>BARE_MAX)return 0;
    for(int i=0;i<count;++i){
        uint64_t value=0;BarePatch *p=patches+i;
        if(!bare_valid(p)||!bare_value(p,&value)||
           (value!=p->original&&!(value==p->replacement&&bare_is_owned(p))))return 0;
        ++kinds[p->kind];
        for(int j=0;j<i;++j)if(p->address==patches[j].address)return 0;
    }
    if(kinds[0]!=kinds[1]||kinds[1]!=kinds[2])return 0;
    /* No stale records are carried to a new scan. Live owned bytes must appear
     * in this complete set; a partial discovery must not lose restoration data. */
    for(int i=0;i<owned_count;++i)if(bare_valid(owned+i)){
        int found=0;for(int j=0;j<count;++j)if(bare_same(owned+i,patches+j))found=1;
        if(!found)return 0;
    }
    BarePatch added[BARE_MAX];int n=0;
    for(int i=0;i<count;++i){
        BarePatch *p=patches+i;
        if(bare_is_owned(p)){
            uint64_t value=0;
            if(bare_value(p,&value)&&value==p->replacement)continue;
        }
        if(!bare_exchange(p,p->original,p->replacement)){
            for(int j=n-1;j>=0;--j)if(!bare_exchange(added+j,added[j].replacement,added[j].original)&&
                bare_valid(added+j)&&!bare_is_owned(added+j)&&owned_count<BARE_MAX)owned[owned_count++]=added[j];
            return 0;
        }
        added[n++]=*p;
    }
    memcpy(owned,patches,(size_t)count*sizeof(*patches));owned_count=count;return 1;
}

#if !defined(BARE_KNUCKLE_TEST) && !defined(QUIT_MENU_TEST)
static DWORD WINAPI bare_worker(void *unused){
    (void)unused;
    SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
    LONG generation=InterlockedCompareExchange(&revision,0,0);
    int enable=InterlockedCompareExchange(&requested,0,0)!=0,result=BARE_WAITING;
    BarePatch found[BARE_MAX];int count=0,overflow=0;
    if(!enable&&owned_count){result=bare_restore()?BARE_OFF:BARE_CONFLICT;goto finish;}
    unsigned char *buffer=HeapAlloc(GetProcessHeap(),0,BARE_CHUNK+0x80);
    if(!buffer){result=BARE_CONFLICT;goto finish;}
    for(uintptr_t address=0x1000000000ULL;address<0x1800000000ULL;){
        if(InterlockedCompareExchange(&revision,0,0)!=generation||InterlockedCompareExchange(&in_fight,0,0))goto scanned;
        MEMORY_BASIC_INFORMATION m;
        if(!VirtualQuery((void*)address,&m,sizeof(m)))break;
        uintptr_t end=(uintptr_t)m.BaseAddress+m.RegionSize;
        if(end<=address)break;
        if(end>0x1800000000ULL)end=0x1800000000ULL;
        if(m.State==MEM_COMMIT&&!(m.Protect&(PAGE_GUARD|PAGE_NOACCESS))&&
           ((m.Protect&0xff)==PAGE_READWRITE||(m.Protect&0xff)==PAGE_WRITECOPY)){
            for(uintptr_t start=address;start<end;){
                if(InterlockedCompareExchange(&revision,0,0)!=generation||InterlockedCompareExchange(&in_fight,0,0))goto scanned;
                size_t step=end-start>BARE_CHUNK?BARE_CHUNK:(size_t)(end-start);
                size_t bytes=end-start>BARE_CHUNK+0x80?BARE_CHUNK+0x80:(size_t)(end-start);
                if(bare_read(start,buffer,bytes))for(size_t i=(8-(start&7))&7;i<step&&i+0x80<=bytes;i+=8){
                    if(buffer[i+12]!=9)continue;
                    unsigned line=bare_u32(buffer+i+0x2c);int kind=line==1265?0:line==1304?1:line==1615?2:-1;
                    if(kind<0)continue;
                    BarePatch p;if(!bare_identity(start+i,kind,&p))continue;
                    if(count==BARE_MAX){overflow=1;goto scanned;}found[count++]=p;
                }
                /* The old per-MiB sleep delayed a multi-GiB scan by seconds,
                 * allowing fighter selection to cancel it before application. */
                start+=step;
                if(((start-address)/BARE_CHUNK)%16==0)Sleep(0);
            }
        }
        address=end;
    }
scanned:
    HeapFree(GetProcessHeap(),0,buffer);
    if(InterlockedCompareExchange(&revision,0,0)!=generation||InterlockedCompareExchange(&in_fight,0,0))goto finish;
    cached_count=0;
    if(!overflow&&count){memcpy(cached,found,(size_t)count*sizeof(*found));cached_count=count;}
    result=overflow?BARE_CONFLICT:!enable?BARE_OFF:!count?BARE_WAITING:bare_apply(found,count)?BARE_READY:BARE_CONFLICT;
finish:
    if(InterlockedCompareExchange(&revision,0,0)!=generation)
        result=InterlockedCompareExchange(&requested,0,0)?BARE_WAITING:BARE_OFF;
    InterlockedExchange(&state,result);InterlockedExchange(&busy,0);return 0;
}
#endif

int bare_knuckle_state(void){return (int)InterlockedCompareExchange(&state,0,0);}
void bare_knuckle_tick(int enable,int fight_ready){
    enable=enable!=0;fight_ready=fight_ready!=0;
    if(InterlockedExchange(&requested,enable)!=enable){InterlockedIncrement(&revision);retry_at=0;}
    InterlockedExchange(&in_fight,fight_ready);
#if !defined(BARE_KNUCKLE_TEST) && !defined(QUIT_MENU_TEST)
    int was_fighting=previous_fight;previous_fight=fight_ready;
    if(fight_ready||InterlockedCompareExchange(&busy,0,0))return;
    int profile=engine_fingerprint();
    if(profile!=1&&profile!=2&&profile!=3&&profile!=4&&!southpaw_input_is_host()){
        InterlockedExchange(&state,enable?BARE_UNSUPPORTED:BARE_OFF);return;
    }
    ULONGLONG now=GetTickCount64();
    if(!enable&&!owned_count&&!was_fighting&&bare_cache_valid()){
        InterlockedExchange(&state,BARE_OFF);return;
    }
    if(enable&&bare_knuckle_state()!=BARE_READY&&bare_cache_valid()){
        InterlockedExchange(&state,bare_apply(cached,cached_count)?BARE_READY:BARE_CONFLICT);
        return;
    }
    if(enable&&bare_knuckle_state()==BARE_READY&&!was_fighting&&now>=check_at){
        check_at=now+1000;int valid=owned_count>0;
        for(int i=0;i<owned_count&&valid;++i){uint64_t v=0;valid=bare_valid(owned+i)&&bare_value(owned+i,&v)&&v==owned[i].replacement;}
        if(valid)return;
        InterlockedExchange(&state,BARE_WAITING);retry_at=0;
    }else if(enable&&bare_knuckle_state()==BARE_READY&&!was_fighting)return;
    /* Returning from selection must retry immediately, not inherit the old
     * ten-second timeout from an interrupted scan. */
    if(!was_fighting&&now<retry_at)return;
    retry_at=now+1000;
    if(InterlockedCompareExchange(&busy,1,0))return;
    InterlockedExchange(&state,enable?BARE_SCANNING:BARE_OFF);
    HANDLE thread=CreateThread(NULL,0,bare_worker,NULL,0,NULL);
    if(thread)CloseHandle(thread);else{InterlockedExchange(&state,BARE_CONFLICT);InterlockedExchange(&busy,0);}
#else
    (void)owned;(void)owned_count;(void)retry_at;(void)check_at;(void)previous_fight;
    (void)busy;
    (void)cached;(void)cached_count;(void)bare_cache_valid;
    (void)bare_apply;(void)bare_restore;
    InterlockedExchange(&state,enable?BARE_WAITING:BARE_OFF);
#endif
}
