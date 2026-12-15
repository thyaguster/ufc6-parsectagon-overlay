#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <windows.h>
#include "../src/launch_config.h"
int wmain(int argc,wchar_t **argv){
    assert(argc==2);wchar_t root[1024],bin[1100],ini[1200],self[1024],exe[1100];
    assert(GetFullPathNameW(argv[1],1024,root,NULL));CreateDirectoryW(root,NULL);
    swprintf(bin,1100,L"%ls\\bin",root);assert(CreateDirectoryW(bin,NULL));
    swprintf(ini,1200,L"%ls\\ufc6-quit-menu.ini",bin);GetModuleFileNameW(NULL,self,1024);
    swprintf(exe,1100,L"%ls\\UFC6.exe",root);assert(CopyFileW(self,exe,TRUE));
    LaunchConfig c,loaded;assert(launch_config_load(bin,&c)&&!c.custom&&c.wait_parent&&launch_config_valid(&c));
    assert(!wcscmp(c.arguments,L"--play --headless --ui-lang en"));
    assert(WritePrivateProfileStringW(L"Menu",L"UIScale",L"175",ini));
    assert(WritePrivateProfileStringW(L"Other",L"Keep",L"untouched",ini));
    c.custom=1;c.wait_parent=0;wcscpy(c.arguments,L"\"C:\\game data\\ação.elf\" --label \"a \\\"quote\\\"\"");
    assert(launch_config_save(ini,&c));assert(launch_config_load(bin,&loaded));
    assert(loaded.custom&&!loaded.wait_parent&&!wcscmp(loaded.arguments,c.arguments)&&!wcscmp(loaded.executable,c.executable));
    assert(GetPrivateProfileIntW(L"Menu",L"UIScale",0,ini)==175);
    wchar_t value[100];GetPrivateProfileStringW(L"Other",L"Keep",L"",value,100,ini);assert(!wcscmp(value,L"untouched"));
    wchar_t command[LAUNCH_PATH+LAUNCH_ARGS+8];assert(launch_config_command(&loaded,command,sizeof(command)/sizeof(command[0])));
    assert(wcsstr(command,L"ação.elf")&&wcsstr(command,L"--label"));assert(!launch_config_command(&loaded,command,5));
    wcscpy(c.executable,L"relative.exe");assert(!launch_config_valid(&c)&&!launch_config_save(ini,&c));
    assert(launch_config_load(bin,&c)&&!wcscmp(c.arguments,loaded.arguments));
    assert(WritePrivateProfileStringW(L"Launch",L"WorkingDirectory",L"",ini));assert(launch_config_load(bin,&c)&&!wcscmp(c.directory,root));
    assert(WritePrivateProfileStringW(L"Launch",L"Mode",L"unknown",ini));assert(!launch_config_load(bin,&c));
    assert(WritePrivateProfileStringW(L"Menu",L"ButtonIcons",L"PlayStation",ini));
    assert(WritePrivateProfileStringW(L"Menu",L"AutoDetectInputIcons",L"0",ini));
    assert(WritePrivateProfileStringW(L"Menu",L"GuideButtonOpensMenu",L"0",ini));
    assert(WritePrivateProfileStringW(L"Menu",L"ControllerAccess",L"Player1",ini));
    assert(WritePrivateProfileStringW(L"Menu",L"LongevityProtection",L"1",ini));
    assert(WritePrivateProfileStringW(L"Menu",L"TrainingRewardMultiplier",L"5",ini));
    assert(WritePrivateProfileStringW(L"Keybinds",L"ScreenshotKey",L"0x0000017b",ini));
    assert(WritePrivateProfileStringW(L"Menu",L"ThemeChoice",L"2",ini));
    assert(WritePrivateProfileStringW(L"Menu",L"StartupShortMovie",L"1",ini));
    assert(WritePrivateProfileStringW(L"Menu",L"StartupSkipPopups",L"1",ini));
    assert(WritePrivateProfileStringW(L"Menu",L"SkipStartupSplashes",L"1",ini));
    assert(WritePrivateProfileStringW(L"Menu",L"MuteWhenUnfocused",L"1",ini));
    assert(WritePrivateProfileStringW(L"Menu",L"ReplayStepIndex",L"6",ini));
    assert(overlay_settings_reset(ini)&&launch_config_load(bin,&c)&&!c.custom&&c.wait_parent);
    assert(GetPrivateProfileIntW(L"Menu",L"AutoDetectInputIcons",0,ini)==1);
    assert(GetPrivateProfileIntW(L"Menu",L"SkipStartupSplashes",0,ini)==1 && GetPrivateProfileIntW(L"Menu",L"SuppressOnlineNotices",0,ini)==1);
    assert(GetPrivateProfileIntW(L"Menu",L"MuteWhenUnfocused",1,ini)==0&&GetPrivateProfileIntW(L"Menu",L"ReplayStepIndex",6,ini)==0);
    assert(GetPrivateProfileIntW(L"Menu",L"StartupShortMovie",1,ini)==0&&GetPrivateProfileIntW(L"Menu",L"StartupSkipPopups",1,ini)==0);
    assert(GetPrivateProfileIntW(L"Menu",L"LongevityProtection",1,ini)==0);
    assert(GetPrivateProfileIntW(L"Menu",L"TrainingRewardMultiplier",0,ini)==1);
    assert(GetPrivateProfileIntW(L"Menu",L"ThemeChoice",1,ini)==0);
    assert(GetPrivateProfileIntW(L"Keybinds",L"ScreenshotKey",0,ini)==0);
    assert(GetPrivateProfileIntW(L"Menu",L"UIScale",0,ini)==100&&GetPrivateProfileIntW(L"Menu",L"GuideButtonOpensMenu",0,ini)==1);
    GetPrivateProfileStringW(L"Menu",L"ButtonIcons",L"",value,100,ini);assert(!wcscmp(value,L"Xbox"));
    GetPrivateProfileStringW(L"Menu",L"ControllerAccess",L"",value,100,ini);assert(!wcscmp(value,L"Either"));
    GetPrivateProfileStringW(L"Other",L"Keep",L"",value,100,ini);assert(!wcscmp(value,L"untouched"));
    assert(WritePrivateProfileStringW(L"Menu",L"UIScale",L"225",ini));WritePrivateProfileStringW(NULL,NULL,NULL,ini);
    assert(SetFileAttributesW(ini,FILE_ATTRIBUTE_READONLY));assert(!overlay_settings_reset(ini));
    assert(SetFileAttributesW(ini,FILE_ATTRIBUTE_NORMAL));assert(GetPrivateProfileIntW(L"Menu",L"UIScale",0,ini)==225);
    /* Reset clears live tuning but keeps pinned favorites. */
    const wchar_t *tuned[]={L"FightSpeed",L"FightRuleset",L"AiFightStyle",L"BloodGoreLevel",L"HideReferee",L"RefStoppageMode",L"NoDoctorStoppages",L"MoveXpMultiplier"};
    for(int i=0;i<8;++i)assert(WritePrivateProfileStringW(L"Menu",tuned[i],L"4",ini));
    assert(WritePrivateProfileStringW(L"Menu",L"Favorites",L"stamina",ini)&&overlay_settings_reset(ini));
    for(int i=0;i<8;++i)assert(GetPrivateProfileIntW(L"Menu",tuned[i],77,ini)==77);
    wchar_t kept[32];GetPrivateProfileStringW(L"Menu",L"Favorites",L"",kept,32,ini);assert(!wcscmp(kept,L"stamina"));
    /* A staged save appears all at once, refuses to overwrite a newer file, and leaves nothing behind. */
    SettingsStage stage;
    assert(settings_stage_begin(ini,&stage)&&WritePrivateProfileStringW(L"Menu",L"FightSpeed",L"1",stage.path));
    assert(GetPrivateProfileIntW(L"Menu",L"FightSpeed",77,ini)==77);
    assert(settings_stage_commit(ini,&stage)&&GetPrivateProfileIntW(L"Menu",L"FightSpeed",77,ini)==1);
    wchar_t used[LAUNCH_PATH+80];
    assert(settings_stage_begin(ini,&stage)&&WritePrivateProfileStringW(L"Menu",L"FightSpeed",L"3",stage.path));wcscpy(used,stage.path);
    assert(WritePrivateProfileStringW(L"Menu",L"External",L"a longer value",ini));WritePrivateProfileStringW(NULL,NULL,NULL,ini);
    assert(!settings_stage_commit(ini,&stage)&&GetLastError()==ERROR_RETRY);
    assert(GetPrivateProfileIntW(L"Menu",L"FightSpeed",77,ini)==1&&GetFileAttributesW(used)==INVALID_FILE_ATTRIBUTES);
    DeleteFileW(ini);DeleteFileW(exe);RemoveDirectoryW(bin);RemoveDirectoryW(root);
    puts("PASS: PORTHEON defaults, Unicode/quoted arguments, atomic persistence, unrelated settings, invalid/missing paths and working-folder fallback.");return 0;
}
