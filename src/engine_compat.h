#ifndef UFC6_ENGINE_COMPAT_H
#define UFC6_ENGINE_COMPAT_H
#include "kyty_fork.h"
#if defined(UFC6_ENGINE_COMPAT_SHARED) && !defined(UFC6_ENGINE_COMPAT_IMPL)
int engine_fingerprint(void);
uintptr_t engine_new_button_rva(void);
EngineKytyLayout engine_kyty_layout(void);
EngineKytyLayout engine_pro_layout(void);
#else
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>

/* A new file hash is acceptable only when the controller callback layout is
 * still uniquely recognizable. Every hook also verifies its exact bytes. */
static INIT_ONCE engine_identity_once=INIT_ONCE_STATIC_INIT;
static int engine_identity_profile;
static uintptr_t engine_identity_button_rva;
static EngineKytyLayout engine_identity_kyty;
static EngineKytyLayout engine_identity_pro;
/* Player objects of the PS5 Pro builds before PORTHEON 7.5, whose routing function the search below does not know. */
#define ENGINE_PRO_LEGACY_FIRST 0x2cc1780
#define ENGINE_PRO_LEGACY_SECOND 0x2cc1788
#define ENGINE_PRO_LEGACY_SECOND_ID 0x1a7a198

/* How the controller functions of each supported engine start. */
static const BYTE engine_original_button[]={0x55,0x41,0x56,0x56,0x57,0x53,0x48,0x81,0xec,0xd0,0,0,0,0x48,0x8d,0xac,0x24,0x80,0,0,0};
static const BYTE engine_original_axis[]={0x55,0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xec,0xd0,0,0,0,0x48,0x8d,0xac,0x24,0x80,0,0,0};
static const BYTE engine_original_disconnect[]={0x55,0x56,0x57,0x48,0x83,0xec,0x30,0x48,0x8d,0x6c,0x24,0x30,0x48,0xc7,0x45,0xf8,0xfe,0xff,0xff,0xff};
static const BYTE engine_parsec_start_button[]={0xe9,0x56,0x40,0x99,0x02};
static const BYTE engine_parsec_start_axis[]={0xe9,0x17,0x3e,0x99,0x02};
static const BYTE engine_parsec_start_disconnect[]={0xe9,0xb0,0x41,0x99,0x02};
static const BYTE engine_pro_button[]={0x55,0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x48,0x81,0xec,0xc8,0,0,0};
static const BYTE engine_pro_axis[]={0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xec,0xc8,0,0,0};
static const BYTE engine_pro_disconnect[]={0x55,0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xec,0x20,0x48,0x8d,0x6c,0x24,0x20};
static const BYTE engine_kyty_button[]={0x55,0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x48,0x81,0xec,0xd8,0,0,0,0x48,0x8d,0xac,0x24,0x80,0,0,0};
static const BYTE engine_kyty_axis[]={0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xec,0xd8,0,0,0,0x48,0x8d,0xac,0x24,0x80,0,0,0};
static const BYTE engine_kyty_disconnect[]={0x55,0x56,0x57,0x48,0x83,0xec,0x30,0x48,0x8d,0x6c,0x24,0x30,0x48,0xc7,0x45,0xf8,0xfe,0xff,0xff,0xff};

/* Finds the one disconnect / button / axis group in a block of code. Offsets are relative to it.
 * Returns the number of groups, so anything but 1 means "not recognized". */
