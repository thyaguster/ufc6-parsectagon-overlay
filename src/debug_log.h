/* SPDX-License-Identifier: GPL-2.0-only
 * Optional debug log, off by default, for finding out why the overlay does not work somewhere.
 * Turned on by DebugLog=1 under [Menu] in the settings file, or UFC6_OVERLAY_DEBUG=1 (0 forces it off),
 * so it also works where the menu never opens. Core and Vulkan layer write to the same file.
 * Never write account keys, launch arguments or full paths; paths are cut out as a second guard. */
#ifndef UFC6_DEBUG_LOG_H
#define UFC6_DEBUG_LOG_H
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <wchar.h>
#include "log_file.h"
#ifndef DEBUG_LOG_SETTINGS
#define DEBUG_LOG_SETTINGS L"ufc6-quit-menu.ini"
#define DEBUG_LOG_FILE L"ufc6-overlay-debug.log"
#endif
static wchar_t debug_log_path[MAX_PATH];
static volatile LONG debug_log_enabled;
static inline int debug_log_on(void){return InterlockedCompareExchange(&debug_log_enabled,0,0)!=0;}

/* Replace everything from a drive or network path up to a quote or the end of the line. */
static void debug_log_redact(char *line){
    static const char mark[]="[path]";
    char *out=line;
    for(const char *p=line;*p;){
        char c=(char)(*p|32);
        int letter_before=out>line&&(((out[-1]|32)>='a'&&(out[-1]|32)<='z')||(out[-1]>='0'&&out[-1]<='9'));
        int drive=c>='a'&&c<='z'&&p[1]==':'&&(p[2]=='\\'||p[2]=='/')&&!letter_before;
        int network=p[0]=='\\'&&p[1]=='\\';
        if(!drive&&!network){*out++=*p++;continue;}
        const char *end=p;while(*end&&*end!='"'&&*end!='\r'&&*end!='\n')++end;
        /* The mark can be longer than a very short path; keep the line inside its own length. */
        for(const char *m=mark;*m&&out<end;++m)*out++=*m;
        p=end;
    }
    *out=0;
}
static void debug_log_write(const char *part,const char *text){
    if(!debug_log_on())return;
    SYSTEMTIME t;GetLocalTime(&t);
    char line[1200];
    int n=snprintf(line,sizeof(line),"%02u:%02u:%02u.%03u %5lu %-7s | %s",t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,
        (unsigned long)GetCurrentThreadId(),part,text);
    if(n<0)return;
    debug_log_redact(line);
    log_file_append(debug_log_path,line);
}
static __attribute__((format(printf,2,3))) void debug_logf(const char *part,const char *format,...){
    if(!debug_log_on())return;
    char text[1024];va_list args;va_start(args,format);int n=vsnprintf(text,sizeof(text),format,args);va_end(args);
    if(n>=0)debug_log_write(part,text);
}
/* "folder" ends without a backslash. */
static int debug_log_start_in(const wchar_t *folder,const wchar_t *settings,const wchar_t *file){
    wchar_t path[MAX_PATH],value[4];
    InterlockedExchange(&debug_log_enabled,0);
    size_t length=wcslen(folder),a=wcslen(settings),b=wcslen(file);
    if(length+(a>b?a:b)+2>MAX_PATH)return 0;
    lstrcpyW(path,folder);lstrcatW(path,L"\\");lstrcatW(path,settings);
    DWORD n=GetEnvironmentVariableW(L"UFC6_OVERLAY_DEBUG",value,4);
    int on=n==1&&(value[0]==L'0'||value[0]==L'1')?value[0]==L'1':GetPrivateProfileIntW(L"Menu",L"DebugLog",0,path)==1;
    if(!on)return 0;
    lstrcpyW(debug_log_path,folder);lstrcatW(debug_log_path,L"\\");lstrcatW(debug_log_path,file);
    InterlockedExchange(&debug_log_enabled,1);
    return 1;
}
static int debug_log_start(HMODULE module){
    wchar_t folder[MAX_PATH];DWORD n=GetModuleFileNameW(module,folder,MAX_PATH);
    wchar_t *slash=n&&n<MAX_PATH?wcsrchr(folder,L'\\'):NULL;if(!slash)return 0;
    *slash=0;return debug_log_start_in(folder,DEBUG_LOG_SETTINGS,DEBUG_LOG_FILE);
}
#endif
