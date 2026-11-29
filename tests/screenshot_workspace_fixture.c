/* Keep real PNG encoder output inside the isolated GPU test directory. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
PWSTR menu_screenshot_directory(void){
    DWORD count=GetCurrentDirectoryW(0,NULL);
    if(!count)return NULL;
    PWSTR result=CoTaskMemAlloc((size_t)count*sizeof(wchar_t));
    if(result&&!GetCurrentDirectoryW(count,result)){CoTaskMemFree(result);return NULL;}
    return result;
}