static unsigned engine_kyty_scan(const BYTE *code,size_t size,EngineKytyLayout *out){
    unsigned groups=0;
    if(size<0x1000)return 0;
    for(size_t b=0x400;b+0x400+sizeof(engine_kyty_axis)<=size;++b){
        if(code[b]!=0x55||memcmp(code+b,engine_kyty_button,sizeof(engine_kyty_button)))continue;
        for(size_t a=b+1;a<=b+0x400;++a){
            if(code[a]!=0x55||memcmp(code+a,engine_kyty_axis,sizeof(engine_kyty_axis)))continue;
            for(size_t d=b-0x400;d<b;++d){
                if(code[d]!=0x55||memcmp(code+d,engine_kyty_disconnect,sizeof(engine_kyty_disconnect)))continue;
                out->button=b;out->axis=a;out->disconnect=d;if(++groups>1)return groups;
            }
        }
    }
    return groups;
}
/* SetButton(id,button,down) sends player 2's pad to the second controller object and everything else
 * to the first. Its two jumps must both reach the button function; its operands name the objects.
 * "code_rva" is where the block is loaded, so the results are image addresses. */
static void engine_kyty_players(const BYTE *code,size_t size,uintptr_t code_rva,size_t image,EngineKytyLayout *out){
    static const BYTE head[]={0x45,0x89,0xc1,0x41,0x89,0xd0,0x89,0xca,0x48,0x8b,0x0d};
    static const BYTE middle[]={0x48,0x85,0xc9,0x0f,0x94,0xc0,0x85,0xd2,0x41,0x0f,0x98,0xc2,0x41,0x08,0xc2,0x75,0x0e,0x8b,0x05};
    static const BYTE tail[]={0x39,0xc2,0x0f,0x84};
    for(size_t i=0;i+58<=size;++i){
        const BYTE *p=code+i;int32_t second,second_id,first,jump_a,jump_b;
        if(*p!=head[0]||memcmp(p,head,sizeof(head))||memcmp(p+15,middle,sizeof(middle))||memcmp(p+38,tail,sizeof(tail))||
           p[46]!=0x48||p[47]!=0x8b||p[48]!=0x0d||p[53]!=0xe9)continue;
        memcpy(&second,p+11,4);memcpy(&second_id,p+34,4);memcpy(&jump_a,p+42,4);memcpy(&first,p+49,4);memcpy(&jump_b,p+54,4);
        if((int64_t)i+46+jump_a!=(int64_t)out->button||(int64_t)i+58+jump_b!=(int64_t)out->button)continue;
        int64_t base=(int64_t)code_rva+(int64_t)i,f=base+53+first,s=base+15+second,n=base+38+second_id;
        if(f<=0||s<=0||n<=0||f+8>(int64_t)image||s+8>(int64_t)image||n+4>(int64_t)image)return;
        out->first=(uintptr_t)f;out->second=(uintptr_t)s;out->second_id=(uintptr_t)n;return;
    }
}

/* PORTHEON's PS5 Pro engine ("UFC 6 novo.exe"). Its updates move the functions around: PORTHEON 7.5 put
 * "disconnect" 0x3b0 bytes before "button" instead of 0x380. Like the KytyPS5-UFC6 search, only the three
 * starts and their order are required: "disconnect" up to 0x400 bytes before "button", "axis" up to 0x400
 * after it. Offsets are relative to the block; anything but one group means "not recognized". */
static unsigned engine_pro_scan(const BYTE *code,size_t size,EngineKytyLayout *out){
    unsigned groups=0;
    if(size<0x1000)return 0;
    for(size_t b=0x400;b+0x400+sizeof(engine_pro_axis)<=size;++b){
        if(code[b]!=0x55||memcmp(code+b,engine_pro_button,sizeof(engine_pro_button)))continue;
        for(size_t a=b+1;a<=b+0x400;++a){
            if(code[a]!=0x55||memcmp(code+a,engine_pro_axis,sizeof(engine_pro_axis)))continue;
            for(size_t d=b-0x400;d<b;++d){
                if(code[d]!=0x55||memcmp(code+d,engine_pro_disconnect,sizeof(engine_pro_disconnect)))continue;
                out->button=b;out->axis=a;out->disconnect=d;if(++groups>1)return groups;
            }
        }
    }
    return groups;
}
/* The PS5 Pro build of SetButton(id,button,down): the same routing as KytyPS5-UFC6's, compiled with a
 * frame pointer and short jumps. Its one jump must reach the button function. */
