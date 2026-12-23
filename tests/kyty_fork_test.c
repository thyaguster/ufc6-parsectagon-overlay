/* SPDX-License-Identifier: GPL-2.0-only
 * Build as "kyty_emulator.exe" in an empty folder. Covers the KytyPS5-UFC6 switch and the search for
 * its controller functions. Pass engine files as arguments to check the search against real builds. */
#include <stdio.h>
#include <stdlib.h>
#include "../src/engine_compat.h"
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
static const BYTE button[]={0x55,0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x48,0x81,0xec,0xd8,0,0,0,0x48,0x8d,0xac,0x24,0x80,0,0,0};
static const BYTE axis[]={0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xec,0xd8,0,0,0,0x48,0x8d,0xac,0x24,0x80,0,0,0};
static const BYTE disconnect[]={0x55,0x56,0x57,0x48,0x83,0xec,0x30,0x48,0x8d,0x6c,0x24,0x30,0x48,0xc7,0x45,0xf8,0xfe,0xff,0xff,0xff};
static void group(BYTE *code,size_t at){memcpy(code+at-0xf0,disconnect,sizeof(disconnect));memcpy(code+at,button,sizeof(button));memcpy(code+at+0x2a0,axis,sizeof(axis));}
static void put(BYTE *at,int64_t value){int32_t v=(int32_t)value;memcpy(at,&v,4);}
/* The routing function as the engine compiles it; "target" is where its two jumps go. */
static void route(BYTE *code,size_t at,size_t target,size_t data){
    static const BYTE body[]={0x45,0x89,0xc1,0x41,0x89,0xd0,0x89,0xca,0x48,0x8b,0x0d,0,0,0,0,0x48,0x85,0xc9,0x0f,0x94,0xc0,0x85,0xd2,0x41,0x0f,0x98,0xc2,0x41,0x08,0xc2,0x75,0x0e,0x8b,0x05,0,0,0,0,0x39,0xc2,0x0f,0x84,0,0,0,0,0x48,0x8b,0x0d,0,0,0,0,0xe9,0,0,0,0};
    memcpy(code+at,body,sizeof(body));
    put(code+at+11,(int64_t)data+8-(int64_t)(at+15));put(code+at+34,(int64_t)data+16-(int64_t)(at+38));
    put(code+at+42,(int64_t)target-(int64_t)(at+46));put(code+at+49,(int64_t)data-(int64_t)(at+53));put(code+at+54,(int64_t)target-(int64_t)(at+58));
}
static int scan_fixture(void){
    static BYTE code[0x9000];EngineKytyLayout out={0};
    CHECK(engine_kyty_scan(code,sizeof(code),&out)==0);
    group(code,0x2000);
    CHECK(engine_kyty_scan(code,sizeof(code),&out)==1&&out.button==0x2000&&out.axis==0x22a0&&out.disconnect==0x1f10);
    engine_kyty_players(code,sizeof(code),0x1000,0x20000,&out);
    CHECK(!out.first&&!out.second&&!out.second_id);
    route(code,0x3000,0x22a0,0xa000); /* same shape, but it routes the axis */
    engine_kyty_players(code,sizeof(code),0x1000,0x20000,&out);CHECK(!out.first);
    route(code,0x3040,0x2000,0xa000);
    engine_kyty_players(code,sizeof(code),0x1000,0x20000,&out);
    CHECK(out.first==0xb000&&out.second==0xb008&&out.second_id==0xb010);
    memset(&out,0,sizeof(out));out.button=0x2000;
    engine_kyty_players(code,sizeof(code),0x1000,0xb010,&out);CHECK(!out.first); /* outside the image */
    group(code,0x6000);CHECK(engine_kyty_scan(code,sizeof(code),&out)==2);
    memset(code+0x6000,0,0x400);code[0x2000+9]^=1;CHECK(engine_kyty_scan(code,sizeof(code),&out)==0);
    return 0;
}
/* PORTHEON's PS5 Pro engine: 7.5 moved "disconnect" from 0x380 to 0x3b0 before "button", and its routing
 * function has a frame pointer and short jumps. */
