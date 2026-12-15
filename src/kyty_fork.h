/* SPDX-License-Identifier: GPL-2.0-only
 * KytyPS5-UFC6 (github.com/Womack1127/KytyPS5-UFC6) ships this overlay and has its own switch for it:
 * "Online mode (Parsectagon)" starts the game with KYTY_PARSECTAGON=1. Follow that switch there, and
 * leave every other Kyty build alone. Based on the changes KytyPS5-UFC6 published with its releases. */
#ifndef UFC6_KYTY_FORK_H
#define UFC6_KYTY_FORK_H
#include <windows.h>
#include <stdint.h>
#include <wchar.h>
/* Profile 4, KytyPS5-UFC6: every address is found by searching, because each release moves them.
 * The player addresses are 0 when the engine's routing function was not recognized. */
typedef struct {uintptr_t button,axis,disconnect,first,second,second_id;} EngineKytyLayout;
static inline int kyty_fork_host(void){
    wchar_t path[MAX_PATH];DWORD n=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(!n||n>=MAX_PATH)return 0;
    wchar_t *leaf=wcsrchr(path,L'\\');leaf=leaf?leaf+1:path;
    if(_wcsnicmp(leaf,L"kyty_emulator",13))return 0;
    SetLastError(ERROR_SUCCESS);
    if(GetEnvironmentVariableW(L"KYTY_PARSECTAGON",NULL,0)||GetLastError()!=ERROR_ENVVAR_NOT_FOUND)return 1;
    static const wchar_t launcher[]=L"UFC6-Launcher.exe";
    if((size_t)(leaf-path)+sizeof(launcher)/sizeof(launcher[0])>MAX_PATH)return 0;
    lstrcpyW(leaf,launcher);
    DWORD attributes=GetFileAttributesW(path);
    return attributes!=INVALID_FILE_ATTRIBUTES&&!(attributes&FILE_ATTRIBUTE_DIRECTORY);
}
/* Online mode off: no Vulkan layer, hotkeys or controller hooks. */
static inline int kyty_fork_overlay_off(void){
    wchar_t value[4];
    if(!kyty_fork_host())return 0;
    return !(GetEnvironmentVariableW(L"KYTY_PARSECTAGON",value,4)==1&&value[0]==L'1');
}
#endif