static void engine_pro_players(const BYTE *code,size_t size,uintptr_t code_rva,size_t image,EngineKytyLayout *out){
    static const BYTE head[]={0x55,0x48,0x89,0xe5,0x45,0x89,0xc1,0x41,0x89,0xd0,0x89,0xca,0x48,0x8b,0x0d};
    static const BYTE middle[]={0x48,0x85,0xc9,0x0f,0x94,0xc0,0x85,0xd2,0x41,0x0f,0x98,0xc2,0x41,0x08,0xc2,0x75,0x0a,0x8b,0x05};
    static const BYTE tail[]={0x39,0xc2,0x74,0x07,0x48,0x8b,0x0d};
    for(size_t i=0;i+59<=size;++i){
        const BYTE *p=code+i;int32_t second,second_id,first,jump;
        if(*p!=head[0]||memcmp(p,head,sizeof(head))||memcmp(p+19,middle,sizeof(middle))||memcmp(p+42,tail,sizeof(tail))||p[53]!=0x5d||p[54]!=0xe9)continue;
        memcpy(&second,p+15,4);memcpy(&second_id,p+38,4);memcpy(&first,p+49,4);memcpy(&jump,p+55,4);
        if((int64_t)i+59+jump!=(int64_t)out->button)continue;
        int64_t base=(int64_t)code_rva+(int64_t)i,f=base+53+first,s=base+19+second,n=base+42+second_id;
        if(f<=0||s<=0||n<=0||f+8>(int64_t)image||s+8>(int64_t)image||n+4>(int64_t)image)return;
        out->first=(uintptr_t)f;out->second=(uintptr_t)s;out->second_id=(uintptr_t)n;return;
    }
}