static void pro_group(BYTE *code,size_t at,size_t disconnect_gap){
    memcpy(code+at-disconnect_gap,engine_pro_disconnect,sizeof(engine_pro_disconnect));
    memcpy(code+at,engine_pro_button,sizeof(engine_pro_button));memcpy(code+at+0x190,engine_pro_axis,sizeof(engine_pro_axis));
}
static void pro_route(BYTE *code,size_t at,size_t target,size_t data){
    static const BYTE body[]={0x55,0x48,0x89,0xe5,0x45,0x89,0xc1,0x41,0x89,0xd0,0x89,0xca,0x48,0x8b,0x0d,0,0,0,0,0x48,0x85,0xc9,0x0f,0x94,0xc0,0x85,0xd2,0x41,0x0f,0x98,0xc2,0x41,0x08,0xc2,0x75,0x0a,0x8b,0x05,0,0,0,0,0x39,0xc2,0x74,0x07,0x48,0x8b,0x0d,0,0,0,0,0x5d,0xe9,0,0,0,0};
    memcpy(code+at,body,sizeof(body));
    put(code+at+15,(int64_t)data+8-(int64_t)(at+19));put(code+at+38,(int64_t)data+16-(int64_t)(at+42));
    put(code+at+49,(int64_t)data-(int64_t)(at+53));put(code+at+55,(int64_t)target-(int64_t)(at+59));
}
static int scan_pro_fixture(void){
    static BYTE code[0x9000];EngineKytyLayout out={0};
    CHECK(engine_pro_scan(code,sizeof(code),&out)==0);
    pro_group(code,0x2000,0x380);
    CHECK(engine_pro_scan(code,sizeof(code),&out)==1&&out.button==0x2000&&out.axis==0x2190&&out.disconnect==0x1c80);
    memset(code,0,sizeof(code));memset(&out,0,sizeof(out));pro_group(code,0x2000,0x3b0);
    CHECK(engine_pro_scan(code,sizeof(code),&out)==1&&out.button==0x2000&&out.axis==0x2190&&out.disconnect==0x1c50);
    engine_pro_players(code,sizeof(code),0x1000,0x20000,&out);CHECK(!out.first);
    pro_route(code,0x3000,0x2190,0xa000); /* routes the axis */
    engine_pro_players(code,sizeof(code),0x1000,0x20000,&out);CHECK(!out.first);
    pro_route(code,0x3040,0x2000,0xa000);
    engine_pro_players(code,sizeof(code),0x1000,0x20000,&out);
    CHECK(out.first==0xb000&&out.second==0xb008&&out.second_id==0xb010);
    memcpy(code+0x1d00,engine_pro_disconnect,sizeof(engine_pro_disconnect));CHECK(engine_pro_scan(code,sizeof(code),&out)==2);
    return 0;
}
static int scan_pro_file(const BYTE *data){
    const IMAGE_NT_HEADERS64 *nt=(const IMAGE_NT_HEADERS64*)(data+((const IMAGE_DOS_HEADER*)data)->e_lfanew);
    const IMAGE_SECTION_HEADER *s=IMAGE_FIRST_SECTION(nt);EngineKytyLayout out={0};unsigned groups=0;
    for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i,++s)if(s->Characteristics&IMAGE_SCN_MEM_EXECUTE){
        size_t n=s->SizeOfRawData<s->Misc.VirtualSize?s->SizeOfRawData:s->Misc.VirtualSize;EngineKytyLayout here={0};
        unsigned count=engine_pro_scan(data+s->PointerToRawData,n,&here);if(!count)continue;
        groups+=count;engine_pro_players(data+s->PointerToRawData,n,s->VirtualAddress,nt->OptionalHeader.SizeOfImage,&here);
        here.button+=s->VirtualAddress;here.axis+=s->VirtualAddress;here.disconnect+=s->VirtualAddress;out=here;
    }
    printf("PS5 Pro: groups=%u button=%llx axis=%llx disconnect=%llx first=%llx second=%llx second_id=%llx\n",groups,(unsigned long long)out.button,(unsigned long long)out.axis,(unsigned long long)out.disconnect,(unsigned long long)out.first,(unsigned long long)out.second,(unsigned long long)out.second_id);
    CHECK(groups==1&&out.first&&out.second&&out.second_id);return 0;
}
static int scan_file(const wchar_t *path){
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);CHECK(file!=INVALID_HANDLE_VALUE);
    DWORD size=GetFileSize(file,NULL),got=0;BYTE *data=malloc(size);CHECK(data&&ReadFile(file,data,size,&got,NULL)&&got==size);CloseHandle(file);
    const wchar_t *leaf=path;for(const wchar_t *c=path;*c;++c)if(*c==L'\\'||*c==L'/')leaf=c+1;
    if(!_wcsicmp(leaf,L"UFC 6 novo.exe")){int bad=scan_pro_file(data);free(data);return bad;}
    const IMAGE_NT_HEADERS64 *nt=(const IMAGE_NT_HEADERS64*)(data+((const IMAGE_DOS_HEADER*)data)->e_lfanew);
    const IMAGE_SECTION_HEADER *s=IMAGE_FIRST_SECTION(nt);EngineKytyLayout out={0};unsigned groups=0;
    for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i,++s)if(s->Characteristics&IMAGE_SCN_MEM_EXECUTE){
        size_t n=s->SizeOfRawData<s->Misc.VirtualSize?s->SizeOfRawData:s->Misc.VirtualSize;EngineKytyLayout here={0};
        unsigned count=engine_kyty_scan(data+s->PointerToRawData,n,&here);if(!count)continue;
        groups+=count;engine_kyty_players(data+s->PointerToRawData,n,s->VirtualAddress,nt->OptionalHeader.SizeOfImage,&here);
        here.button+=s->VirtualAddress;here.axis+=s->VirtualAddress;here.disconnect+=s->VirtualAddress;out=here;
    }
    printf("%ls: groups=%u button=%llx axis=%llx disconnect=%llx first=%llx second=%llx second_id=%llx\n",path,groups,(unsigned long long)out.button,(unsigned long long)out.axis,(unsigned long long)out.disconnect,(unsigned long long)out.first,(unsigned long long)out.second,(unsigned long long)out.second_id);
    free(data);CHECK(groups==1&&out.first&&out.second&&out.second_id);return 0;
}
int wmain(int argc,wchar_t **argv){
    if(argc>1){int bad=0;for(int i=1;i<argc;++i)bad|=scan_file(argv[i]);return bad;}
    wchar_t launcher[MAX_PATH];CHECK(GetModuleFileNameW(NULL,launcher,MAX_PATH));
    lstrcpyW(wcsrchr(launcher,L'\\')+1,L"UFC6-Launcher.exe");DeleteFileW(launcher);
    SetEnvironmentVariableW(L"KYTY_PARSECTAGON",NULL);
    CHECK(!kyty_fork_host()&&!kyty_fork_overlay_off()); /* any other Kyty build: always on */
    SetEnvironmentVariableW(L"KYTY_PARSECTAGON",L"0");CHECK(kyty_fork_host()&&kyty_fork_overlay_off());
    SetEnvironmentVariableW(L"KYTY_PARSECTAGON",L"11");CHECK(kyty_fork_overlay_off());
    SetEnvironmentVariableW(L"KYTY_PARSECTAGON",L"");CHECK(kyty_fork_host()&&kyty_fork_overlay_off());
    SetEnvironmentVariableW(L"KYTY_PARSECTAGON",L"1");CHECK(kyty_fork_host()&&!kyty_fork_overlay_off());
    SetEnvironmentVariableW(L"KYTY_PARSECTAGON",NULL);
    HANDLE file=CreateFileW(launcher,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,0,NULL);CHECK(file!=INVALID_HANDLE_VALUE);CloseHandle(file);
    int host=kyty_fork_host(),off=kyty_fork_overlay_off();DeleteFileW(launcher);CHECK(host&&off); /* Online mode off */
    CHECK(engine_fingerprint()==0&&!engine_new_button_rva()&&!engine_kyty_layout().button);
    if(scan_fixture()||scan_pro_fixture())return 1;
    puts("PASS: KytyPS5-UFC6 Online mode switch, controller search and player slots; moved PS5 Pro functions.");return 0;
}
