/* SPDX-License-Identifier: GPL-2.0-only
 * Describes the program the overlay runs in, for engines it does not recognize. Read-only: it looks at
 * the same function starts as engine_compat.h and reports how often each one occurs. Only the file
 * name is used, never the folder. Include after engine_fingerprint.h. */
#ifndef UFC6_ENGINE_REPORT_H
#define UFC6_ENGINE_REPORT_H
#include <windows.h>
#include <wincrypt.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "engine_identity.h"
typedef void (*EngineReportLine)(const char *line);
#define ENGINE_REPORT_PARTS 3
typedef struct {const char *name;const BYTE *start[ENGINE_REPORT_PARTS];size_t length[ENGINE_REPORT_PARTS];} EngineReportFork;
static const char *const engine_report_part[ENGINE_REPORT_PARTS]={"button","axis","disconnect"};
static const EngineReportFork engine_report_forks[]={
#define ENGINE_REPORT_FORK(name,prefix) {name,{prefix##_button,prefix##_axis,prefix##_disconnect},{sizeof(prefix##_button),sizeof(prefix##_axis),sizeof(prefix##_disconnect)}}
    ENGINE_REPORT_FORK("PORTHEON Original",engine_original),
    ENGINE_REPORT_FORK("PORTHEON Parsec",engine_parsec_start),
    ENGINE_REPORT_FORK("PORTHEON PS5 Pro",engine_pro),
    ENGINE_REPORT_FORK("KytyPS5-UFC6",engine_kyty)
#undef ENGINE_REPORT_FORK
};
#define ENGINE_REPORT_FORKS (sizeof(engine_report_forks)/sizeof(engine_report_forks[0]))
#define ENGINE_REPORT_PLACES 4
typedef struct {unsigned count;uintptr_t place[ENGINE_REPORT_PLACES];} EngineReportHits;

/* Single function starts also occur by chance. What counts is all three together: in every supported
 * engine, "disconnect" is up to 0x400 bytes before "button" and "axis" up to 0x400 bytes after it. */
static int engine_report_near(const BYTE *code,size_t size,size_t from,size_t to,const BYTE *start,size_t length){
    for(size_t i=from;i<=to&&i<size&&length<=size-i;++i)if(code[i]==start[0]&&!memcmp(code+i,start,length))return 1;
    return 0;
}
static void engine_report_scan(const BYTE *code,size_t size,uintptr_t rva,EngineReportHits hits[][ENGINE_REPORT_PARTS],unsigned groups[]){
    for(size_t i=0;i<size;++i){
        if(code[i]!=0x55&&code[i]!=0xe9)continue;
        for(size_t f=0;f<ENGINE_REPORT_FORKS;++f)for(int p=0;p<ENGINE_REPORT_PARTS;++p){
            const EngineReportFork *fork=&engine_report_forks[f];
            if(fork->length[p]>size-i||memcmp(code+i,fork->start[p],fork->length[p]))continue;
            EngineReportHits *hit=&hits[f][p];
            if(hit->count<ENGINE_REPORT_PLACES)hit->place[hit->count]=rva+i;
            ++hit->count;
            if(!p&&i&&engine_report_near(code,size,i+1,i+0x400,fork->start[1],fork->length[1])&&
               engine_report_near(code,size,i>0x400?i-0x400:0,i-1,fork->start[2],fork->length[2]))++groups[f];
        }
    }
}
static int engine_report_sha256(const wchar_t *path,char out[65],uint64_t *bytes){
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,NULL);
    if(file==INVALID_HANDLE_VALUE)return 0;
    HCRYPTPROV provider=0;HCRYPTHASH hash=0;int ok=0;LARGE_INTEGER size;
    BYTE *data=HeapAlloc(GetProcessHeap(),0,65536);
    *bytes=GetFileSizeEx(file,&size)?(uint64_t)size.QuadPart:0;
    if(data&&CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT)&&CryptCreateHash(provider,CALG_SHA_256,0,0,&hash)){
        DWORD got=0;
        for(ok=1;ok&&(ok=ReadFile(file,data,65536,&got,NULL)!=0)&&got;)ok=CryptHashData(hash,data,got,0)!=0;
        BYTE digest[32];DWORD length=sizeof(digest);
        if(ok&&(ok=CryptGetHashParam(hash,HP_HASHVAL,digest,&length,0)&&length==sizeof(digest)))
            for(int i=0;i<32;++i)snprintf(out+i*2,3,"%02x",digest[i]);
    }
    if(hash)CryptDestroyHash(hash);
    if(provider)CryptReleaseContext(provider,0);
    if(data)HeapFree(GetProcessHeap(),0,data);
    CloseHandle(file);return ok;
}
/* From the program's own version resource; many emulator builds have none. */
static void engine_report_version(HMODULE program,char *out,size_t size){
    snprintf(out,size,"none");
    HRSRC found=FindResourceW(program,MAKEINTRESOURCEW(1),(LPCWSTR)RT_VERSION);
    HGLOBAL loaded=found?LoadResource(program,found):NULL;
    const BYTE *data=loaded?LockResource(loaded):NULL;DWORD length=found?SizeofResource(program,found):0;
    for(DWORD i=0;data&&i+sizeof(VS_FIXEDFILEINFO)<=length;i+=4){
        VS_FIXEDFILEINFO info;memcpy(&info,data+i,sizeof(info));if(info.dwSignature!=0xfeef04bd)continue;
        snprintf(out,size,"%u.%u.%u.%u",HIWORD(info.dwFileVersionMS),LOWORD(info.dwFileVersionMS),HIWORD(info.dwFileVersionLS),LOWORD(info.dwFileVersionLS));
        return;
    }
}
static const IMAGE_NT_HEADERS64 *engine_report_headers(const BYTE *base){
    const IMAGE_DOS_HEADER *dos=(const IMAGE_DOS_HEADER*)base;
    if(!base||dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<=0||dos->e_lfanew>0x1000)return NULL;
    const IMAGE_NT_HEADERS64 *nt=(const IMAGE_NT_HEADERS64*)(base+dos->e_lfanew);
    return nt->Signature==IMAGE_NT_SIGNATURE&&nt->OptionalHeader.Magic==IMAGE_NT_OPTIONAL_HDR64_MAGIC?nt:NULL;
}
/* Which program this is: its file name (never the folder), version, size and SHA-256. Reads the whole
 * file once, so call it off the startup path. Returns 0 when the program file cannot be named. */
