#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include <stdio.h>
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
static const unsigned char state_nid[]={0x48,0xb8,'Y','n','d','g','X','q','Q','V'};
static const unsigned char read_nid[]={0x48,0xb8,'q','1','c','H','N','f','G','y'};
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
/* Both pad functions and how much of each start the trampoline must copy. Two known layouts:
 * 0.4.11 and older: both starts are position independent.
 * 0.4.12:           the state function loads a global inside the first 14 bytes (see exact_hooks.h).
 * Packets have the same 120-byte layout in both. */
typedef struct {unsigned char *state,*read;size_t state_len,read_len;} SouthpawPad;
static int find_pad(unsigned char *text,size_t text_size,SouthpawPad *pad){
    /* push rbp; push r15..r12; push rbx; sub rsp,0x88; lea rbp,[rsp+0x80]; mov qword [rbp],-2 */
    static const unsigned char state_old[]={0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x53,0x48,0x81,0xec,0x88,0,0,0,
        0x48,0x8d,0xac,0x24,0x80,0,0,0,0x48,0xc7,0x45,0,0xfe,0xff,0xff,0xff};
    /* push rbp; push r15; push r14; push rbx; sub rsp,0x88; mov rax,[rip+x] | test rax,rax; jne */
    static const unsigned char state_new[]={0x55,0x41,0x57,0x41,0x56,0x53,0x48,0x81,0xec,0x88,0,0,0,0x48,0x8b,0x05};
    static const unsigned char state_new_tail[]={0x48,0x85,0xc0,0x0f,0x85};
    /* push rbp; push r15..r12; push rbx; mov eax,frame | call stack probe | sub rsp,rax ... */
    static const unsigned char read_old[]={0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x53,0xb8,0x48,0x16,0,0,0xe8};
    static const unsigned char read_old_tail[]={0x48,0x29,0xc4,0x48,0x8d,0xac,0x24,0x80,0,0,0,0x48,0xc7,0x85,0xc0,0x15,0,0,0xfe,0xff,0xff,0xff};
    static const unsigned char read_new[]={0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x53,0xb8,0x38,0x16,0,0,0xe8};
    static const unsigned char read_new_tail[]={0x48,0x29,0xc4,0x41,0x89,0xd6,0x48,0x8b,0x05};
    unsigned char *state=find_nid_callback(text,text_size,state_nid,sizeof(state_nid));
    unsigned char *read=find_nid_callback(text,text_size,read_nid,sizeof(read_nid));
    if(!state||!read)return 0;
    if(!memcmp(state,state_old,sizeof(state_old))&&!memcmp(read,read_old,sizeof(read_old))&&!memcmp(read+20,read_old_tail,sizeof(read_old_tail)))
        *pad=(SouthpawPad){state,read,17,15};
    else if(!memcmp(state,state_new,sizeof(state_new))&&!memcmp(state+20,state_new_tail,sizeof(state_new_tail))&&
            !memcmp(read,read_new,sizeof(read_new))&&!memcmp(read+20,read_new_tail,sizeof(read_new_tail)))
        *pad=(SouthpawPad){state,read,20,15};
    else return 0;
    return 1;
}
static unsigned char *host_text(size_t *size){
    unsigned char *base=(unsigned char*)GetModuleHandleW(NULL);
    const IMAGE_DOS_HEADER *dos=(const IMAGE_DOS_HEADER*)base;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<=0||dos->e_lfanew>0x1000)return NULL;
    const IMAGE_NT_HEADERS64 *nt=(const IMAGE_NT_HEADERS64*)(base+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE||nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64)return NULL;
    const IMAGE_SECTION_HEADER *sec=IMAGE_FIRST_SECTION(nt);
    for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i)
        if(!memcmp(sec[i].Name,".text",5)&&(sec[i].Characteristics&IMAGE_SCN_MEM_EXECUTE)){
            *size=sec[i].Misc.VirtualSize;return base+sec[i].VirtualAddress;
        }
    return NULL;
}
static void describe_pad(const char *name,unsigned char *text,size_t size,const unsigned char *nid,size_t nid_len,void (*line)(const char *)){
    char out[300];unsigned registrations=0;
    for(size_t i=0;i+nid_len<=size;++i)if(text[i]==nid[0]&&!memcmp(text+i,nid,nid_len))++registrations;
    unsigned char *start=find_nid_callback(text,size,nid,nid_len);
    if(!start){snprintf(out,sizeof(out),"%s: registrations=%u (1 expected), function not found",name,registrations);line(out);return;}
    int used=snprintf(out,sizeof(out),"%s: registrations=%u text offset=0x%llx starts",name,registrations,(unsigned long long)(start-text));
    for(int i=0;i<48;++i)used+=snprintf(out+used,sizeof(out)-(size_t)used," %02x",start[i]);
    line(out);
}
void southpaw_input_describe(void (*line)(const char *)){
    size_t size=0;unsigned char *text=host_text(&size);
    if(!text||size<0x1000){line("no usable .text section");return;}
    describe_pad("pad state",text,size,state_nid,sizeof(state_nid),line);
    describe_pad("pad read",text,size,read_nid,sizeof(read_nid),line);
}
int southpaw_input_install(void){
    if(!southpaw_input_is_host())return 0;
    size_t text_size=0;unsigned char *text=host_text(&text_size);
    SouthpawPad pad;
    if(!text||text_size<0x1000||!find_pad(text,text_size,&pad))return -1;
    unsigned char state_start[32],read_start[32];
    memcpy(state_start,pad.state,pad.state_len);memcpy(read_start,pad.read,pad.read_len);
    ExactHook hooks[]={
        {pad.state,captured_state,(void**)&original_state,state_start,pad.state_len},
        {pad.read,captured_read,(void**)&original_read,read_start,pad.read_len}
    };
    const char *error=NULL;
    return install_exact_hooks(hooks,2,&error)?1:-1;
}
#ifdef SOUTHPAW_INPUT_TEST
void southpaw_input_test_originals(SouthpawReadState state,SouthpawRead read){original_state=state;original_read=read;}
int southpaw_input_test_state(int handle,void *data){return captured_state(handle,data);}
int southpaw_input_test_read(int handle,void *data,int count){return captured_read(handle,data,count);}
int southpaw_input_test_find(void *text,size_t size,size_t *state,size_t *read){
    SouthpawPad pad;if(!find_pad(text,size,&pad))return 0;
    *state=(size_t)(pad.state-(unsigned char*)text);*read=(size_t)(pad.read-(unsigned char*)text);return (int)pad.state_len;
}
#endif
