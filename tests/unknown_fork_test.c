/* SPDX-License-Identifier: GPL-2.0-only
 * Build as "newfork.exe" beside the overlay files: a game program the overlay has never seen.
 * Checks that the logs say which program it is, with the debug log off and on. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <vulkan/vulkan.h>
static char content[65536];
static const char *read_all(const wchar_t *name){
    HANDLE f=CreateFileW(name,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,0,NULL);DWORD got=0;content[0]=0;
    if(f==INVALID_HANDLE_VALUE)return NULL;
    ReadFile(f,content,sizeof(content)-1,&got,NULL);content[got]=0;CloseHandle(f);return content;
}
static int logged(const wchar_t *file,const char *text){
    for(int i=0;i<200;++i){if(read_all(file)&&strstr(content,text))return 1;Sleep(100);}
    printf("%ls never said: %s\n%s\n",file,text,content);return 0;
}
int wmain(int argc,wchar_t **argv){
    int debug=argc>1&&!lstrcmpW(argv[1],L"debug");wchar_t folder[MAX_PATH],core[MAX_PATH];
    GetModuleFileNameW(NULL,folder,MAX_PATH);*wcsrchr(folder,L'\\')=0;SetCurrentDirectoryW(folder);
    DeleteFileW(L"ufc6-quit-menu.log");DeleteFileW(L"ufc6-quit-menu-vulkan.log");DeleteFileW(L"ufc6-overlay-debug.log");DeleteFileW(L"ufc6-quit-menu.ini");
    if(debug){HANDLE f=CreateFileW(L"ufc6-quit-menu.ini",GENERIC_WRITE,0,NULL,CREATE_ALWAYS,0,NULL);DWORD n;WriteFile(f,"[Menu]\r\nDebugLog=1\r\n",20,&n,NULL);CloseHandle(f);}
    lstrcpyW(core,folder);lstrcatW(core,L"\\version.dll");
    if(!LoadLibraryW(core)){puts("The overlay core did not load");return 1;}
    if(!logged(L"ufc6-quit-menu.log","Unrecognized engine: program=newfork.exe version=")||!logged(L"ufc6-quit-menu.log","Controller functions found"))return 1;
    /* Vulkan is optional: GitHub's machines have no driver. */
    HMODULE loader=LoadLibraryW(L"vulkan-1.dll");int vulkan=0;
    PFN_vkCreateInstance create=loader?(PFN_vkCreateInstance)(void*)((PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(loader,"vkGetInstanceProcAddr"))(VK_NULL_HANDLE,"vkCreateInstance"):NULL;
    VkInstanceCreateInfo info={.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};VkInstance instance;
    if(create&&create(&info,NULL,&instance)==VK_SUCCESS){
        vulkan=1;if(!logged(L"ufc6-quit-menu-vulkan.log","Overlay not shown: newfork.exe is not a game program it knows."))return 1;
    }
    if(!debug){
        if(read_all(L"ufc6-overlay-debug.log")){puts("The debug log must be off by default");return 1;}
    }else{
        if(!logged(L"ufc6-overlay-debug.log","session | ====")||!logged(L"ufc6-overlay-debug.log","Section .text")||!logged(L"ufc6-overlay-debug.log","Unrecognized engine: program=newfork.exe")||
           (vulkan&&!logged(L"ufc6-overlay-debug.log","vulkan  | Instance: result=0")))return 1;
        char path[MAX_PATH];WideCharToMultiByte(CP_UTF8,0,folder,-1,path,MAX_PATH,NULL,NULL);read_all(L"ufc6-overlay-debug.log");
        if(strstr(content,path)||strstr(content,":\\")){puts("The debug log contains a path");return 1;}
    }
    printf("PASS: unknown program described in the logs (debug log %s, Vulkan %s).\n",debug?"on":"off",vulkan?"checked":"not available");return 0;
}
