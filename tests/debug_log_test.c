/* SPDX-License-Identifier: GPL-2.0-only */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/debug_log.h"
#include "../src/engine_compat.h"
#include "../src/engine_report.h"

static char content[8192];
static const char *read_all(const wchar_t *path){
    DWORD got=0;HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,0,NULL);content[0]=0;
    if(f==INVALID_HANDLE_VALUE)return NULL;
    assert(ReadFile(f,content,sizeof(content)-1,&got,NULL));content[got]=0;CloseHandle(f);return content;
}
static void redacts(const char *in,const char *out){char line[256];strcpy(line,in);debug_log_redact(line);if(strcmp(line,out)){printf("%s -> %s\n",in,line);assert(0);}}
static char first_line[400];static int lines;
static void keep(const char *line){if(!lines++)strcpy(first_line,line);}

static void switch_and_privacy(void){
    wchar_t folder[MAX_PATH],ini[MAX_PATH],log[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,folder)&&GetTempFileNameW(folder,L"u6d",0,ini)&&DeleteFileW(ini)&&CreateDirectoryW(ini,NULL));
    lstrcpyW(folder,ini);lstrcatW(ini,L"\\a.ini");lstrcpyW(log,folder);lstrcatW(log,L"\\a.log");
    SetEnvironmentVariableW(L"UFC6_OVERLAY_DEBUG",NULL);
    assert(!debug_log_start_in(folder,L"a.ini",L"a.log")&&!debug_log_on()); /* off without a settings file */
    assert(!debug_log_start(GetModuleHandleW(NULL))&&!engine_fingerprint());
    debug_logf("test","must not appear");assert(!read_all(log));
    WritePrivateProfileStringW(L"Menu",L"DebugLog",L"1",ini);assert(debug_log_start_in(folder,L"a.ini",L"a.log")&&debug_log_on());
    debug_logf("test","value %d at \"C:\\Users\\Someone\\game.exe\" end",7);
    assert(read_all(log)&&strstr(content,"test    | value 7 at \"[path]\" end")&&!strstr(content,"Someone"));
    SetEnvironmentVariableW(L"UFC6_OVERLAY_DEBUG",L"0");assert(!debug_log_start_in(folder,L"a.ini",L"a.log"));
    WritePrivateProfileStringW(L"Menu",L"DebugLog",L"0",ini);assert(!debug_log_start_in(folder,L"a.ini",L"a.log"));
    SetEnvironmentVariableW(L"UFC6_OVERLAY_DEBUG",L"1");assert(debug_log_start_in(folder,L"a.ini",L"a.log"));
    char big[3000];memset(big,'x',sizeof(big));big[2999]=0;debug_log_write("test",big);debug_logf("test","%s",big); /* cut, not overrun */
    SetEnvironmentVariableW(L"UFC6_OVERLAY_DEBUG",NULL);InterlockedExchange(&debug_log_enabled,0);
    DeleteFileW(ini);DeleteFileW(log);RemoveDirectoryW(folder);
    redacts("plain 12:30 text","plain 12:30 text");redacts("open D:/Games/a b.exe","open [path]");redacts("\\\\server\\share\\x failed","[path]");
    redacts("see https://parsectagon.cc/x","see https://parsectagon.cc/x");redacts("C:\\","[pa");redacts("","");
}
static void comparison(void){
    static BYTE code[0x3000];EngineReportHits hits[ENGINE_REPORT_FORKS][ENGINE_REPORT_PARTS]={0};unsigned groups[ENGINE_REPORT_FORKS]={0};
    memcpy(code+0x100,engine_kyty_button,sizeof(engine_kyty_button));memcpy(code+0x900,engine_pro_axis,sizeof(engine_pro_axis));
    for(int i=0;i<6;++i)memcpy(code+0x1000+i*0x40,engine_kyty_axis,sizeof(engine_kyty_axis));
    memcpy(code+sizeof(code)-4,engine_kyty_button,4); /* cut off by the end of the block */
    engine_report_scan(code,sizeof(code),0x5000,hits,groups);
    assert(hits[3][0].count==1&&hits[3][0].place[0]==0x5100&&hits[3][1].count==6&&hits[3][1].place[3]==0x60c0&&!hits[3][2].count);
    assert(hits[2][1].count==1&&!hits[2][0].count&&!hits[0][0].count&&!hits[1][0].count);
    for(size_t f=0;f<ENGINE_REPORT_FORKS;++f)assert(!groups[f]); /* single starts are not a match */
    memcpy(code+0x20,engine_kyty_disconnect,sizeof(engine_kyty_disconnect));memcpy(code+0x300,engine_kyty_axis,sizeof(engine_kyty_axis));
    memset(hits,0,sizeof(hits));engine_report_scan(code,sizeof(code),0x5000,hits,groups);assert(groups[3]==1&&!groups[0]&&!groups[2]);
    engine_report_program(keep,"Unrecognized engine");
    assert(lines==1&&strstr(first_line,"program=debug_log_test.exe version=none")&&!strchr(first_line,'\\')&&!strstr(first_line,"unreadable"));
    char summary[400]="";
    lines=0;engine_report_compare_into(keep,NULL,summary,sizeof(summary));assert(lines==1&&strstr(first_line,"KytyPS5-UFC6 0 (")&&!strncmp(summary,"PORTHEON Original ",18)&&strstr(summary,"KytyPS5-UFC6 0 ("));
    lines=0;engine_report_compare_into(keep,keep,NULL,0);assert(lines>3&&strstr(first_line,"Section "));
}
static void hash(void){
    wchar_t folder[MAX_PATH],path[MAX_PATH];char out[65];uint64_t bytes=9;DWORD n;
    assert(GetTempPathW(MAX_PATH,folder)&&GetTempFileNameW(folder,L"u6h",0,path));
    assert(engine_report_sha256(path,out,&bytes)&&!bytes&&!strcmp(out,"e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
    HANDLE f=CreateFileW(path,GENERIC_WRITE,0,NULL,OPEN_EXISTING,0,NULL);assert(WriteFile(f,"abc",3,&n,NULL));CloseHandle(f);
    assert(engine_report_sha256(path,out,&bytes)&&bytes==3&&!strcmp(out,"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    DeleteFileW(path);assert(!engine_report_sha256(path,out,&bytes));
}
int main(void){switch_and_privacy();comparison();hash();puts("PASS: debug log switch, path removal, engine comparison and file identity.");return 0;}