static BOOL CALLBACK engine_identity_detect(PINIT_ONCE once,PVOID parameter,PVOID *context){
    (void)once;(void)parameter;(void)context;
    wchar_t path[MAX_PATH];DWORD length=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(!length||length>=MAX_PATH)return TRUE;
    const wchar_t *name=wcsrchr(path,L'\\');name=name?name+1:path;
    const BYTE *base=(const BYTE*)GetModuleHandleW(NULL);
    if(!base)return TRUE;
    const IMAGE_DOS_HEADER *dos=(const IMAGE_DOS_HEADER*)base;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<0||dos->e_lfanew>0x1000)return TRUE;
    const IMAGE_NT_HEADERS64 *nt=(const IMAGE_NT_HEADERS64*)(base+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE||nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64||
       nt->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC||
       nt->OptionalHeader.SizeOfImage<0x100000||nt->OptionalHeader.SizeOfImage>0x80000000||
       !nt->FileHeader.NumberOfSections||nt->FileHeader.NumberOfSections>32)return TRUE;
    const size_t image=nt->OptionalHeader.SizeOfImage;
    if(!lstrcmpiW(name,L"UFC 6.exe")&&image==0x3c03000&&nt->FileHeader.TimeDateStamp==0x6adf7fd0){
        if(!memcmp(base+0x126f040,engine_original_button,sizeof(engine_original_button))&&!memcmp(base+0x126f270,engine_original_axis,sizeof(engine_original_axis))&&
           !memcmp(base+0x126ef60,engine_original_disconnect,sizeof(engine_original_disconnect)))engine_identity_profile=1;
        return TRUE;
    }
    if(!lstrcmpiW(name,L"UFC 6 Parsec.exe")&&image==0x3c05000&&nt->FileHeader.TimeDateStamp==0x6adf7fd0){
        if(!memcmp(base+0x126f040,engine_parsec_start_button,sizeof(engine_parsec_start_button))&&!memcmp(base+0x126f270,engine_parsec_start_axis,sizeof(engine_parsec_start_axis))&&
           !memcmp(base+0x126ef60,engine_parsec_start_disconnect,sizeof(engine_parsec_start_disconnect)))engine_identity_profile=2;
        return TRUE;
    }
    if(kyty_fork_host()){
        const IMAGE_SECTION_HEADER *s=IMAGE_FIRST_SECTION(nt);
        EngineKytyLayout found={0};unsigned groups=0;
        for(unsigned section=0;section<nt->FileHeader.NumberOfSections&&groups<2;++section,++s){
            size_t start=s->VirtualAddress,size=s->Misc.VirtualSize;EngineKytyLayout here={0};
            if(!(s->Characteristics&IMAGE_SCN_MEM_EXECUTE)||start>=image||size>image-start||size>0x4000000)continue;
            unsigned count=engine_kyty_scan(base+start,size,&here);
            if(!count)continue;
            groups+=count;engine_kyty_players(base+start,size,start,image,&here);
            here.button+=start;here.axis+=start;here.disconnect+=start;found=here;
        }
        if(groups==1){engine_identity_kyty=found;engine_identity_profile=4;}
        return TRUE;
    }
    if(lstrcmpiW(name,L"UFC 6 novo.exe"))return TRUE;
    const IMAGE_SECTION_HEADER *s=IMAGE_FIRST_SECTION(nt);
    EngineKytyLayout found={0};unsigned groups=0;
    for(unsigned section=0;section<nt->FileHeader.NumberOfSections&&groups<2;++section,++s){
        size_t start=s->VirtualAddress,size=s->Misc.VirtualSize;EngineKytyLayout here={0};
        if(!(s->Characteristics&IMAGE_SCN_MEM_EXECUTE)||start>=image||size>image-start||size<0x400||size>0x4000000)continue;
        unsigned count=engine_pro_scan(base+start,size,&here);
        if(!count)continue;
        groups+=count;engine_pro_players(base+start,size,start,image,&here);
        here.button+=start;here.axis+=start;here.disconnect+=start;found=here;
    }
    if(groups!=1)return TRUE;
    if(!found.first&&found.button-found.disconnect==0x380&&found.axis-found.button==0x190){
        found.first=ENGINE_PRO_LEGACY_FIRST;found.second=ENGINE_PRO_LEGACY_SECOND;found.second_id=ENGINE_PRO_LEGACY_SECOND_ID;
    }
    engine_identity_pro=found;engine_identity_profile=3;engine_identity_button_rva=found.button;
    return TRUE;
}
#ifdef UFC6_ENGINE_COMPAT_IMPL
int engine_fingerprint(void){InitOnceExecuteOnce(&engine_identity_once,engine_identity_detect,NULL,NULL);return engine_identity_profile;}
uintptr_t engine_new_button_rva(void){InitOnceExecuteOnce(&engine_identity_once,engine_identity_detect,NULL,NULL);return engine_identity_button_rva;}
EngineKytyLayout engine_kyty_layout(void){InitOnceExecuteOnce(&engine_identity_once,engine_identity_detect,NULL,NULL);return engine_identity_kyty;}
EngineKytyLayout engine_pro_layout(void){InitOnceExecuteOnce(&engine_identity_once,engine_identity_detect,NULL,NULL);return engine_identity_pro;}
#else
static int engine_fingerprint(void){InitOnceExecuteOnce(&engine_identity_once,engine_identity_detect,NULL,NULL);return engine_identity_profile;}
static inline uintptr_t engine_new_button_rva(void){InitOnceExecuteOnce(&engine_identity_once,engine_identity_detect,NULL,NULL);return engine_identity_button_rva;}
static inline EngineKytyLayout engine_kyty_layout(void){InitOnceExecuteOnce(&engine_identity_once,engine_identity_detect,NULL,NULL);return engine_identity_kyty;}
static inline EngineKytyLayout engine_pro_layout(void){InitOnceExecuteOnce(&engine_identity_once,engine_identity_detect,NULL,NULL);return engine_identity_pro;}
#endif
#endif
#endif
