/* Process-local Vulkan layer bootstrap for sacredfire-game.exe. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <wchar.h>
#include <string.h>
#include <stdint.h>
static HMODULE system_winmm;
static int read_ini_digit(const wchar_t *bin,const char *key,size_t key_len,char max_digit){
    wchar_t ini[MAX_PATH];wsprintfW(ini,L"%ls\\ufc4-quit-menu.ini",bin);
    HANDLE file=CreateFileW(ini,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE){
        wsprintfW(ini,L"%ls\\ufc4_actions.ini",bin);
        file=CreateFileW(ini,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    }
    if(file==INVALID_HANDLE_VALUE)return -1;
    int found=-1;
    char data[16384];DWORD size=0;
    if(ReadFile(file,data,sizeof(data),&size,NULL)&&size<sizeof(data)){
        for(DWORD i=0;i+key_len<size;i++){
            if((i==0||data[i-1]=='\n')&&!memcmp(data+i,key,key_len)&&
               data[i+key_len]>='0'&&data[i+key_len]<=max_digit&&
               (i+key_len+1==size||data[i+key_len+1]=='\r'||data[i+key_len+1]=='\n'))
                found=data[i+key_len]-'0';
        }
    }
    CloseHandle(file);return found;
}
/* The launcher can restore SacredFire's own setting before this DLL loads. */
static int sync_sacredfire_movies(int enabled){
    wchar_t path[MAX_PATH];DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",path,MAX_PATH);
    if(!n||n>=MAX_PATH-34)return -1;
    lstrcatW(path,L"\\UFC4Native\\sacredfire.ini");
    HANDLE file=CreateFileW(path,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
                            NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return -1;
    char data[16384];DWORD size=0,at=0,found=0;int result=-1;
    if(ReadFile(file,data,sizeof(data),&size,NULL)&&size<sizeof(data)){
        const char key[]="skip_movies=";
        for(DWORD i=0;i+sizeof(key)<=size;i++){
            if((i==0||data[i-1]=='\n')&&!memcmp(data+i,key,sizeof(key)-1)&&
               (data[i+sizeof(key)-1]=='0'||data[i+sizeof(key)-1]=='1')&&
               (i+sizeof(key)==size||data[i+sizeof(key)]=='\r'||data[i+sizeof(key)]=='\n')){
                at=i+sizeof(key)-1;found++;
            }
        }
        if(found==1){
            if(data[at]=='0'+enabled)result=0;
            else {
                DWORD written=0;char digit=(char)('0'+enabled);
                if(SetFilePointer(file,(LONG)at,NULL,FILE_BEGIN)!=INVALID_SET_FILE_POINTER&&
                   WriteFile(file,&digit,1,&written,NULL)&&written==1&&FlushFileBuffers(file))result=1;
            }
        }
    }
    CloseHandle(file);return result;
}
#ifdef UFC4_TEST
static void apply_intro_preference(const wchar_t *bin){
    int found=read_intro_preference(bin);
    if(found>=0)SetEnvironmentVariableW(L"BB_SKIP_MOVIES",found?L"1":NULL);
}
#endif
typedef struct{uint64_t offset;uint32_t size;const unsigned char *original,*patched;unsigned char current[6500];} StartupRecord;
static int seek_read(HANDLE file,uint64_t offset,void *data,DWORD size){
    LARGE_INTEGER pos;pos.QuadPart=(LONGLONG)offset;DWORD got=0;
    return SetFilePointerEx(file,pos,NULL,FILE_BEGIN)&&ReadFile(file,data,size,&got,NULL)&&got==size;
}
static int seek_write(HANDLE file,uint64_t offset,const void *data,DWORD size){
    LARGE_INTEGER pos;pos.QuadPart=(LONGLONG)offset;DWORD got=0;
    return SetFilePointerEx(file,pos,NULL,FILE_BEGIN)&&WriteFile(file,data,size,&got,NULL)&&got==size;
}
/* Returns -1 on mismatch/I/O failure, 0 when already synced, 1 when changed. */
static int sync_startup_assets(const wchar_t *archive_path,const wchar_t *bundle_path,int enabled){
    HANDLE bundle=CreateFileW(bundle_path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(bundle==INVALID_HANDLE_VALUE)return -1;
    DWORD length=GetFileSize(bundle,NULL),got=0;
    unsigned char bytes[32768];
    int valid=length!=INVALID_FILE_SIZE&&length<=sizeof(bytes)&&length>=12&&
              ReadFile(bundle,bytes,length,&got,NULL)&&got==length;
    CloseHandle(bundle);
    if(!valid||memcmp(bytes,"UFC4ST01",8)||memcmp(bytes+8,"\3\0\0\0",4))return -1;
    const uint64_t offsets[]={1777552,1850720,4374240};
    const uint32_t sizes[]={2916,2862,6427};
    StartupRecord records[3];size_t cursor=12;
    for(int i=0;i<3;i++){
        if(cursor+12>length)return -1;
        memcpy(&records[i].offset,bytes+cursor,8);cursor+=8;
        memcpy(&records[i].size,bytes+cursor,4);cursor+=4;
        if(records[i].offset!=offsets[i]||records[i].size!=sizes[i]||cursor+2*sizes[i]>length)return -1;
        records[i].original=bytes+cursor;cursor+=sizes[i];
        records[i].patched=bytes+cursor;cursor+=sizes[i];
    }
    if(cursor!=length)return -1;
    HANDLE archive=CreateFileW(archive_path,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
                               NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(archive==INVALID_HANDLE_VALUE)return -1;
    LARGE_INTEGER size;
    if(!GetFileSizeEx(archive,&size)||size.QuadPart<10000000){CloseHandle(archive);return -1;}
    int result=0;
    for(int i=0;i<3;i++){
        StartupRecord *r=&records[i];
        if(!seek_read(archive,r->offset,r->current,r->size)||
           (memcmp(r->current,r->original,r->size)&&memcmp(r->current,r->patched,r->size))){
            CloseHandle(archive);return -1;
        }
    }
    int changed[3]={0};
    for(int i=0;i<3;i++){
        StartupRecord *r=&records[i];const unsigned char *desired=enabled?r->patched:r->original;
        if(!memcmp(r->current,desired,r->size))continue;
        if(!seek_write(archive,r->offset,desired,r->size))goto rollback;
        changed[i]=1;result=1;
    }
    if(result&&!FlushFileBuffers(archive))goto rollback;
    for(int i=0;i<3;i++){
        StartupRecord *r=&records[i];const unsigned char *desired=enabled?r->patched:r->original;
        unsigned char check[6500];
        if(!seek_read(archive,r->offset,check,r->size)||memcmp(check,desired,r->size))goto rollback;
    }
    CloseHandle(archive);return result;
rollback:
    for(int i=0;i<3;i++)if(changed[i])seek_write(archive,records[i].offset,records[i].current,records[i].size);
    FlushFileBuffers(archive);CloseHandle(archive);return -1;
}
static int sync_startup_preference(const wchar_t *bin,int enabled){
    wchar_t list[MAX_PATH],bundle[MAX_PATH],archive_path[1024];
    wsprintfW(list,L"%ls\\ufc4_buttonart_archive.txt",bin);
    wsprintfW(bundle,L"%ls\\ufc4_startup_flow.bin",bin);
    HANDLE file=CreateFileW(list,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return -1;
    char path[1024];DWORD size=0;
    int good=ReadFile(file,path,sizeof(path)-1,&size,NULL)&&size>0&&size<sizeof(path);
    CloseHandle(file);if(!good)return -1;
    while(size&&(path[size-1]=='\r'||path[size-1]=='\n'||path[size-1]==' '))size--;
    path[size]=0;
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path,-1,archive_path,1024))return -1;
    return sync_startup_assets(archive_path,bundle,enabled);
}
#ifdef UFC4_TEST
__declspec(dllexport) void Ufc4TestApplyIntroPreference(const wchar_t *bin){apply_intro_preference(bin);}
__declspec(dllexport) int Ufc4TestSyncSacredfireMovies(int enabled){return sync_sacredfire_movies(enabled);}
__declspec(dllexport) int Ufc4TestSyncStartupAssets(const wchar_t *archive,const wchar_t *bundle,int enabled){return sync_startup_assets(archive,bundle,enabled);}
#endif
static int u4_env_has(const wchar_t *list,const wchar_t *value){
    size_t length=wcslen(value);
    for(const wchar_t *start=list;*start;){
        const wchar_t *end=wcschr(start,L';');size_t count=end?(size_t)(end-start):wcslen(start);
        if(count==length&&!_wcsnicmp(start,value,length))return 1;
        if(!end)break;start=end+1;
    }
    return 0;
}
static int u4_path_merge(wchar_t *value,size_t capacity,const wchar_t *list){
    for(const wchar_t *start=list;*start;){
        const wchar_t *end=wcschr(start,L';');size_t count=end?(size_t)(end-start):wcslen(start);
        if(count){wchar_t part[16000];if(count>=16000)return 0;wmemcpy(part,start,count);part[count]=0;
            if(!u4_env_has(value,part)){size_t used=wcslen(value);if(used+count+2>capacity)return 0;value[used++]=L';';wmemcpy(value+used,part,count+1);}
        }
        if(!end)break;start=end+1;
    }
    return 1;
}
static __declspec(noinline) void enable_layer(HMODULE self){
    wchar_t exe[MAX_PATH],path[MAX_PATH],existing[16000],value[16384];
    if(!GetModuleFileNameW(NULL,exe,MAX_PATH)||!wcsstr(exe,L"sacredfire-game.exe"))return;
    if(!GetModuleFileNameW(self,path,MAX_PATH))return;
    wchar_t *slash=wcsrchr(path,L'\\');if(!slash)return;*slash=0;
    wchar_t required[MAX_PATH];wsprintfW(required,L"%ls\\ufc4_actions_layer.json",path);
    if(GetFileAttributesW(required)==INVALID_FILE_ATTRIBUTES)return;
    lstrcpyW(value,path);
    DWORD n=GetEnvironmentVariableW(L"VK_LAYER_PATH",existing,16000);
    int complete=n<16000&&u4_path_merge(value,16384,n?existing:L"");
    n=GetEnvironmentVariableW(L"VK_ADD_LAYER_PATH",existing,16000);
    complete=complete&&n<16000&&u4_path_merge(value,16384,n?existing:L"");
    if(complete)SetEnvironmentVariableW(L"VK_LAYER_PATH",value);
    if(n<16000&&(!n||!u4_env_has(existing,path))){lstrcpyW(value,path);if(n){lstrcatW(value,L";");lstrcatW(value,existing);}SetEnvironmentVariableW(L"VK_ADD_LAYER_PATH",value);}
    n=GetEnvironmentVariableW(L"VK_ADD_IMPLICIT_LAYER_PATH",existing,16000);
    if(n<16000&&(!n||!u4_env_has(existing,path))){lstrcpyW(value,path);if(n){lstrcatW(value,L";");lstrcatW(value,existing);}SetEnvironmentVariableW(L"VK_ADD_IMPLICIT_LAYER_PATH",value);}
    n=GetEnvironmentVariableW(L"VK_INSTANCE_LAYERS",existing,16000);
    if(n<16000&&(!n||!u4_env_has(existing,L"VK_LAYER_UFC4_actions"))){lstrcpyW(value,L"VK_LAYER_UFC4_actions");if(n){lstrcatW(value,L";");lstrcatW(value,existing);}SetEnvironmentVariableW(L"VK_INSTANCE_LAYERS",value);}
    int preference=read_ini_digit(path,"SkipStartupSplashes=",20,'1');
    if(preference>=0){
        SetEnvironmentVariableW(L"BB_SKIP_MOVIES",preference?L"1":NULL);
        sync_sacredfire_movies(preference);
        sync_startup_preference(path,preference);
    }
    int readback=read_ini_digit(path,"AvatarReadback=",15,'2');
    if(readback>0)SetEnvironmentVariableW(L"BB_READBACK_LINEAR",L"1");
}
MMRESULT WINAPI ProxyTimeBeginPeriod(UINT period){
    if(!system_winmm){wchar_t path[MAX_PATH];GetSystemDirectoryW(path,MAX_PATH);lstrcatW(path,L"\\winmm.dll");system_winmm=LoadLibraryW(path);}
    typedef MMRESULT (WINAPI *Fn)(UINT);Fn original=system_winmm?(Fn)GetProcAddress(system_winmm,"timeBeginPeriod"):NULL;
    return original?original(period):TIMERR_NOCANDO;
}
MMRESULT WINAPI ProxyTimeEndPeriod(UINT period){
    if(!system_winmm){wchar_t path[MAX_PATH];GetSystemDirectoryW(path,MAX_PATH);lstrcatW(path,L"\\winmm.dll");system_winmm=LoadLibraryW(path);}
    typedef MMRESULT (WINAPI *Fn)(UINT);Fn original=system_winmm?(Fn)GetProcAddress(system_winmm,"timeEndPeriod"):NULL;
    return original?original(period):TIMERR_NOCANDO;
}
BOOL WINAPI DllMain(HMODULE self,DWORD reason,LPVOID reserved){(void)reserved;if(reason==DLL_PROCESS_ATTACH){DisableThreadLibraryCalls(self);enable_layer(self);}return TRUE;}
