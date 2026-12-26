/* SPDX-License-Identifier: GPL-2.0-only
 * Included once by quit_menu.c: what the debug log records about the program, its windows and the
 * overlay's state. File names only, no folders, window titles or launch arguments. */
static void debug_session(void){
    typedef LONG (WINAPI *VersionFn)(OSVERSIONINFOW *);
    OSVERSIONINFOW windows={.dwOSVersionInfoSize=sizeof(windows)};
    HMODULE ntdll=GetModuleHandleW(L"ntdll.dll");VersionFn version=ntdll?(VersionFn)(void*)GetProcAddress(ntdll,"RtlGetVersion"):NULL;
    if(version)version(&windows);
    SYSTEMTIME now;GetLocalTime(&now);wchar_t path[MAX_PATH]=L"";GetModuleFileNameW(NULL,path,MAX_PATH);
    const wchar_t *name=wcsrchr(path,L'\\');
    debug_logf("session","==== %04u-%02u-%02u overlay %s in %.80ls, Windows %lu.%lu.%lu, process %lu ====",now.wYear,now.wMonth,now.wDay,
        UFC6_OVERLAY_VERSION,name?name+1:L"unknown",windows.dwMajorVersion,windows.dwMinorVersion,windows.dwBuildNumber,(unsigned long)GetCurrentProcessId());
    log_file_append(log_path,"Debug log is on.");
    static const wchar_t *const names[]={L"KYTY_PARSECTAGON",L"VK_LAYER_PATH",L"VK_ADD_LAYER_PATH",L"VK_ADD_IMPLICIT_LAYER_PATH",L"VK_INSTANCE_LAYERS",L"VK_LOADER_LAYERS_DISABLE",L"DISABLE_VULKAN_OBS_CAPTURE"};
    for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);++i)
        debug_logf("session","environment %ls=%s",names[i],GetEnvironmentVariableW(names[i],NULL,0)?"set":"not set");
}
static void debug_southpaw_line(const char *line){debug_log_write("pad",line);}
static void debug_window(const char *title,HWND window){
    if(!debug_log_on())return;
    wchar_t cls[80]=L"";RECT r={0};GetClassNameW(window,cls,80);GetClientRect(window,&r);
    debug_logf("window","%s: class=%ls size=%ldx%ld visible=%d minimized=%d owned=%d style=0x%lx",title,cls,r.right,r.bottom,
        IsWindowVisible(window)!=0,IsIconic(window)!=0,GetWindow(window,GW_OWNER)!=NULL,(unsigned long)GetWindowLongPtrW(window,GWL_STYLE));
}
static BOOL CALLBACK debug_window_found(HWND window,LPARAM count){
    DWORD pid=0;GetWindowThreadProcessId(window,&pid);
    if(pid!=GetCurrentProcessId())return TRUE;
    debug_window("Candidate",window);return ++*(int*)count<24;
}
static void debug_windows(void){
    if(!debug_log_on())return;
    int count=0;debug_log_write("window","No game window yet; a visible, unowned SDL_app window is needed. This program has:");
    EnumWindows(debug_window_found,(LPARAM)&count);
    if(!count)debug_log_write("window","no windows");
}
/* Everything loaded from outside Windows, plus the system's Vulkan and controller files. */
static void debug_modules(void){
    if(!debug_log_on())return;
    typedef BOOL (WINAPI *EnumFn)(HANDLE,HMODULE*,DWORD,DWORD*);
    EnumFn list=(EnumFn)(void*)GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"K32EnumProcessModules");
    static HMODULE modules[1024];DWORD bytes=0;wchar_t windows[MAX_PATH];UINT length=GetWindowsDirectoryW(windows,MAX_PATH);
    if(!list||!length||length>=MAX_PATH||!list(GetCurrentProcess(),modules,sizeof(modules),&bytes))return;
    unsigned count=bytes/sizeof(HMODULE);if(count>1024)count=1024;
    for(unsigned i=0;i<count;++i){
        wchar_t path[MAX_PATH];DWORD n=GetModuleFileNameW(modules[i],path,MAX_PATH);if(!n||n>=MAX_PATH)continue;
        const wchar_t *name=wcsrchr(path,L'\\');name=name?name+1:path;
        int system=!_wcsnicmp(path,windows,length);
        if(!system||!_wcsnicmp(name,L"vulkan",6)||!_wcsnicmp(name,L"xinput",6)||!_wcsnicmp(name,L"dinput",6)||!_wcsicmp(name,L"version.dll")||!_wcsicmp(name,L"winmm.dll"))
            debug_logf("module","%.100ls%s",name,system?" (Windows)":"");
    }
}
/* One line whenever something that decides "does the overlay open and who gets the input" changes. */
static void debug_state(void){
    static uint64_t next;static char previous[300];static int pad_seen;
    if(!debug_log_on())return;
    for(int i=0;i<4;++i)if(raw_connected[i]&&raw_states[i].Gamepad.wButtons)pad_seen|=1<<i;
    if(GetTickCount64()<next)return;
    next=GetTickCount64()+500;
    int pads=0,devices_used=0;char line[300];
    for(int i=0;i<4;++i)pads|=raw_connected[i]?1<<i:0;
    int active=foreground(),redirected=input_redirected(),renderer=renderer_input_ready();
    EnterCriticalSection(&lock);
    for(int i=0;i<16;++i)devices_used+=devices[i].used!=0;
    snprintf(line,sizeof(line),"foreground=%d gamebar=%d vulkan=%d menu=%d page=%d photo=%d draining=%d xinput=0x%x xinput_pressed=0x%x engine_pads=%d engine_controller=%d player1=%d player2=%d",
        active,redirected,renderer,menu.visible,menu.page,menu.photo_active,menu.draining,pads,pad_seen,devices_used,native_manager!=NULL,native_primary_id,native_secondary_id);
    LeaveCriticalSection(&lock);
    if(strcmp(line,previous)){lstrcpynA(previous,line,sizeof(previous));debug_log_write("state",line);}
}
#if !defined(QUIT_MENU_TEST)&&!defined(UFC4_OVERLAY)
static void debug_engine_line(const char *line){debug_log_write("engine",line);}
static void debug_normal_line(const char *line){log_line(line);}
/* Reads the whole program file, so it has its own thread. An engine nobody recognized is described in
 * the normal log too: that is the first thing needed to support a new fork. */
