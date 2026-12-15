#ifndef UFC6_LOG_FILE_H
#define UFC6_LOG_FILE_H
#include <windows.h>
#include <wchar.h>
#include <string.h>
/* Append one line. Past the limit the log becomes <name>.old, so each log uses
   at most about twice the limit. If the rename fails, logging just continues. */
#ifndef LOG_FILE_LIMIT
#define LOG_FILE_LIMIT (2*1024*1024)
#endif
static HANDLE log_file_open(const wchar_t *path){
    return CreateFileW(path,FILE_APPEND_DATA|FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                       NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
}
static void log_file_append(const wchar_t *path,const char *line){
    HANDLE file=log_file_open(path);if(file==INVALID_HANDLE_VALUE)return;
    LARGE_INTEGER size;wchar_t old[MAX_PATH+8];
    if(GetFileSizeEx(file,&size)&&size.QuadPart>=LOG_FILE_LIMIT&&wcslen(path)<MAX_PATH){
        wcscpy(old,path);wcscat(old,L".old");CloseHandle(file);
        MoveFileExW(path,old,MOVEFILE_REPLACE_EXISTING);
        file=log_file_open(path);if(file==INVALID_HANDLE_VALUE)return;
    }
    DWORD written;WriteFile(file,line,(DWORD)strlen(line),&written,NULL);WriteFile(file,"\r\n",2,&written,NULL);
    CloseHandle(file);
}
#endif
