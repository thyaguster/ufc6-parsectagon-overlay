#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "southpaw_avatar.h"
#include "avatar_readback.h"
#include "menu_state.h"

static void put(const wchar_t *path,const char *bytes){
    HANDLE f=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,0,NULL);assert(f!=INVALID_HANDLE_VALUE);
    DWORD n;assert(WriteFile(f,bytes,(DWORD)strlen(bytes),&n,NULL)&&n==strlen(bytes));CloseHandle(f);
}
static void get(const wchar_t *path,char *bytes,size_t size){
    HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);assert(f!=INVALID_HANDLE_VALUE);
    DWORD n;assert(ReadFile(f,bytes,(DWORD)size-1,&n,NULL));bytes[n]=0;CloseHandle(f);
}
int main(void){
    wchar_t temp[MAX_PATH],dir[MAX_PATH],ini[MAX_PATH],exe[MAX_PATH],error[160],state[MAX_PATH];
    GetTempPathW(MAX_PATH,temp);swprintf(dir,MAX_PATH,L"%lssouthpaw-avatar-%lu",temp,GetCurrentProcessId());assert(CreateDirectoryW(dir,NULL));
    swprintf(ini,MAX_PATH,L"%ls\\Kyty.ini",dir);swprintf(exe,MAX_PATH,L"%ls\\southpaw.exe",dir);swprintf(state,MAX_PATH,L"%ls\\ufc6-avatar-readback.state",dir);put(exe,"");
    const char *original="[Launcher]\r\ngame_dirs=E:/Jogos/a\xc3\xa7\xc3\xa3o\r\n[GameConfigurations]\r\n1\\name=EA SPORTS\xe2\x84\xa2 UFC\xc2\xae 6\r\n1\\game_path=E:/Jogos/PPSA23566-app0-files\r\n1\\readback_linear_images=false\r\n1\\readback_tiled_images=false\r\n1\\custom_settings=false\r\n1\\upscaler=1\r\nsize=1\r\n[Other]\r\nuntouched=yes\r\n";
    char result[4096];put(ini,original);
    assert(southpaw_avatar_apply(dir,ini,AVATAR_READBACK_REPAIR,error,160));
    assert(avatar_readback_mode(dir)==AVATAR_READBACK_REPAIR);
    get(ini,result,sizeof(result));assert(strstr(result,"1\\readback_linear_images=true")&&strstr(result,"1\\custom_settings=true"));
    assert(strstr(result,"1\\readback_tiled_images=false")&&strstr(result,"1\\upscaler=1")&&strstr(result,"EA SPORTS\xe2\x84\xa2 UFC\xc2\xae 6"));
    assert(southpaw_avatar_apply(dir,ini,AVATAR_READBACK_ALWAYS,error,160));
    assert(southpaw_avatar_mode(dir)==AVATAR_READBACK_ALWAYS);
    /* An unrelated setting changed during repair must survive restoration. */
    char *setting=strstr(result,"upscaler=1");assert(setting);setting[9]='2';put(ini,result);
    assert(southpaw_avatar_apply(dir,ini,AVATAR_READBACK_OFF,error,160));
    get(ini,result,sizeof(result));assert(strstr(result,"1\\readback_linear_images=false")&&strstr(result,"1\\custom_settings=false")&&strstr(result,"upscaler=2"));
    assert(southpaw_avatar_mode(dir)==AVATAR_READBACK_OFF);
    /* Missing per-game overrides must be removed again, not forced to false. */
    put(ini,"[GameConfigurations]\n1\\game_path=E:/PPSA23566\nsize=1\n");
    assert(southpaw_avatar_apply(dir,ini,1,error,160));assert(southpaw_avatar_apply(dir,ini,0,error,160));
    get(ini,result,sizeof(result));assert(!strstr(result,"readback_linear")&&!strstr(result,"custom_settings"));
    put(ini,"[GameConfigurations]\n1\\game_path=E:/PPSA23566\n2\\game_path=E:/PPSA23566-other\nsize=2\n");
    assert(!southpaw_avatar_apply(dir,ini,1,error,160));
    put(ini,original);put(state,"[AvatarReadback]\nOwner=SomeoneElse\nMode=1\n");
    assert(!southpaw_avatar_apply(dir,ini,1,error,160));get(ini,result,sizeof(result));assert(!strcmp(result,original));assert(DeleteFileW(state));
    MenuState menu={0};menu_return_setting(&menu,SETTING_AVATAR_REPAIR);assert(menu.page==PAGE_GAME_SETTINGS&&menu.selection==6);
    assert(menu_setting_id(PAGE_GAME_SETTINGS,6)==SETTING_AVATAR_REPAIR);
    for(int i=0;i<3;++i)assert(menu_setting_id(PAGE_EXPERIMENTAL,i)!=SETTING_AVATAR_REPAIR);
    menu=(MenuState){.visible=1,.armed=1,.page=PAGE_AVATAR_REPAIR};
    assert(menu_button(&menu,PAD_B,1)==MENU_CHANGED&&menu.page==PAGE_GAME_SETTINGS&&menu.selection==6);
    menu=(MenuState){.visible=1,.armed=1,.page=PAGE_AVATAR_ALWAYS};
    assert(menu_button(&menu,PAD_B,1)==MENU_CHANGED&&menu.page==PAGE_EXPERIMENTAL&&menu.selection==1);
    menu=(MenuState){.visible=1,.armed=1,.page=PAGE_EXPERIMENTAL};
    assert(menu_button(&menu,PAD_B,1)==MENU_CHANGED&&menu.page==PAGE_GAME_SETTINGS&&menu.selection==7);
    puts("PASS: Southpaw repair/finish, UTF-8 preservation, per-game scope, missing override restoration, changed unrelated settings, ambiguous game rejection, foreign-state protection and menu location.");
    return 0;
}
