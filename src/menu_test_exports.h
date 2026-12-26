/* Part of quit_menu.c, which includes this file once and owns the shared state.
   Entry points for the test DLL. Included only with QUIT_MENU_TEST. */
static void fake_button(void *c,int id,uint32_t button,bool down) {(void)c;(void)id;(void)button;(void)down;}
static void fake_disconnect(void *c,int id){(void)c;(void)id;}
static void fake_axis(void *c,int id,int a,int v) {(void)c;(void)id;(void)a;(void)v;}
__declspec(dllexport) void MenuTestStart(HWND owner) {
    test_mode = 1; game_window = owner; original_button = fake_button; original_axis = fake_axis;original_disconnect=fake_disconnect;
    HANDLE h = CreateThread(NULL,0,worker,NULL,0,NULL); if (h) CloseHandle(h);
}
/* Worker timer ticks started so far. Posted messages (MenuTestToggle) are handled before the
   next tick, so once two more ticks have started, one whole tick ran after them. -1 when the worker
   is not running: before MenuTestStart, or after the host window is gone (the worker then stops). */
__declspec(dllexport) int MenuTestWorkerTicks(void){return test_mode&&IsWindow(game_window)?(int)InterlockedCompareExchange(&test_worker_ticks,0,0):-1;}
__declspec(dllexport) void MenuTestButton(uint32_t button,int down) {hooked_button((void*)1,1,button,down != 0);}
__declspec(dllexport) void MenuTestButtonDevice(int id,uint32_t button,int down){hooked_button((void*)1,id,button,down!=0);}
__declspec(dllexport) void MenuTestPlayers(int primary,int secondary){EnterCriticalSection(&lock);test_primary_id=primary;test_secondary_id=secondary;refresh_native_players();LeaveCriticalSection(&lock);}
__declspec(dllexport) int MenuTestTextClips(int reset){int value=test_text_clips;if(reset)test_text_clips=0;return value;}
__declspec(dllexport) int MenuTestGameIcons(void){return test_game_icons|(test_game_icon_applies<<8);}
__declspec(dllexport) int MenuTestLongevity(void){return career.longevity_requested;}
__declspec(dllexport) int MenuTestCheatEnabled(int which){return which>=0&&which<LIVE_COUNT?live_enabled[which]:-1;}
__declspec(dllexport) int MenuTestCheatStatus(int which,int value){if(which<0||which>=LIVE_COUNT)return -1;EnterCriticalSection(&lock);if(value>=0&&value<=LIVE_GAME){test_live_status[which]=value;if(value==LIVE_OFF)test_live_requested[which]=0;else if(value==LIVE_ON)test_live_requested[which]=1;}LeaveCriticalSection(&lock);refresh_live_cheats();return live_status[which];}
__declspec(dllexport) int MenuTestFolderRequests(void){return test_folder_requests;}
__declspec(dllexport) void MenuTestScreenshotName(wchar_t *out,int count){EnterCriticalSection(&lock);if(count>0)lstrcpynW(out,last_screenshot_name,count);LeaveCriticalSection(&lock);}
__declspec(dllexport) void MenuTestSettingsMode(int legacy){EnterCriticalSection(&lock);menu.settings_legacy=legacy!=0;LeaveCriticalSection(&lock);}
__declspec(dllexport) void MenuTestLayoutStyle(int style){EnterCriticalSection(&lock);if(style>=0&&style<LAYOUT_COUNT)menu.layout_style=style;LeaveCriticalSection(&lock);}
__declspec(dllexport) void MenuTestCapturePage(int page,int tab,int selection,int fpv){
    EnterCriticalSection(&lock);
    if(page>=PAGE_MAIN&&page<=PAGE_FAVORITE_SEARCH&&tab>=0&&tab<TOPBAR_COUNT){
        menu.page=page;menu.topbar_tab=tab;menu.selection=selection;menu.fpv_mode=fpv;
        menu.visible=1;menu.draining=0;menu.armed=0;
        menu.settings_subtab=0;menu.cheats_subtab=0;menu.photo_subtab=0;menu.stat_category=0;
        if(menu_is_top_edge_layout(&menu)){
            const int sections[]={PAGE_APPEARANCE,PAGE_CONTROLS,PAGE_GAME_SETTINGS,PAGE_TOOLS};
            for(int i=0;i<4;++i)if(page==sections[i]){
                menu.page=PAGE_MAIN;menu.topbar_tab=TOPBAR_SETTINGS;menu.settings_subtab=i;
            }
        }
    }
    LeaveCriticalSection(&lock);
}
__declspec(dllexport) void MenuTestCaptureSubtabs(int cheats,int stats){
    EnterCriticalSection(&lock);
    if(cheats>=0&&cheats<=4)menu.cheats_subtab=cheats;
    if(stats>=0&&stats<=3)menu.stat_category=stats;
    LeaveCriticalSection(&lock);
}
__declspec(dllexport) void MenuTestLegacySettings(void){EnterCriticalSection(&lock);menu.settings_legacy=1;menu.page=PAGE_SETTINGS;menu.selection=0;menu.visible=1;menu.armed=0;LeaveCriticalSection(&lock);}
__declspec(dllexport) void MenuTestRendererGate(int required){test_require_renderer=required;InterlockedExchange(&vulkan_active,0);}
__declspec(dllexport) void MenuTestWelcome(int older){EnterCriticalSection(&lock);menu_show(&menu);menu.page=PAGE_WELCOME;installed_game_version.known=1;installed_game_version.older_than_01006=older;wcscpy(installed_game_version.label,older?L"01.005.000":L"01.006.000");LeaveCriticalSection(&lock);}
__declspec(dllexport) int MenuTestWindowSize(void){return preferences.window_size;}
__declspec(dllexport) void MenuTestPhotoHelp(int active,int ps,int frozen){EnterCriticalSection(&lock);test_photo_help_override=active;menu.photo_active=active;menu.auto_icons=0;menu.photo_frozen=frozen;menu.photo_hud=1;menu.photo_cage=1;menu.photo_fov=55;menu.visible=0;menu.draining=0;menu.playstation_icons=ps;toast_until=0;LeaveCriticalSection(&lock);}
__declspec(dllexport) int MenuTestVisibleRows(void){return menu_visible_rows(&menu);}
__declspec(dllexport) int MenuTestLobbyStatus(void){EnterCriticalSection(&lock);int state=lobby_view.connected?1:lobby_view.error[0]?-1:0;LeaveCriticalSection(&lock);return state;}
__declspec(dllexport) void MenuTestLobbyHome(void){EnterCriticalSection(&lock);menu.page=PAGE_LOBBY_HOME;menu.selection=0;menu.online_takeover=1;menu.lobby_columns=4;menu.visible=1;menu.armed=1;LeaveCriticalSection(&lock);}
__declspec(dllexport) void MenuTestLobbyCompact(void){EnterCriticalSection(&lock);menu.online_takeover=0;menu.lobby_columns=0;LeaveCriticalSection(&lock);}
__declspec(dllexport) int MenuTestPage(void){EnterCriticalSection(&lock);int page=menu.page;LeaveCriticalSection(&lock);return page;}
__declspec(dllexport) int MenuTestSelection(void){EnterCriticalSection(&lock);int row=menu.selection;LeaveCriticalSection(&lock);return row;}
__declspec(dllexport) int MenuTestSetting(void){EnterCriticalSection(&lock);int id=menu_setting_page(menu.page)&&menu.selection<menu_rows(&menu)?menu_setting_id(menu.page,menu.selection):-1;LeaveCriticalSection(&lock);return id;}
__declspec(dllexport) void MenuTestPhotoHudStyle(int style){EnterCriticalSection(&lock);if(style>=0&&style<=4)menu.photo_hud_style=style;LeaveCriticalSection(&lock);}
__declspec(dllexport) int MenuTestLobbyCount(void){EnterCriticalSection(&lock);int count=menu.lobby_room_count;LeaveCriticalSection(&lock);return count;}
__declspec(dllexport) void MenuTestLobbyAge(unsigned seconds,int connected,wchar_t *out,int count){if(!out||count<=0)return;LobbySnapshot sample={.connected=connected,.updated_at=1000};lobby_age_label(&sample,1000ULL+seconds*1000ULL,out,(size_t)count);}
__declspec(dllexport) int MenuTestLobbyHover(int x,int y){EnterCriticalSection(&lock);int hovered=lobby_hit_logical(x,y);if(hovered>=0)menu.selection=hovered;LeaveCriticalSection(&lock);return hovered;}
__declspec(dllexport) int MenuTestLobbyClick(int x,int y){EnterCriticalSection(&lock);int clicked=lobby_click_logical(x,y);LeaveCriticalSection(&lock);return clicked;}
__declspec(dllexport) void MenuTestLobbyOpenURL(wchar_t *out,int count){if(count<=0||!out)return;EnterCriticalSection(&lock);lstrcpynW(out,test_lobby_url,count);LeaveCriticalSection(&lock);}
__declspec(dllexport) int MenuTestFontSize(void){return preferences.font_size;}
__declspec(dllexport) int MenuTestBoxStyle(void){return preferences.box_style;}
__declspec(dllexport) void MenuTestStatus(const wchar_t *message){status(message);}
__declspec(dllexport) int MenuTestThemeChoice(void){return preferences.theme_choice;}
__declspec(dllexport) uint32_t MenuTestThemeAccent(void){return current_theme.accent;}
__declspec(dllexport) void MenuTestKey(int vk,int down){if(vk>=0&&vk<256)test_keys[vk]=(unsigned char)(down!=0);}
__declspec(dllexport) uint32_t MenuTestBinding(int id,int keyboard){return id>=0&&id<BIND_COUNT?(keyboard?preferences.actions[id].key:preferences.actions[id].pad):0;}
__declspec(dllexport) void MenuTestInvokeBinding(int id){PostThreadMessageW(ui_thread,WM_BINDING_ACTION,id,0);}
__declspec(dllexport) int MenuTestBackendPreferences(void){CareerSnapshot value;career_cheats_snapshot(&value);return value.longevity_requested|((int)value.training_multiplier<<8);}
__declspec(dllexport) int MenuTestAccess(void){EnterCriticalSection(&lock);int value=menu.first_player_only;LeaveCriticalSection(&lock);return value;}
__declspec(dllexport) int MenuTestPlayer(void){EnterCriticalSection(&lock);int value=raw_navigation&&raw_owner>=0?raw_owner+1:menu_device>=0?native_player(&devices[menu_device]):0;LeaveCriticalSection(&lock);return value;}
__declspec(dllexport) void MenuTestRedirected(int value){InterlockedExchange(&test_gamebar_redirected,value!=0);PostThreadMessageW(ui_thread,WM_TIMER,1,0);}
__declspec(dllexport) int MenuTestConflict(void){EnterCriticalSection(&lock);int value=gamebar_conflict;LeaveCriticalSection(&lock);return value;}
__declspec(dllexport) int MenuTestGameBar(void){EnterCriticalSection(&lock);int value=menu.gamebar_shortcut;LeaveCriticalSection(&lock);return value;}
__declspec(dllexport) void MenuTestAxisDevice(int id,int axis,int value){hooked_axis((void*)1,id,axis,value);}
__declspec(dllexport) void MenuTestDisconnect(int id){hooked_disconnect((void*)1,id);}
__declspec(dllexport) void MenuTestRawPad(int slot,int buttons,int connected){if(slot<0||slot>=4)return;test_raw_input=1;raw_states[slot].Gamepad.wButtons=(WORD)buttons;raw_connected[slot]=connected;PostThreadMessageW(ui_thread,WM_TIMER,1,0);}
__declspec(dllexport) void MenuTestGuide(int down){test_guide=down;PostThreadMessageW(ui_thread,WM_TIMER,1,0);}
__declspec(dllexport) int MenuTestOwner(void){return menu_device;}
__declspec(dllexport) void MenuTestToggle(void) {PostThreadMessageW(ui_thread,WM_MENU_TOGGLE,0,0);}
__declspec(dllexport) int MenuTestSnapshot(void) {
    EnterCriticalSection(&lock);
    int result=menu.selection|(menu.playstation_icons<<4)|(menu.visible<<8)|(menu.page<<12)|(menu.capturing<<20);
    LeaveCriticalSection(&lock);return result;
}
__declspec(dllexport) uint32_t MenuTestShortcut(void){EnterCriticalSection(&lock);uint32_t result=menu_shortcut(&menu);LeaveCriticalSection(&lock);return result;}
__declspec(dllexport) void MenuTestScreenshot(void){request_screenshot();}
__declspec(dllexport) void MenuTestScreenshotOverlay(void){request_screenshot_mode(1);}
__declspec(dllexport) int MenuTestPerformanceSaves(void){return test_performance_saves;}
__declspec(dllexport) int MenuTestPerformanceRestarts(void){return test_performance_restarts;}
__declspec(dllexport) int MenuTestScreenshotUI(void){EnterCriticalSection(&lock);int value=menu.screenshot_include_ui;LeaveCriticalSection(&lock);return value;}
__declspec(dllexport) void MenuTestScreenshotPath(wchar_t *out,int size){EnterCriticalSection(&lock);if(size>0)lstrcpynW(out,last_screenshot_path?last_screenshot_path:L"",size);LeaveCriticalSection(&lock);}
__declspec(dllexport) int MenuTestShutdownRemaining(void){EnterCriticalSection(&lock);int seconds=menu.shutdown_countdown?menu.shutdown_seconds:0;LeaveCriticalSection(&lock);return seconds;}
__declspec(dllexport) int MenuTestInputIconMode(void){EnterCriticalSection(&lock);int result=menu_display_icons(&menu)|(menu.auto_icons<<4)|(menu.playstation_icons<<8);LeaveCriticalSection(&lock);return result;}
__declspec(dllexport) void MenuTestSonyIconInput(void){EnterCriticalSection(&lock);if(menu.auto_icons)menu.detected_icons=input_icon_choice(menu.detected_icons,0,0,1,1);LeaveCriticalSection(&lock);}
__declspec(dllexport) int MenuTestGuideEnabled(void){EnterCriticalSection(&lock);int value=menu_guide_enabled(&menu);LeaveCriticalSection(&lock);return value;}
__declspec(dllexport) int MenuTestAutoLaunch(void){EnterCriticalSection(&lock);int value=menu_auto_launch(&menu);LeaveCriticalSection(&lock);return value;}
__declspec(dllexport) int MenuTestScale(void){EnterCriticalSection(&lock);int scale=menu_scale(&menu);LeaveCriticalSection(&lock);return scale;}