static DWORD WINAPI debug_engine_worker(void *known){
    EngineReportLine detail=debug_log_on()?debug_engine_line:NULL;
    if(known){
        engine_report_program(debug_engine_line,"Recognized engine");
        EngineKytyLayout kyty=engine_kyty_layout(),pro=engine_pro_layout();
        debug_logf("engine","profile=%d pro_button=0x%llx pro_disconnect=0x%llx pro_player1=0x%llx pro_player2=0x%llx fork_button=0x%llx fork_player1=0x%llx fork_player2=0x%llx",engine_fingerprint(),
            (unsigned long long)pro.button,(unsigned long long)pro.disconnect,(unsigned long long)pro.first,(unsigned long long)pro.second,
            (unsigned long long)kyty.button,(unsigned long long)kyty.first,(unsigned long long)kyty.second);
        return 0;
    }
    EngineIdentity id;int named=engine_report_identify(&id);
    if(named)engine_report_identity_line(debug_normal_line,"Unrecognized engine",&id);
    if(southpaw_input_is_host()){southpaw_input_describe(debug_normal_line);return 0;}
    char summary[400]="";
    engine_report_compare_into(debug_normal_line,detail,summary,sizeof(summary));
    /* Plain Kyty runs every game, so its builds are not UFC 6 engines; the overlay works there through
     * the Vulkan layer. Everything else unrecognized (PORTHEON updates, KytyPS5-UFC6 updates, new forks)
     * is reported once, so support can be added before people find out the hard way. */
    if(named&&!(!lstrcmpiA(id.program,"kyty_emulator.exe")&&!kyty_fork_host()))
        log_line(engine_ping_send(&id,summary,UFC6_OVERLAY_VERSION,GetPrivateProfileIntW(L"Menu",L"EngineReports",1,settings_path)!=0));
    return 0;
}
static void debug_engine_start(int known){
    if(known&&!debug_log_on())return;
    HANDLE thread=CreateThread(NULL,0,debug_engine_worker,(void*)(intptr_t)known,0,NULL);if(thread)CloseHandle(thread);
}
#else
static void debug_engine_start(int known){(void)known;}
#endif
