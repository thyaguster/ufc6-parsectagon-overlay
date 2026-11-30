#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include "exact_hooks.h"
#include "southpaw_input.h"

typedef int (__attribute__((sysv_abi)) *ReadState)(int,void*);
typedef int (__attribute__((sysv_abi)) *Read)(int,void*,int);
static ReadState original_state;
static Read original_read;
static volatile LONG blocked;
static volatile LONG masks;
/* d7101de8: PadData is 120 bytes. Preserve connection, time and reserved data. */
static void neutralize_packet(void *packet){
    unsigned char *p=packet;
    memset(p,0,4);memset(p+4,128,4);memset(p+8,0,2);
    memset(p+12,0,40);float identity=1.f;memcpy(p+24,&identity,4);
    p[52]=0; /* no touches */
    InterlockedIncrement(&masks);
}
static int __attribute__((sysv_abi)) captured_state(int handle,void *packet){
    int capture=InterlockedCompareExchange(&blocked,0,0)!=0;
    int result=original_state(handle,packet);
    if(capture&&result==0&&packet)neutralize_packet(packet);
    return result;
}
static int __attribute__((sysv_abi)) captured_read(int handle,void *packets,int count){
    int capture=InterlockedCompareExchange(&blocked,0,0)!=0;
    int result=original_read(handle,packets,count);
    if(capture&&packets&&count>=1&&count<=64&&result>0&&result<=count)
        for(int i=0;i<result;++i)neutralize_packet((unsigned char*)packets+(size_t)i*120);
    return result;
}
void southpaw_input_block(int enabled){InterlockedExchange(&blocked,enabled!=0);}
uint32_t southpaw_input_masks(void){return (uint32_t)InterlockedCompareExchange(&masks,0,0);}
int southpaw_input_is_host(void){
    wchar_t path[MAX_PATH];if(!GetModuleFileNameW(NULL,path,MAX_PATH))return 0;
    const wchar_t *leaf=wcsrchr(path,L'\\');leaf=leaf?leaf+1:path;
    return !lstrcmpiW(leaf,L"southpaw.exe");
}
int southpaw_input_install(void){
    if(!southpaw_input_is_host())return 0;
    unsigned char *base=(unsigned char*)GetModuleHandleW(NULL);
    const IMAGE_DOS_HEADER *dos=(const IMAGE_DOS_HEADER*)base;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<=0||dos->e_lfanew>0x1000)return -1;
    const IMAGE_NT_HEADERS64 *nt=(const IMAGE_NT_HEADERS64*)(base+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE||nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64||
       nt->OptionalHeader.SizeOfImage!=0x41ee000||nt->FileHeader.TimeDateStamp!=0x6b06aba4)return -1;
    static const unsigned char state[]={0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x53,0x48,0x81,0xec,0x88,0,0,0,0x48,0x8d,0xac,0x24,0x80,0,0,0,0x48,0xc7,0x45,0,0xfe,0xff,0xff,0xff,0x48,0x8b,0x05,0,0x7b,0x6a,0x02,0x48,0x85,0xc0,0x0f,0x85,0xf5,0,0};
    static const unsigned char read[]={0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x53,0xb8,0x48,0x16,0,0,0xe8,0xac,0x4e,0x0f,0x01,0x48,0x29,0xc4,0x48,0x8d,0xac,0x24,0x80,0,0,0,0x48,0xc7,0x85,0xc0,0x15,0,0,0xfe,0xff,0xff,0xff,0x89,0xd3,0x48,0x8b,0x05,0x65};
    /* NID registrations resolve these exact SysV callbacks. Their copied
     * entries end at complete instructions, before any RIP-relative operand. */
    static const unsigned char state_nid[]={0x48,0xb8,'Y','n','d','g','X','q','Q','V'};
    static const unsigned char read_nid[]={0x48,0xb8,'q','1','c','H','N','f','G','y'};
    static const unsigned char state_ref[]={0x4c,0x8d,0x05,0xee,0x8c,0xee,0xff};
    static const unsigned char read_ref[]={0x4c,0x8d,0x05,0x66,0x9c,0xee,0xff};
    if(memcmp(base+0x6481e0,state,sizeof(state))||memcmp(base+0x649270,read,sizeof(read))||
       memcmp(base+0x75f45e,state_nid,sizeof(state_nid))||memcmp(base+0x75f57d,read_nid,sizeof(read_nid))||
       memcmp(base+0x75f4eb,state_ref,sizeof(state_ref))||memcmp(base+0x75f603,read_ref,sizeof(read_ref)))return -1;
    ExactHook hooks[]={
        {base+0x6481e0,captured_state,(void**)&original_state,state,17},
        {base+0x649270,captured_read,(void**)&original_read,read,15}
    };
    const char *error=NULL;
    return install_exact_hooks(hooks,2,&error)?1:-1;
}
#ifdef SOUTHPAW_INPUT_TEST
void southpaw_input_test_originals(SouthpawReadState state,SouthpawRead read){original_state=state;original_read=read;}
int southpaw_input_test_state(int handle,void *data){return captured_state(handle,data);}
int southpaw_input_test_read(int handle,void *data,int count){return captured_read(handle,data,count);}
#endif
