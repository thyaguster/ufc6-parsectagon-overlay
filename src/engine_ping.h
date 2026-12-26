/* SPDX-License-Identifier: GPL-2.0-only
 * Engine reports: when the overlay runs in a program it does not recognize, it tells parsectagon.cc once,
 * so the developer hears about a new PORTHEON or emulator build before people report that the overlay
 * broke. Only the program's file name (never the folder), size, file version, SHA-256, the overlay version
 * and the controller-function counts are sent. Each fingerprint is sent once per Windows user, and
 * EngineReports=0 under [Menu] in ufc6-quit-menu.ini turns it off. Setup uses the same endpoint and the
 * same list of sent fingerprints. */
#ifndef UFC6_ENGINE_PING_H
#define UFC6_ENGINE_PING_H
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "engine_identity.h"

#define ENGINE_PING_HOST L"parsectagon.cc"
#define ENGINE_PING_PATH L"/api/engine-reports"

/* Keeps only plain characters, the same ones the server accepts. */
static void engine_ping_clean(char *out,size_t size,const char *in,int allow_punctuation){
    size_t used=0;
    for(;in&&*in&&used+1<size;++in){
        char c=*in;
        int plain=(c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c==' '||c=='.'||c=='_'||c=='('||c==')'||c=='+'||c=='-';
        if(plain||(allow_punctuation&&(c==','||c==':'||c==';'||c=='='||c=='/'||c=='#')))out[used++]=c;
    }
    out[used]=0;
}
static int engine_ping_valid_sha(const char *sha){
    if(strlen(sha)!=64)return 0;
    for(const char *c=sha;*c;++c)if(!((*c>='0'&&*c<='9')||(*c>='a'&&*c<='f')))return 0;
    return 1;
}
/* The JSON body. Returns 0 when the identity cannot be reported. */
static int engine_ping_body(char *out,size_t size,const EngineIdentity *id,const char *summary,const char *overlay){
    char program[81],version[40],functions[401],build[21];
    if(!engine_ping_valid_sha(id->sha256))return 0;
    engine_ping_clean(program,sizeof(program),id->program,0);
    engine_ping_clean(version,sizeof(version),id->version,1);
    engine_ping_clean(functions,sizeof(functions),summary,1);
    engine_ping_clean(build,sizeof(build),overlay,0);
    if(!program[0])return 0;
    int n=snprintf(out,size,"{\"source\":\"overlay\",\"program\":\"%s\",\"sha256\":\"%s\",\"bytes\":%llu,\"fileVersion\":\"%s\",\"overlay\":\"%s\",\"functions\":\"%s\"}",
        program,id->sha256,(unsigned long long)id->bytes,version,build,functions);
    return n>0&&(size_t)n<size;
}
/* Whether the fingerprint is in the list of sent ones (one per line). */
static int engine_ping_listed(const char *list,const char *sha){
    size_t n=strlen(sha);
    for(const char *line=list;line&&*line;){
        const char *end=line+strcspn(line,"\r\n");
        if((size_t)(end-line)==n&&!_strnicmp(line,sha,n))return 1;
        line=end+strspn(end,"\r\n");
    }
    return 0;
}

#ifndef ENGINE_PING_NO_NETWORK
#include <winhttp.h>
#include <shlobj.h>
static int engine_ping_list_path(wchar_t *out,size_t size){
    wchar_t base[MAX_PATH];
    if(FAILED(SHGetFolderPathW(NULL,CSIDL_LOCAL_APPDATA,NULL,SHGFP_TYPE_CURRENT,base)))return 0;
    int n=_snwprintf(out,size,L"%ls\\UFC 6 Parsectagon Overlay",base);if(n<0||(size_t)n>=size)return 0;
    CreateDirectoryW(out,NULL);
    n=_snwprintf(out,size,L"%ls\\UFC 6 Parsectagon Overlay\\engine-reports.txt",base);
    return n>0&&(size_t)n<size;
}
static int engine_ping_already_sent(const wchar_t *path,const char *sha){
    char list[32768];DWORD got=0;
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    if(file==INVALID_HANDLE_VALUE)return 0;
    BOOL ok=ReadFile(file,list,sizeof(list)-1,&got,NULL);CloseHandle(file);
    list[ok?got:0]=0;return engine_ping_listed(list,sha);
}
static void engine_ping_remember(const wchar_t *path,const char *sha){
    HANDLE file=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return;
    char line[70];int n=snprintf(line,sizeof(line),"%s\r\n",sha);DWORD wrote=0;
    if(n>0)WriteFile(file,line,(DWORD)n,&wrote,NULL);
    CloseHandle(file);
}
static int engine_ping_post(const char *body){
    int ok=0;
    HINTERNET session=WinHttpOpen(L"UFC6ParsectagonOverlay/1",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,NULL,NULL,0);
    if(!session)return 0;
    WinHttpSetTimeouts(session,5000,5000,5000,5000);
    HINTERNET connection=WinHttpConnect(session,ENGINE_PING_HOST,INTERNET_DEFAULT_HTTPS_PORT,0),request=NULL;
    if(connection)request=WinHttpOpenRequest(connection,L"POST",ENGINE_PING_PATH,NULL,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE);
    DWORD status=0,size=sizeof(status),length=(DWORD)strlen(body);
    if(request&&WinHttpSendRequest(request,L"Content-Type: application/json\r\n",(DWORD)-1L,(LPVOID)body,length,length,0)&&WinHttpReceiveResponse(request,NULL)&&
       WinHttpQueryHeaders(request,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,NULL,&status,&size,NULL))ok=status>=200&&status<300;
    if(request)WinHttpCloseHandle(request);
    if(connection)WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);
    return ok;
}
/* Sends the report once per fingerprint. Blocks for up to a few seconds: call it on a worker thread.
 * Returns a short line for the overlay's log. */
static const char *engine_ping_send(const EngineIdentity *id,const char *summary,const char *overlay,int enabled){
    char body[1024];wchar_t list[MAX_PATH];
    if(!enabled)return "Engine report: turned off (EngineReports=0).";
    if(!engine_ping_body(body,sizeof(body),id,summary,overlay))return "Engine report: not sent, the program could not be read.";
    if(!engine_ping_list_path(list,MAX_PATH))return "Engine report: not sent, no local app data folder.";
    if(engine_ping_already_sent(list,id->sha256))return "Engine report: this engine was already reported from this PC.";
    if(!engine_ping_post(body))return "Engine report: parsectagon.cc could not be reached; it will be tried again next start.";
    engine_ping_remember(list,id->sha256);
    return "Engine report: sent this engine's fingerprint to parsectagon.cc so the developer can add support.";
}
#endif
#endif
