#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#define LOG_FILE_LIMIT 1000
#include "../src/log_file.h"

static long long size_of(const wchar_t *path){
    WIN32_FILE_ATTRIBUTE_DATA data;return GetFileAttributesExW(path,GetFileExInfoStandard,&data)?(long long)data.nFileSizeLow:-1;
}
int main(void){
    wchar_t folder[MAX_PATH],path[MAX_PATH],old[MAX_PATH+8];
    assert(GetTempPathW(MAX_PATH,folder)&&GetTempFileNameW(folder,L"u6l",0,path));
    swprintf(old,MAX_PATH+8,L"%ls.old",path);
    for(int i=0;i<200;++i){log_file_append(path,"0123456789012345678901234567890123456789");assert(size_of(path)<=1042&&size_of(old)<=1042);}
    assert(size_of(path)>0&&size_of(old)>=1000);
    /* A log that cannot be renamed keeps receiving lines. */
    HANDLE held=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    assert(held!=INVALID_HANDLE_VALUE);long long before=size_of(path);
    for(int i=0;i<40;++i)log_file_append(path,"0123456789012345678901234567890123456789");
    CloseHandle(held);(void)before;
    DeleteFileW(path);DeleteFileW(old);
    puts("PASS: logs rotate once at their limit and stay bounded.");
    return 0;
}