static int engine_report_identify(EngineIdentity *id){
    wchar_t path[MAX_PATH];memset(id,0,sizeof(*id));lstrcpynA(id->sha256,"unreadable",sizeof(id->sha256));
    DWORD n=GetModuleFileNameW(NULL,path,MAX_PATH);if(!n||n>=MAX_PATH)return 0;
    const wchar_t *name=wcsrchr(path,L'\\');name=name?name+1:path;
    snprintf(id->program,sizeof(id->program),"%.80ls",name);
    HMODULE program=GetModuleHandleW(NULL);
    const IMAGE_NT_HEADERS64 *nt=engine_report_headers((const BYTE*)program);
    engine_report_version(program,id->version,sizeof(id->version));engine_report_sha256(path,id->sha256,&id->bytes);
    id->built=nt?(unsigned long)nt->FileHeader.TimeDateStamp:0ul;id->image=nt?(unsigned long)nt->OptionalHeader.SizeOfImage:0ul;
    return 1;
}
static void engine_report_identity_line(EngineReportLine line,const char *title,const EngineIdentity *id){
    char text[400];
    snprintf(text,sizeof(text),"%s: program=%s version=%s bytes=%llu built=0x%08lx image=0x%lx sha256=%s",title,id->program,id->version,
        (unsigned long long)id->bytes,id->built,id->image,id->sha256);
    line(text);
}
static void engine_report_program(EngineReportLine line,const char *title){
    EngineIdentity id;if(engine_report_identify(&id))engine_report_identity_line(line,title,&id);
}
/* How close the program is to each supported engine. "detail" adds the places and the sections.
 * "summary", when given, receives the counts alone, for the engine report. */
static void engine_report_compare_into(EngineReportLine line,EngineReportLine detail,char *summary,size_t summary_size){
    const BYTE *base=(const BYTE*)GetModuleHandleW(NULL);char text[400];
    const IMAGE_NT_HEADERS64 *nt=engine_report_headers(base);
    if(!nt){line("Engine comparison: the program is not a 64-bit Windows executable.");return;}
    EngineReportHits hits[ENGINE_REPORT_FORKS][ENGINE_REPORT_PARTS]={0};unsigned groups[ENGINE_REPORT_FORKS]={0};
    const IMAGE_SECTION_HEADER *s=IMAGE_FIRST_SECTION(nt);const size_t image=nt->OptionalHeader.SizeOfImage;
    for(unsigned i=0;i<nt->FileHeader.NumberOfSections&&i<32;++i,++s){
        size_t start=s->VirtualAddress,size=s->Misc.VirtualSize;char name[9]={0};memcpy(name,s->Name,8);
        int code=(s->Characteristics&IMAGE_SCN_MEM_EXECUTE)&&(s->Characteristics&IMAGE_SCN_MEM_READ)&&start<image&&size<=image-start;
        if(detail){snprintf(text,sizeof(text),"Section %s: rva=0x%zx size=0x%zx flags=0x%lx%s",name,start,size,(unsigned long)s->Characteristics,code?" searched":"");detail(text);}
        if(code)engine_report_scan(base+start,size,start,hits,groups);
    }
    static const char prefix[]="Controller functions found (complete sets, 1 expected; then single button/axis/disconnect starts):";
    int used=snprintf(text,sizeof(text),"%s",prefix);
    for(size_t f=0;f<ENGINE_REPORT_FORKS&&used>0&&(size_t)used<sizeof(text);++f)
        used+=snprintf(text+used,sizeof(text)-(size_t)used,"%s %s %u (%u/%u/%u)",f?",":"",engine_report_forks[f].name,groups[f],hits[f][0].count,hits[f][1].count,hits[f][2].count);
    line(text);
    if(summary&&summary_size)lstrcpynA(summary,text+sizeof(prefix),(int)summary_size);
    if(detail)for(size_t f=0;f<ENGINE_REPORT_FORKS;++f)for(int p=0;p<ENGINE_REPORT_PARTS;++p)for(unsigned i=0;i<hits[f][p].count&&i<ENGINE_REPORT_PLACES;++i){
        snprintf(text,sizeof(text),"%s %s start at rva 0x%llx",engine_report_forks[f].name,engine_report_part[p],(unsigned long long)hits[f][p].place[i]);detail(text);
    }
}
#endif
