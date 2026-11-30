#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <shellapi.h>
#include <wchar.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "southpaw_avatar.h"
#include "avatar_readback.h"

static const wchar_t owner[]=L"UFC6SouthpawAvatarRepair";
static void repair_log(const char *stage,DWORD code){
    wchar_t path[MAX_PATH];if(!GetModuleFileNameW(NULL,path,MAX_PATH))return;
    wchar_t *slash=wcsrchr(path,L'\\');if(!slash)return;
    wcscpy(slash+1,L"ufc6-avatar-repair.log");
    HANDLE f=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_ALWAYS,0,NULL);
    if(f!=INVALID_HANDLE_VALUE){char line[200];SYSTEMTIME t;GetSystemTime(&t);
        int n=snprintf(line,sizeof(line),"%04u-%02u-%02uT%02u:%02u:%02uZ pid=%lu %s code=%lu\r\n",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,GetCurrentProcessId(),stage,code);
        DWORD written;WriteFile(f,line,(DWORD)n,&written,NULL);FlushFileBuffers(f);CloseHandle(f);}
}
static void message(wchar_t *out,size_t count,const wchar_t *text){if(out&&count)lstrcpynW(out,text,(int)count);}
static void marker_path(const wchar_t *dir,wchar_t *out){swprintf(out,MAX_PATH,L"%ls\\ufc6-avatar-readback.state",dir);}
BOOL southpaw_avatar_is_dir(const wchar_t *dir){
    if(!dir||wcslen(dir)>MAX_PATH-48)return FALSE;
    wchar_t exe[MAX_PATH];swprintf(exe,MAX_PATH,L"%ls\\southpaw.exe",dir);
    DWORD a=GetFileAttributesW(exe);return a!=INVALID_FILE_ATTRIBUTES&&!(a&FILE_ATTRIBUTE_DIRECTORY);
}
int southpaw_avatar_mode(const wchar_t *dir){
    wchar_t path[MAX_PATH],value[64];marker_path(dir,path);
    if(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES)return AVATAR_READBACK_OFF;
    GetPrivateProfileStringW(L"AvatarReadback",L"Owner",L"",value,64,path);
    if(wcscmp(value,owner))return -1;
    int mode=GetPrivateProfileIntW(L"AvatarReadback",L"Mode",-1,path);
    return mode==AVATAR_READBACK_REPAIR||mode==AVATAR_READBACK_ALWAYS?mode:-1;
}
static char *read_ini(const wchar_t *path,DWORD *size,WIN32_FILE_ATTRIBUTE_DATA *stamp){
    if(!GetFileAttributesExW(path,GetFileExInfoStandard,stamp)||stamp->nFileSizeHigh||stamp->nFileSizeLow>4*1024*1024||
       (stamp->dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_READONLY)))return NULL;
    HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);if(f==INVALID_HANDLE_VALUE)return NULL;
    *size=stamp->nFileSizeLow;char *text=calloc((size_t)*size+1,1);DWORD got=0;
    BOOL ok=text&&ReadFile(f,text,*size,&got,NULL)&&got==*size;CloseHandle(f);
    if(!ok){free(text);return NULL;}
    if(memchr(text,0,*size)){free(text);return NULL;} /* Qt UTF-8 only; don't rewrite an unknown encoding. */
    return text;
}
static int section_line(const char *line,size_t n){
    if(n>=3&&(unsigned char)line[0]==0xef&&(unsigned char)line[1]==0xbb&&(unsigned char)line[2]==0xbf){line+=3;n-=3;}
    while(n&&(line[n-1]=='\r'||line[n-1]=='\n'||line[n-1]==' '))--n;
    return n==20&&!memcmp(line,"[GameConfigurations]",20);
}
static int value(const char *ini,const char *key,char *out,size_t capacity){
    int inside=0;
    for(const char *p=ini;*p;){const char *end=strchr(p,'\n');if(!end)end=p+strlen(p);else ++end;
        if(*p=='['||((unsigned char)p[0]==0xef&&strlen(p)>3&&p[3]=='['))inside=section_line(p,(size_t)(end-p));
        if(inside&&!strncmp(p,key,strlen(key))&&p[strlen(key)]=='='){
            const char *start=p+strlen(key)+1,*last=end;while(last>start&&(last[-1]=='\r'||last[-1]=='\n'))--last;
            size_t n=(size_t)(last-start);if(n>=capacity)return 0;memcpy(out,start,n);out[n]=0;return 1;
        }p=end;
    }return 0;
}
static int find_game(const char *ini,char *prefix,char *game){
    char count_text[16],key[64],path[2048];int size=value(ini,"size",count_text,sizeof(count_text))?atoi(count_text):0,found=0;
    if(size<1||size>1024)return 0;
    for(int i=1;i<=size;++i){snprintf(key,sizeof(key),"%d\\game_path",i);
        if(!value(ini,key,path,sizeof(path))){snprintf(key,sizeof(key),"%d\\basedir",i);if(!value(ini,key,path,sizeof(path)))continue;}
        if(strstr(path,"PPSA23566")){if(++found>1)return 0;snprintf(prefix,32,"%d\\",i);strcpy(game,path);}
    }return found==1;
}
static int boolean(const char *text){return !strcmp(text,"true")||!strcmp(text,"1")?1:!strcmp(text,"false")||!strcmp(text,"0")?0:-2;}
/* Change only two ASCII keys; copy every unrelated UTF-8 byte verbatim. */
static BOOL patch_ini(const wchar_t *path,const char *text,DWORD size,const WIN32_FILE_ATTRIBUTE_DATA *stamp,
                      const char *key1,const char *v1,const char *key2,const char *v2){
    char *out=malloc((size_t)size+512);if(!out)return FALSE;size_t used=0;int inside=0,seen[2]={0,0},section=0;
    const char *keys[]={key1,key2},*values[]={v1,v2},*newline=strstr(text,"\r\n")?"\r\n":"\n";
    for(const char *p=text;;){const char *end=*p?strchr(p,'\n'):p;if(!end)end=p+strlen(p);else if(*p)++end;
        int header=*p=='['||((unsigned char)p[0]==0xef&&strlen(p)>3&&p[3]=='[');
        if(inside&&(header||!*p)){
            if(used&&out[used-1]!='\n'&&((!seen[0]&&v1)||(!seen[1]&&v2)))used+=(size_t)sprintf(out+used,"%s",newline);
            for(int k=0;k<2;++k)if(!seen[k]&&values[k])used+=(size_t)sprintf(out+used,"%s=%s%s",keys[k],values[k],newline);
            inside=0;
        }
        if(!*p)break;
        if(header){inside=section_line(p,(size_t)(end-p));if(inside&&++section>1){free(out);return FALSE;}}
        int match=-1;for(int k=0;k<2;++k)if(inside&&!strncmp(p,keys[k],strlen(keys[k]))&&p[strlen(keys[k])]=='=')match=k;
        if(match>=0){if(seen[match]){free(out);return FALSE;}seen[match]=1;if(values[match])used+=(size_t)sprintf(out+used,"%s=%s%s",keys[match],values[match],newline);}
        else{memcpy(out+used,p,(size_t)(end-p));used+=(size_t)(end-p);}p=end;
    }
    if(section!=1){free(out);return FALSE;}
    wchar_t temp[MAX_PATH+64];swprintf(temp,MAX_PATH+64,L"%ls.avatar-%lu.tmp",path,GetCurrentProcessId());
    HANDLE f=CreateFileW(temp,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);DWORD wrote=0;
    BOOL ok=f!=INVALID_HANDLE_VALUE&&WriteFile(f,out,(DWORD)used,&wrote,NULL)&&wrote==used&&FlushFileBuffers(f);
    if(f!=INVALID_HANDLE_VALUE)CloseHandle(f);free(out);
    WIN32_FILE_ATTRIBUTE_DATA current;
    ok=ok&&GetFileAttributesExW(path,GetFileExInfoStandard,&current)&&current.nFileSizeLow==stamp->nFileSizeLow&&
        !CompareFileTime(&current.ftLastWriteTime,&stamp->ftLastWriteTime);
    if(ok)ok=MoveFileExW(temp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    if(!ok)DeleteFileW(temp);return ok;
}
BOOL southpaw_avatar_apply(const wchar_t *dir,const wchar_t *ini,int mode,wchar_t *error,size_t count){
    message(error,count,L"Southpaw portrait settings could not be updated.");
    if(!southpaw_avatar_is_dir(dir)||mode<0||mode>AVATAR_READBACK_ALWAYS||wcslen(ini)>MAX_PATH-64)return FALSE;
    DWORD size;WIN32_FILE_ATTRIBUTE_DATA stamp;char *text=read_ini(ini,&size,&stamp);if(!text)return FALSE;
    char prefix[32],game[2048],k1[64],k2[64],raw[32];wchar_t state[MAX_PATH],wide_game[2048];marker_path(dir,state);
    if(!find_game(text,prefix,game)||!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,game,-1,wide_game,2048)){free(text);message(error,count,L"Could not identify one UFC 6 entry in Southpaw settings.");return FALSE;}
    snprintf(k1,sizeof(k1),"%sreadback_linear_images",prefix);snprintf(k2,sizeof(k2),"%scustom_settings",prefix);
    int current=southpaw_avatar_mode(dir),old1=value(text,k1,raw,sizeof(raw))?boolean(raw):-1,old2=value(text,k2,raw,sizeof(raw))?boolean(raw):-1;
    if(current<0||old1< -1||old2< -1){free(text);message(error,count,L"Unknown portrait settings; no changes made.");return FALSE;}
    if(current){wchar_t recorded[2048],slot[32],expected_slot[32];GetPrivateProfileStringW(L"AvatarReadback",L"Game",L"",recorded,2048,state);
        GetPrivateProfileStringW(L"AvatarReadback",L"Slot",L"",slot,32,state);MultiByteToWideChar(CP_UTF8,0,prefix,-1,expected_slot,32);
        if(wcscmp(recorded,wide_game)||wcscmp(slot,expected_slot)||old1!=1||old2!=1){free(text);message(error,count,L"Southpaw settings changed during repair; existing settings kept.");return FALSE;}
        if(mode){wchar_t v[8];swprintf(v,8,L"%d",mode);free(text);return WritePrivateProfileStringW(L"AvatarReadback",L"Mode",v,state);}
        old1=GetPrivateProfileIntW(L"AvatarReadback",L"OriginalReadback",-2,state);old2=GetPrivateProfileIntW(L"AvatarReadback",L"OriginalCustom",-2,state);
        BOOL ok=old1>=-1&&old1<=1&&old2>=-1&&old2<=1&&patch_ini(ini,text,size,&stamp,k1,old1<0?NULL:old1?"true":"false",k2,old2<0?NULL:old2?"true":"false");
        free(text);if(ok)ok=DeleteFileW(state);return ok;
    }
    if(!mode){free(text);return TRUE;}
    static LONG backup_serial;
    wchar_t backup[MAX_PATH+64];swprintf(backup,MAX_PATH+64,L"%ls.avatar-backup-%llu-%lu-%ld",ini,(unsigned long long)GetTickCount64(),GetCurrentProcessId(),InterlockedIncrement(&backup_serial));
    if(!CopyFileW(ini,backup,TRUE)){free(text);return FALSE;}
    HANDLE f=CreateFileW(state,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);WORD bom=0xfeff;DWORD wrote;
    if(f==INVALID_HANDLE_VALUE){free(text);return FALSE;}
    BOOL ok=WriteFile(f,&bom,2,&wrote,NULL)&&wrote==2;CloseHandle(f);
    wchar_t v1[8],v2[8],vm[8],slot[32];swprintf(v1,8,L"%d",old1);swprintf(v2,8,L"%d",old2);swprintf(vm,8,L"%d",mode);MultiByteToWideChar(CP_UTF8,0,prefix,-1,slot,32);
    ok=ok&&WritePrivateProfileStringW(L"AvatarReadback",L"Owner",owner,state)&&WritePrivateProfileStringW(L"AvatarReadback",L"OriginalReadback",v1,state)&&
        WritePrivateProfileStringW(L"AvatarReadback",L"OriginalCustom",v2,state)&&WritePrivateProfileStringW(L"AvatarReadback",L"Game",wide_game,state)&&
        WritePrivateProfileStringW(L"AvatarReadback",L"Slot",slot,state)&&WritePrivateProfileStringW(L"AvatarReadback",L"Mode",vm,state);
    if(ok)ok=patch_ini(ini,text,size,&stamp,k1,"true",k2,"true");free(text);
    if(!ok)DeleteFileW(state);return ok;
}
static BOOL native_ini(wchar_t *out){
    wchar_t local[MAX_PATH];DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",local,MAX_PATH);
    if(!n||n>MAX_PATH-64)return FALSE;swprintf(out,MAX_PATH,L"%ls\\brotsKytyPS5\\settings\\Kyty.ini",local);
    return GetFileAttributesW(out)!=INVALID_FILE_ATTRIBUTES;
}
static HANDLE matching_process(DWORD pid,const wchar_t *exe){
    HANDLE p=OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);if(!p)return NULL;
    wchar_t path[MAX_PATH];DWORD n=MAX_PATH;
    if(!QueryFullProcessImageNameW(p,0,path,&n)||lstrcmpiW(path,exe)){CloseHandle(p);return NULL;}return p;
}
static DWORD parent_pid(void){
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(snap==INVALID_HANDLE_VALUE)return 0;
    PROCESSENTRY32W p={.dwSize=sizeof(p)};DWORD parent=0;
    if(Process32FirstW(snap,&p))do{if(p.th32ProcessID==GetCurrentProcessId()){parent=p.th32ParentProcessID;break;}}while(Process32NextW(snap,&p));
    CloseHandle(snap);return parent;
}
static BOOL CALLBACK close_launcher(HWND window,LPARAM pid){
    DWORD found=0;GetWindowThreadProcessId(window,&found);
    if(found==(DWORD)pid&&IsWindowVisible(window)&&!GetWindow(window,GW_OWNER))PostMessageW(window,WM_CLOSE,0,0);return TRUE;
}
/* Quote one Windows argv item, including embedded quotes and trailing slashes. */
static BOOL append_argument(wchar_t *command,size_t capacity,const wchar_t *argument){
    size_t n=wcslen(command);if(n+3>=capacity)return FALSE;if(n)command[n++]=L' ';command[n++]=L'"';
    for(const wchar_t *p=argument;;){size_t slashes=0;while(*p==L'\\'){++slashes;++p;}
        size_t copies=(*p==L'"'||!*p)?slashes*2:slashes;
        if(n+copies+3>=capacity)return FALSE;while(copies--)command[n++]=L'\\';
        if(!*p)break;if(*p==L'"')command[n++]=L'\\';command[n++]=*p++;
    }
    command[n++]=L'"';command[n]=0;return TRUE;
}
static BOOL repair_game_command(const wchar_t *original,const wchar_t *ini,wchar_t *command,size_t capacity){
    DWORD bytes;WIN32_FILE_ATTRIBUTE_DATA stamp;char prefix[32],path[2048],key[64],raw[32];
    char *settings=read_ini(ini,&bytes,&stamp);if(!settings)return FALSE;
    BOOL found=find_game(settings,prefix,path);snprintf(key,sizeof(key),"%sreadback_linear_images",found?prefix:"");
    int readback=found&&value(settings,key,raw,sizeof(raw))?boolean(raw):0;free(settings);
    if(!found||readback<0)return FALSE;
    int argc;wchar_t **argv=CommandLineToArgvW(original,&argc);if(!argv||argc<2){if(argv)LocalFree(argv);return FALSE;}
    command[0]=0;BOOL ok=TRUE;
    for(int i=0;i<argc&&ok;++i){
        if(i>0&&!wcscmp(argv[i],L"--readback-linear-images")){if(++i>=argc){ok=FALSE;break;}continue;}
        ok=append_argument(command,capacity,argv[i]);
    }
    ok=ok&&append_argument(command,capacity,L"--readback-linear-images")&&append_argument(command,capacity,readback?L"true":L"false");
    LocalFree(argv);return ok;
}
static BOOL request_restart(HWND game,HMODULE module,int mode,wchar_t *error,size_t count){
    message(error,count,L"Could not prepare Southpaw portrait repair; settings kept.");
    wchar_t dir[MAX_PATH],exe[MAX_PATH],helper[MAX_PATH],ini[MAX_PATH],event[120],command[32768];
    if(!GetModuleFileNameW(module,dir,MAX_PATH))return FALSE;wchar_t *slash=wcsrchr(dir,L'\\');if(!slash)return FALSE;*slash=0;
    if(!southpaw_avatar_is_dir(dir)||(mode>=0&&!native_ini(ini))){message(error,count,L"Southpaw settings were not found.");return FALSE;}
    DWORD bytes;WIN32_FILE_ATTRIBUTE_DATA stamp;char prefix[32],path[2048];
    char *settings=mode>=0?read_ini(ini,&bytes,&stamp):NULL;BOOL valid=mode<0||(settings&&find_game(settings,prefix,path));free(settings);
    if(!valid){message(error,count,L"Could not identify one writable UFC 6 entry in Southpaw settings.");return FALSE;}
    swprintf(exe,MAX_PATH,L"%ls\\southpaw.exe",dir);swprintf(helper,MAX_PATH,L"%ls\\ufc6_menu_restart.exe",dir);
    DWORD parent=parent_pid();HANDLE launcher=matching_process(parent,exe);if(launcher)CloseHandle(launcher);else parent=0;
    if(!parent){wchar_t inherited[32];
        if(GetEnvironmentVariableW(L"UFC6_SOUTHPAW_FRONTEND_PID",inherited,32)){DWORD candidate=wcstoul(inherited,NULL,10);
            launcher=candidate?matching_process(candidate,exe):NULL;if(launcher){parent=candidate;CloseHandle(launcher);}}
    }
    swprintf(event,120,L"Local\\UFC6AvatarRepair_%lu_%llu",GetCurrentProcessId(),(unsigned long long)GetTickCount64());HANDLE ready=CreateEventW(NULL,TRUE,FALSE,event);if(!ready)return FALSE;
    swprintf(command,32768,L"\"%ls\" %ls %lu %lu %d \"%ls\"",helper,mode<0?L"--southpaw-restart":L"--southpaw-avatar",GetCurrentProcessId(),parent,mode,event);
    if(!append_argument(command,32768,GetCommandLineW())){CloseHandle(ready);return FALSE;}
    STARTUPINFOW si={.cb=sizeof(si)};PROCESS_INFORMATION pi={0};
    DWORD flags=DETACHED_PROCESS|CREATE_NEW_PROCESS_GROUP|CREATE_BREAKAWAY_FROM_JOB;
    BOOL ok=CreateProcessW(helper,command,NULL,NULL,FALSE,flags,NULL,dir,&si,&pi);
    if(!ok&&GetLastError()==ERROR_ACCESS_DENIED){
        repair_log("helper breakaway unavailable; retry detached",GetLastError());
        ok=CreateProcessW(helper,command,NULL,NULL,FALSE,DETACHED_PROCESS|CREATE_NEW_PROCESS_GROUP,NULL,dir,&si,&pi);
    }
    repair_log(ok?"helper launched":"helper launch failed",ok?pi.dwProcessId:GetLastError());
    if(ok){CloseHandle(pi.hThread);HANDLE waits[]={ready,pi.hProcess};ok=WaitForMultipleObjects(2,waits,FALSE,5000)==WAIT_OBJECT_0;CloseHandle(pi.hProcess);}
    if(ok)ok=PostMessageW(game,WM_CLOSE,0,0);CloseHandle(ready);
    if(!ok)message(error,count,L"Southpaw repair helper could not start; settings kept.");return ok;
}
BOOL southpaw_avatar_request(HWND game,HMODULE module,int mode,wchar_t *error,size_t count){return request_restart(game,module,mode,error,count);}
BOOL southpaw_restart_request(HWND game,HMODULE module){wchar_t error[160];return request_restart(game,module,-1,error,160);}
int southpaw_avatar_helper(int argc,wchar_t **argv){
    if(argc<2)return -1;
    BOOL restart=!wcscmp(argv[1],L"--southpaw-restart");
    if(!restart&&wcscmp(argv[1],L"--southpaw-avatar"))return -1;
    repair_log("helper entered",0);
    if(argc!=7&&!(argc==6&&!restart))return 2;
    wchar_t *end;DWORD pid=wcstoul(argv[2],&end,10);if(*end||!pid)return 2;
    DWORD parent=wcstoul(argv[3],&end,10);if(*end||parent==pid)return 2;
    int mode=(int)wcstol(argv[4],&end,10);if(*end||(restart?mode!=-1:(mode<0||mode>2))||wcsncmp(argv[5],L"Local\\UFC6AvatarRepair_",wcslen(L"Local\\UFC6AvatarRepair_")))return 2;
    wchar_t dir[MAX_PATH],exe[MAX_PATH],ini[MAX_PATH];if(!GetModuleFileNameW(NULL,dir,MAX_PATH))return 2;wchar_t *slash=wcsrchr(dir,L'\\');if(!slash)return 2;*slash=0;
    swprintf(exe,MAX_PATH,L"%ls\\southpaw.exe",dir);if((!restart&&!native_ini(ini))||!southpaw_avatar_is_dir(dir))return 2;
    if(argc==7){int n;wchar_t **launch=CommandLineToArgvW(argv[6],&n);BOOL valid=launch&&n>1&&!lstrcmpiW(launch[0],exe);if(launch)LocalFree(launch);if(!valid)return 2;}
    HANDLE game=matching_process(pid,exe),launcher=parent?matching_process(parent,exe):NULL,ready=OpenEventW(EVENT_MODIFY_STATE,FALSE,argv[5]);
    if(!game||(parent&&!launcher)||!ready){repair_log("process/event verification failed",GetLastError());if(game)CloseHandle(game);if(launcher)CloseHandle(launcher);if(ready)CloseHandle(ready);return 2;}
    repair_log("waiting for game exit",pid);
    SetEvent(ready);CloseHandle(ready);DWORD result=WaitForSingleObject(game,60000);CloseHandle(game);
    repair_log("game wait finished",result);
    if(result==WAIT_OBJECT_0&&launcher&&!restart){repair_log("closing launcher",parent);
        ULONGLONG deadline=GetTickCount64()+30000;
        do{EnumWindows(close_launcher,(LPARAM)parent);result=WaitForSingleObject(launcher,100);}
        while(result==WAIT_TIMEOUT&&GetTickCount64()<deadline);
        repair_log("launcher wait finished",result);
    }if(launcher)CloseHandle(launcher);
    if(result!=WAIT_OBJECT_0)return 4; /* No configuration writes while Qt can still overwrite them. */
    wchar_t error[160];BOOL ok=restart||southpaw_avatar_apply(dir,ini,mode,error,160);
    repair_log(restart?"restart settings unchanged":ok?"settings applied":"settings apply failed",ok?0:GetLastError());
    if(!ok){wchar_t log[MAX_PATH];swprintf(log,MAX_PATH,L"%ls\\ufc6-avatar-repair-error.txt",dir);HANDLE f=CreateFileW(log,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,0,NULL);if(f!=INVALID_HANDLE_VALUE){DWORD n;WriteFile(f,error,(DWORD)(wcslen(error)*sizeof(wchar_t)),&n,NULL);CloseHandle(f);}}
    wchar_t command[32768];
    if(restart)lstrcpynW(command,argv[6],32768);
    else if(ok&&argc==7){if(!repair_game_command(argv[6],ini,command,32768)){repair_log("restored game arguments invalid",0);return 5;}}
    else swprintf(command,32768,L"\"%ls\"",exe);
    wchar_t inherited[32];swprintf(inherited,32,L"%lu",parent);
    SetEnvironmentVariableW(L"UFC6_SOUTHPAW_FRONTEND_PID",restart&&parent?inherited:NULL);
    STARTUPINFOW si={.cb=sizeof(si)};PROCESS_INFORMATION pi={0};
    BOOL launched=CreateProcessW(exe,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,dir,&si,&pi);if(launched){CloseHandle(pi.hThread);CloseHandle(pi.hProcess);}
    repair_log(launched?(argc==7?"game started":"launcher started"):"relaunch failed",launched?pi.dwProcessId:GetLastError());
    return ok&&launched?0:5;
}
