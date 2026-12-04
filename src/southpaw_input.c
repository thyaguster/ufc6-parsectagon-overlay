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
static unsigned char *find_nid_callback(unsigned char *text,size_t text_size,const unsigned char *nid,size_t nid_len){
    unsigned char *found=NULL;
    if(text_size<nid_len+0x120)return NULL;
    for(size_t i=0;i+nid_len+0x120<=text_size;++i){
        if(text[i]==nid[0]&&!memcmp(text+i,nid,nid_len)){
            if(found)return NULL; /* require unique NID registration */
            found=text+i;
        }
    }
    if(!found)return NULL;
    for(size_t j=nid_len;j+7<=0x120;++j){
        if(found[j]==0x4c&&found[j+1]==0x8d&&found[j+2]==0x05){
            int32_t rel=0;memcpy(&rel,found+j+3,4);
            unsigned char *target=found+j+7+rel;
            if(target>=text&&target+48<=text+text_size)return target;
            return NULL;
        }
    }
    return NULL;
}
int southpaw_input_install(void){
    if(!southpaw_input_is_host())return 0;
    unsigned char *base=(unsigned char*)GetModuleHandleW(NULL);
    const IMAGE_DOS_HEADER *dos=(const IMAGE_DOS_HEADER*)base;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<=0||dos->e_lfanew>0x1000)return -1;
    const IMAGE_NT_HEADERS64 *nt=(const IMAGE_NT_HEADERS64*)(base+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE||nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64)return -1;
    /* Position-independent prologues before any RIP-relative operand:
     * state (17 bytes): push rbp; push r15..r12; push rbx; sub rsp, 0x88
     * read  (15 bytes): push rbp; push r15..r12; push rbx; mov eax, 0x1648 */
    static const unsigned char state_pro[]={0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x53,0x48,0x81,0xec,0x88,0,0,0};
    static const unsigned char state_tail[]={0x48,0x8d,0xac,0x24,0x80,0,0,0,0x48,0xc7,0x45,0,0xfe,0xff,0xff,0xff};
    static const unsigned char read_pro[]={0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x53,0xb8,0x48,0x16,0,0};
    static const unsigned char read_tail[]={0x48,0x29,0xc4,0x48,0x8d,0xac,0x24,0x80,0,0,0,0x48,0xc7,0x85,0xc0,0x15,0,0,0xfe,0xff,0xff,0xff};
    static const unsigned char state_nid[]={0x48,0xb8,'Y','n','d','g','X','q','Q','V'};
    static const unsigned char read_nid[]={0x48,0xb8,'q','1','c','H','N','f','G','y'};
    unsigned char *text=NULL;size_t text_size=0;
    const IMAGE_SECTION_HEADER *sec=IMAGE_FIRST_SECTION(nt);
    for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i){
        if(!memcmp(sec[i].Name,".text",5)&&(sec[i].Characteristics&IMAGE_SCN_MEM_EXECUTE)){
            text=base+sec[i].VirtualAddress;
            text_size=sec[i].Misc.VirtualSize;
            break;
        }
    }
    if(!text||text_size<0x1000)return -1;
    unsigned char *state_fn=find_nid_callback(text,text_size,state_nid,sizeof(state_nid));
    unsigned char *read_fn=find_nid_callback(text,text_size,read_nid,sizeof(read_nid));
    if(!state_fn||!read_fn)return -1;
    if(memcmp(state_fn,state_pro,sizeof(state_pro))||memcmp(state_fn+17,state_tail,sizeof(state_tail))||
       memcmp(read_fn,read_pro,sizeof(read_pro))||read_fn[15]!=0xe8||memcmp(read_fn+20,read_tail,sizeof(read_tail)))return -1;
    ExactHook hooks[]={
        {state_fn,captured_state,(void**)&original_state,state_pro,sizeof(state_pro)},
        {read_fn,captured_read,(void**)&original_read,read_pro,sizeof(read_pro)}
    };
    const char *error=NULL;
    return install_exact_hooks(hooks,2,&error)?1:-1;
}
#ifdef SOUTHPAW_INPUT_TEST
void southpaw_input_test_originals(SouthpawReadState state,SouthpawRead read){original_state=state;original_read=read;}
int southpaw_input_test_state(int handle,void *data){return captured_state(handle,data);}
int southpaw_input_test_read(int handle,void *data,int count){return captured_read(handle,data,count);}
#endif
