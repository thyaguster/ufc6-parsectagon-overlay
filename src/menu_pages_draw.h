/* Part of quit_menu.c, which includes this file once and owns the shared state.
   Fight report page, classic menu and every settings, cheats and confirmation page. */
static void draw_fight_report_page(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const FightReportSummary *rep, int conflict, const wchar_t *message) {
    int ps = menu_display_icons(state), style = bindings->box_style;
    RECT panel = { 24, 16, r.right - 24, r.bottom - 16 };
    row_surface(dc, panel, style, style == 3 ? 22 : 12, theme->surface, theme->border);

    RECT eyebrow = { 50, 28, r.right - 260, 54 }, heading = { 50, 50, r.right - 260, 98 };
    text(dc, font_stat_label, L"PARSECTAGON OVERLAY  /  POST-FIGHT REPORT", eyebrow, theme->accent, DT_LEFT | DT_SINGLELINE);
    text(dc, font_title, L"Latest fight report", heading, theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    const wchar_t *state_label = L"Saved locally";
    COLORREF state_fill = RGB(24, 30, 42), state_border = theme->border, state_fg = theme->muted;
    if (!rep->available) { state_label = L"No report"; }
    else if (rep->upload_state == REPORT_UPLOAD_SUBMITTED) { state_label = L"Submitted"; state_fill = RGB(18, 46, 30); state_border = RGB(45, 130, 75); state_fg = RGB(120, 240, 160); }
    else if (rep->upload_state == REPORT_UPLOAD_WAITING) { state_label = L"Waiting to upload"; state_fill = RGB(20, 36, 62); state_border = RGB(60, 120, 210); state_fg = RGB(140, 195, 255); }
    else if (rep->upload_state == REPORT_UPLOAD_NEEDS_REVIEW) { state_label = L"Needs review"; state_fill = RGB(56, 26, 26); state_border = RGB(185, 70, 70); state_fg = RGB(255, 145, 145); }
    RECT badge = { r.right - 242, 46, r.right - 48, 82 };
    row_surface(dc, badge, style, style == 3 ? 14 : 6, state_fill, state_border);
    text(dc, font_small, state_label, badge, state_fg, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    const wchar_t *meta_titles[] = { L"WINNER", L"METHOD", L"ROUND", L"CAPTURED" };
    wchar_t round_buf[48], meta_vals[4][64];
    lstrcpynW(meta_vals[0], rep->available ? rep->winner : L"None", 64);
    lstrcpynW(meta_vals[1], rep->available ? rep->method : L"—", 64);
    if (rep->available && rep->round > 0) swprintf(round_buf, 48, L"R%d (%d:%02d)", rep->round, rep->clock_seconds / 60, rep->clock_seconds % 60);
    else wcscpy(round_buf, L"—");
    lstrcpynW(meta_vals[2], round_buf, 64);
    lstrcpynW(meta_vals[3], rep->available ? rep->capture_time : L"—", 64);

    int card_w = (r.right - 96 - 24) / 4;
    for (int c = 0; c < 4; ++c) {
        int x0 = 48 + c * (card_w + 8);
        RECT box = { x0, 102, x0 + card_w, 164 };
        row_surface(dc, box, style, style == 3 ? 12 : 6, RGB(15, 20, 28), theme->border);
        RECT t = { box.left + 12, box.top + 6, box.right - 12, box.top + 30 };
        RECT v = { box.left + 12, box.top + 30, box.right - 12, box.bottom - 6 };
        text(dc, font_small, meta_titles[c], t, theme->muted, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        text(dc, font_small, meta_vals[c], v, theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    RECT stats_box = { 48, 174, r.right - 48, 320 };
    row_surface(dc, stats_box, style, style == 3 ? 14 : 8, RGB(15, 20, 28), theme->border);
    RECT stats_hdr = { stats_box.left + 16, stats_box.top + 8, stats_box.right - 16, stats_box.top + 34 };
    if (!rep->available) {
        text(dc, font_stat_label, L"FIGHT STATS", stats_hdr, theme->accent, DT_LEFT | DT_SINGLELINE);
        RECT empty = { stats_box.left + 16, stats_box.top + 42, stats_box.right - 16, stats_box.bottom - 14 };
        text(dc, font_main, L"Finish a fight or choose Capture fight report now to record results.", empty, theme->muted, DT_LEFT | DT_WORDBREAK);
    } else if (rep->has_stats) {
        text(dc, font_stat_label, L"AVAILABLE FIGHT STATS  (RED  vs  BLUE)", stats_hdr, theme->accent, DT_LEFT | DT_SINGLELINE);
        wchar_t lines[3][128];
        swprintf(lines[0], 128, L"Knockdowns: %d vs %d   |   Stuns: %d vs %d", rep->red_kd, rep->blue_kd, rep->red_stuns, rep->blue_stuns);
        swprintf(lines[1], 128, L"Sig. Strikes: %d/%d vs %d/%d   |   Total: %d/%d vs %d/%d", rep->red_sig_l, rep->red_sig_a, rep->blue_sig_l, rep->blue_sig_a, rep->red_tot_l, rep->red_tot_a, rep->blue_tot_l, rep->blue_tot_a);
        swprintf(lines[2], 128, L"Takedowns: %d/%d vs %d/%d   |   Control: %ds vs %ds", rep->red_td_l, rep->red_td_a, rep->blue_td_l, rep->blue_td_a, rep->red_ctrl, rep->blue_ctrl);
        for (int s = 0; s < 3; ++s) {
            RECT lr = { stats_box.left + 16, stats_box.top + 38 + s * 32, stats_box.right - 16, stats_box.top + 68 + s * 32 };
            text(dc, font_small, lines[s], lr, theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }
    } else {
        text(dc, font_stat_label, L"RESULT SUMMARY", stats_hdr, theme->accent, DT_LEFT | DT_SINGLELINE);
        RECT note = { stats_box.left + 16, stats_box.top + 38, stats_box.right - 16, stats_box.top + 76 };
        text(dc, font_small, rep->upload_error[0] ? rep->upload_error : L"Result saved. Full fight statistics were not captured for this report.", note, rep->upload_state == REPORT_UPLOAD_NEEDS_REVIEW ? RGB(255, 165, 120) : theme->muted, DT_LEFT | DT_VCENTER | DT_WORDBREAK);
    }

    const wchar_t *retry_label = rep->upload_state == REPORT_UPLOAD_NEEDS_REVIEW ? L"Retry failed upload" : rep->upload_state == REPORT_UPLOAD_SUBMITTED ? L"Re-upload report" : L"Upload report";
    const wchar_t *actions[] = { retry_label, L"Capture fight report now", L"Refresh status", L"Back" };
    const wchar_t *chips[] = { rep->upload_state == REPORT_UPLOAD_NEEDS_REVIEW ? L"Retry" : L"Send", L"Capture", L"Reload", L"Return" };
    for (int i = 0; i < 4; ++i) {
        int top = 332 + i * 50, focused = (i == state->selection);
        RECT row = { 48, top, r.right - 48, top + 42 };
        row_surface(dc, row, style, style == 3 ? 18 : 7, focused ? theme->focus : RGB(15, 20, 28), focused ? theme->focus_border : theme->border);
        if (focused) { RECT marker = { row.left + 1, top + 7, row.left + 4, top + 35 }; HBRUSH b = CreateSolidBrush(theme->accent); FillRect(dc, &marker, b); DeleteObject(b); }
        RECT lb = { row.left + 18, top + 2, row.right - 180, top + 40 }, cb = { row.right - 166, top + 6, row.right - 14, top + 36 };
        text(dc, font_main, actions[i], lb, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        value_chip(dc, cb, chips[i], focused, 0);
    }

    RECT foot = { 48, r.bottom - 58, r.right - 48, r.bottom - 24 };
    draw_modern_footer(dc, foot, state, theme, style, ps, (message && message[0]) ? message : (rep->upload_error[0] ? rep->upload_error : (conflict ? L"Game Bar active" : L"")), 1);
}

static void draw_menu(HDC dc, RECT r) {
    EnterCriticalSection(&lock);paint_theme=current_theme;OverlayPreferences bindings=preferences;frame_font_index=(preferences.font_size-16)/2;LeaveCriticalSection(&lock);
    HBRUSH bg = CreateSolidBrush(paint_theme.background);
    FillRect(dc, &r, bg); DeleteObject(bg);
    SetBkMode(dc, TRANSPARENT);
    CareerSnapshot career_state;MenuState state;FightReportSummary report_snapshot;int save_failed,conflict,owner_player=0,has_owner=0;int ko_state;int cheat_states[LIVE_COUNT],cheat_enabled[LIVE_COUNT];wchar_t message[120],filename[128];
    EnterCriticalSection(&lock);
    ko_state=ko_status;memcpy(cheat_states,live_status,sizeof(cheat_states));memcpy(cheat_enabled,live_enabled,sizeof(cheat_enabled));
    career_state=career;state=menu;report_snapshot=latest_report;LobbySnapshot lobby=lobby_display;int lobby_total=lobby_view.room_count;save_failed=settings_save_failed;conflict=gamebar_conflict;
    lstrcpynW(filename,last_screenshot_name,128);
    if(raw_navigation&&raw_owner>=0){has_owner=1;owner_player=raw_owner+1;}
    else if(menu_device>=0&&devices[menu_device].used){has_owner=1;owner_player=native_player(&devices[menu_device]);}
    lstrcpynW(message,(!screenshot_capturing()&&GetTickCount64()<status_until)?status_text:L"",120);
    if(state.page==PAGE_LOBBY&&!message[0]&&fight_report_last_status[0])
        lstrcpynW(message,fight_report_last_status,120);
    LeaveCriticalSection(&lock);
    if(state.page==PAGE_FIGHT_REPORT){draw_fight_report_page(dc,r,&state,&bindings,&paint_theme,&report_snapshot,conflict,message);return;}
    if(state.page==PAGE_LOBBY_HOME){draw_lobby_home(dc,r,&state,&lobby);return;}
    if(state.page==PAGE_STREAM_PRESETS){draw_stream_presets(dc,r,&state);return;}
    if(state.page==PAGE_HOST_FIGHT){draw_host_fight(dc,r,&state,&lobby);return;}
    if(state.page==PAGE_LOBBY){draw_lobby_dashboard(dc,r,&state,&lobby,lobby_total,message,conflict);return;}
    if(state.page==PAGE_MAIN&&state.layout_style!=LAYOUT_CLASSIC){draw_topbar_menu(dc,r,&state,&bindings,&paint_theme,&career_state,&lobby,cheat_states,cheat_enabled,ko_state,conflict,owner_player,has_owner,message);return;}
    int extra=(int)menu_canvas_height(&state)-(int)MENU_BASE_HEIGHT;
    int selection=state.selection,ps=menu_display_icons(&state);wchar_t icon_reason[512];int icon_state;
#ifdef QUIT_MENU_TEST
    if(test_mode){icon_state=test_game_icons;wcscpy(icon_reason,L"Test game icons; no game files are changed.");}else
#endif
    icon_state=game_icons_status(icon_reason,512);
    wchar_t startup_reason[512];int startup_state;
#ifdef QUIT_MENU_TEST
    if(test_mode){startup_state=GAME_ICONS_PS;lstrcpyW(startup_reason,L"Test startup page; no game assets changed.");}else
#endif
    startup_state=startup_assets_status(startup_reason,512);
    RECT title = {36, 10, r.right - 36, 57};
    int own_header=menu_modern_settings_page(&state); /* These pages draw their own title below. */
    if(!own_header)text(dc,font_title,state.page==PAGE_LOBBY_ACCOUNT?L"Parsectagon account":state.page==PAGE_LOBBY?L"Parsectagon":state.page==PAGE_AVATAR_REPAIR?L"Fix career avatar":state.page==PAGE_AVATAR_ALWAYS?L"Image readback always on":state.page==PAGE_WELCOME?OVERLAY_APP_TITLE:state.page==PAGE_STARTUP?L"Startup screens":state.page==PAGE_STARTUP_CONFIRM?(state.startup_patch_enable?L"Enable startup bypass?":L"Restore startup screens?"):state.page==PAGE_PERFORMANCE?L"Performance":state.page==PAGE_PERFORMANCE_RESTART?L"Save and restart?":state.page==PAGE_PERFORMANCE_DISCARD?L"Discard edits?":state.page==PAGE_PHOTO_EFFECTS?L"Filters & effects":state.page==PAGE_PHOTO_WATERMARK?L"Photo watermark":state.page==PAGE_PHOTO?L"Photo Mode":state.page==PAGE_PHOTO_CONTROLS?L"Photo controls":state.page==PAGE_KEYBINDS?L"Keybinds":state.page==PAGE_BINDING?binding_names[state.binding_action]:state.page==PAGE_THEME?L"Theme":state.page==PAGE_QUIT?L"Quit game?":state.page==PAGE_BACKUPS?L"Savegame backups":state.page==PAGE_GAME_ICONS?L"Game input icons":state.page==PAGE_GAME_ICONS_CONFIRM?(state.game_icons_style==0?L"Apply Xbox icons?":state.game_icons_style==1?L"Apply keyboard icons?":L"Restore PS icons?"):state.page==PAGE_CAREER_ADD?(state.career_kind==CAREER_MOVES?L"Max all learned moves?":state.career_kind==CAREER_GRADES?L"Set all grades to A?":state.career_kind==CAREER_DAYS?L"Refill training days?":state.career_kind==CAREER_FITNESS?L"Restore fitness?":state.career_kind==0?L"Add money?":L"Add skill points?"):state.page==PAGE_CHEATS?L"Cheats":state.page==PAGE_SETTINGS_HOME?L"Settings":state.page==PAGE_APPEARANCE?L"Appearance":state.page==PAGE_CONTROLS?L"Controls":state.page==PAGE_GAME_SETTINGS?L"Game & launcher":state.page==PAGE_EXPERIMENTAL?L"Experimental":state.page==PAGE_TOOLS?L"Files & support":state.page==PAGE_SETTINGS?L"Settings":state.page==PAGE_SCREENSHOT?L"Screenshot saved":state.page==PAGE_RESET?L"Reset settings?":state.page==PAGE_RESTART?L"Restart game?":menu_power_page(&state)?(state.shutdown_countdown?(state.page==PAGE_REBOOT?L"Restarting PC":L"Shutting down PC"):(state.page==PAGE_REBOOT?L"Restart PC?":L"Shut down PC?")):OVERLAY_GAME_NAME,title,RGB(246,247,250),DT_LEFT|DT_SINGLELINE);
    wchar_t owner_label[64];
    if(owner_player>0)swprintf(owner_label,64,L"Player %d",owner_player);
    else wcscpy(owner_label,has_owner?L"Controller":state.first_player_only?L"Waiting for Player 1":L"Waiting for controller");
    RECT owner_rect={330,25,r.right-36,48};if(state.page==PAGE_MAIN||state.page==PAGE_CHEATS||state.page==PAGE_SETTINGS_HOME)text(dc,font_small,owner_label,owner_rect,paint_theme.muted,DT_RIGHT|DT_SINGLELINE);
    RECT sub = {38, 57, r.right - 36, 84};
    wchar_t lobby_detail[128]=L"Browse open rooms, then sign in and request to join in your browser.";
    if(!own_header)text(dc,font_small,conflict?L"Game Bar is using your controller.":state.page==PAGE_LOBBY_ACCOUNT?L"Link in your browser. Only fight reports can be uploaded.":state.page==PAGE_LOBBY?lobby_detail:state.page==PAGE_AVATAR_REPAIR?L"Rebuild a striped Saved Careers portrait.":state.page==PAGE_AVATAR_ALWAYS?L"Experimental: may affect performance. Restart required.":state.page==PAGE_WELCOME?L"Welcome. Review your settings and compatibility.":state.page==PAGE_STARTUP?L"Skip title input and known offline network warnings.":state.page==PAGE_STARTUP_CONFIRM?L"Save progress first. The game will close and relaunch.":state.page==PAGE_PERFORMANCE?L"PORTHEON settings. Restart the game to apply.":state.page==PAGE_PERFORMANCE_RESTART?L"Save these settings and relaunch through PORTHEON.":state.page==PAGE_PERFORMANCE_DISCARD?L"Your performance edits have not been saved.":state.page==PAGE_PHOTO_EFFECTS?L"Live preview in Photo Mode. Left/right adjusts.":state.page==PAGE_PHOTO_WATERMARK?L"Uses your PORTHEON player name. Saved in photos.":state.page==PAGE_PHOTO?L"Free camera, zoom and freeze during a fight.":state.page==PAGE_PHOTO_CONTROLS?L"Close the overlay to control the camera. Esc exits.":state.page==PAGE_KEYBINDS?L"Assign keyboard keys and controller combinations.":state.page==PAGE_BINDING?L"Choose an input to record or clear.":state.page==PAGE_THEME?L"From config follows the launcher theme file.":state.page==PAGE_QUIT?L"Close " OVERLAY_GAME_NAME L" normally through your launcher.":state.page==PAGE_BACKUPS?L"Save in " OVERLAY_GAME_NAME L" first; wait for autosave to finish.":state.page==PAGE_GAME_ICONS?L"Choose game prompts; edit keyboard and controller mappings.":state.page==PAGE_GAME_ICONS_CONFIRM?L"Your game will close and restart through your launcher.":state.page==PAGE_CAREER_ADD?L"Career changes are included in normal game saves.":state.page==PAGE_CHEATS?L"Stamina and health apply to Player 1.":state.page==PAGE_SCREENSHOT?(state.screenshot_overlay?L"Game and overlay saved together.":L"Clean game frame saved. The overlay is excluded."):state.page==PAGE_RESET?L"Restore overlay and launcher defaults?":state.page==PAGE_SETTINGS_HOME?L"Choose a category.":state.page==PAGE_APPEARANCE?L"Theme, size and menu style.":state.page==PAGE_CONTROLS?L"Shortcuts and controller access.":state.page==PAGE_GAME_SETTINGS?L"Launcher, startup screens and game controller icons.":state.page==PAGE_EXPERIMENTAL?L"Experimental game controls and image readback.":state.page==PAGE_TOOLS?L"Screenshots, updates, support and reset.":state.page==PAGE_SETTINGS?L"Customize your overlay":state.page==PAGE_RESTART?L"Close this session and use the saved launcher settings.":menu_power_page(&state)?(state.shutdown_countdown?L"You can still cancel before the countdown ends.":(state.page==PAGE_REBOOT?(menu_auto_launch(&state)?L"Game auto-launch: On. Change in Settings.":L"Game auto-launch: Off. Change in Settings."):L"Close the game and turn off this PC.")):L"What would you like to do?",sub,conflict?RGB(255,196,94):paint_theme.muted,DT_LEFT);
    const wchar_t *welcome_labels[]={L"Continue to overlay"};
    const wchar_t *avatar_repair_labels[]={state.avatar_mode==1?L"Finish repair and restart":state.avatar_mode==2?L"Already enabled":L"Start repair and restart",L"Back"};
    const wchar_t *avatar_always_labels[]={L"Cancel",state.avatar_mode==2?L"Turn Off and restart":L"Turn On and restart"};
    const wchar_t *lobby_account_labels[]={L"Link or change account",L"Unlink this PC",L"Back"};
    const wchar_t *main_labels[]={L"Resume",L"Take screenshot",L"Restart game",L"Cheats",L"Photo Mode",L"Parsectagon",L"Settings",L"Quit game",L"Restart PC",L"Shut down PC"};
    const wchar_t *setting_labels[]={L"Overlay button icons",L"Opening shortcut",L"UI scale",L"Launch " OVERLAY_GAME_NAME L" after PC restart",L"Xbox / Guide button",L"Windows Game Bar shortcut",L"Launcher setup...",L"Controller access",L"Screenshots folder",L"Reset overlay settings...",L"Patch in-game controller icons...",L"Check for updates...",L"Export support report...",L"Keybinds...",L"Theme...",L"Back",L"Font size",L"Box style",L"Window size",L"Visual auto-confirm fallback",L"Skip intros",L"Suppress online notices",L"Include overlay in screenshots",L"Skip title & network warnings...",L"Mute when unfocused",L"Replay after decisions",L"Experimental...",L"Instant Replay in fights",L"Fix career avatar...",L"Image readback always on",L"Master preset",L"Menu layout",L"Backdrop style",L"Replace Online tab with Parsectagon",L"Open Favorites tab first",L"Parsectagon website...",L"Discord community...",L"GitHub repository...",L"Unlock DLC & vanity items",L"UI style",L"Background",L"Background opacity",L"Background preset",L"Auto-detect input icons",L"Assist prompt speed",L"Blood & Gore level",L"No doctor stoppages",L"Hide game HUD",L"Fight speed",L"Ref stoppage",L"Fight ruleset",L"AI fight style",L"Camera FOV",L"Hide referee",L"Assist timing test preset",L"Custom assist speed",L"Assist event duration cap",L"Remove gloves (new fights)"};
    const wchar_t *photo_labels[]={state.photo_active?L"Continue camera":L"Enter Photo Mode",L"Freeze action",L"Hide HUD",L"Keep cage visible",L"Show controls panel",L"Reset camera",L"Take screenshot",L"Exit Photo Mode",L"Controls...",L"Filters & effects...",L"Watermark...",L"Camera speed",L"Back"};
    const wchar_t *effect_labels[]={L"Filter",L"Filter strength",L"Exposure",L"Contrast",L"Saturation",L"Warmth",L"Vignette",L"Film grain",L"Cinematic bars",L"Reset effects",L"Back"};
    const wchar_t *mark_labels[]={L"Show watermark",L"Player name",L"Corner",L"Opacity",L"Size",L"Style",L"Font",L"Text color",L"Back"};
    const wchar_t *photo_control_labels[]={L"Move: left stick / I J K L",L"Look: right stick / arrow keys",L"Height: bumpers / U O",L"Zoom: triggers / Page Up, Down",L"Freeze: confirm button / P",L"Screenshot: left face button",L"Reset: top face button / Home",L"Exit: cancel button / Esc",L"Hide HUD: D-pad up / H",L"Keep cage: D-pad right / C",L"Controls panel: D-pad down / Tab",L"Back"};
    const wchar_t *category_labels[]={L"Appearance...",L"Controls...",L"Game & launcher...",L"Files & support...",L"Performance...",L"Fighter account...",L"Back"};
    const wchar_t *performance_labels[]={L"Crowd & animation",L"Particles & sparks",L"Depth of field",L"Dynamic resolution",L"3D render scale",L"Save for next launch",L"Save & restart game...",L"Back"};
    const wchar_t *performance_restart[]={L"Cancel",L"Save and restart game"},*performance_discard[]={L"Keep editing",L"Discard edits"};
    const wchar_t *screenshot_labels[]={L"Open screenshots folder",L"Back"};
#ifdef UFC4_OVERLAY
    const wchar_t *cheat_labels[]={L"Infinite stamina",L"No damage",L"Next hit KO",L"Unlock DLC & vanity items",L"Back"};
#else
    const wchar_t *cheat_labels[]={L"Infinite stamina",L"No damage",L"Next hit KO",L"Add money",L"Add skill points",L"Restore fitness to 100%",L"Refill training days",L"Never get old",L"Training point rewards",L"All sparring grades: A...",L"Max learned moves: 5★...",L"Move XP multiplier",L"Fighter stats editor...",L"Savegame backups...",L"Back"};
#endif
    const wchar_t *fighter_stat_labels[]={
        L"Max all stats (100)",L"Boost all stats (+5)",
        L"Stand-Up · Punch Speed",L"Stand-Up · Punch Power",L"Stand-Up · Accuracy",L"Stand-Up · Blocking",
        L"Stand-Up · Head Movement",L"Stand-Up · Footwork",L"Stand-Up · Switch Stance",L"Stand-Up · Kick Speed",L"Stand-Up · Kick Power",
        L"Grappling · Takedowns",L"Grappling · Takedown Defense",L"Grappling · Top Control",L"Grappling · Bottom Control",
        L"Grappling · Submission Offense",L"Grappling · Submission Defense",L"Grappling · Ground Striking",
        L"Grappling · Clinch Striking",L"Grappling · Clinch Control",L"Grappling · Clinch Throws",
        L"Health · Cardio",L"Health · Chin",L"Health · Body",L"Health · Legs",L"Health · Recovery",L"Health · Cut Resistance",
        L"Back"
    };
    wchar_t backup_message[512];int backup_state=BACKUP_READY;
#ifdef QUIT_MENU_TEST
    if(test_mode)wcscpy(backup_message,L"Test backup page; save files are never touched.");else
#endif
    backup_state=save_backups_state(backup_message,512);
    const wchar_t *backup_labels[]={backup_state==BACKUP_BUSY?L"Creating backup...":L"Create savegame backup",L"Open backups folder",L"Back"};
    const wchar_t *startup_labels[]={L"Enable bypass",L"Restore startup screens",L"Back"};
    const wchar_t *game_icons_labels[]={L"Xbox game icons",L"Keyboard & mouse icons",L"PlayStation game icons",L"Open Controller Icons Mod...",L"Back"};
    const wchar_t *game_icons_confirm_labels[]={state.game_icons_from_overlay_change?L"Keep game icons":L"Cancel",state.game_icons_from_overlay_change?L"Match and restart game":L"Apply and restart game"};
    const wchar_t *career_labels[]={L"Cancel",state.career_kind==CAREER_GRADES?L"Set all grades to A":state.career_kind==CAREER_DAYS?L"Refill now":state.career_kind==CAREER_FITNESS?L"Restore now":L"Add now"};
    const wchar_t *binding_labels[]={L"Keyboard key...",L"Controller combo...",L"Clear keyboard key",state.binding_action==BIND_OPEN?L"Reset controller combo":L"Clear controller combo",L"Back"};
    const wchar_t *quit_labels[]={L"Cancel",L"Quit game"};
    const wchar_t *reset_labels[]={L"Cancel",L"Reset now"};
    const wchar_t *restart_labels[]={L"Cancel",L"Restart now"};
    const wchar_t *shutdown_labels[]={state.shutdown_countdown?L"Cancel":L"Cancel",state.page==PAGE_REBOOT?L"Hold to restart PC":L"Hold to shut down"};
    if(menu_modern_settings_page(&state)){
        static const wchar_t *titles[]={L"Settings",L"Appearance",L"Controls",L"Game & launcher",L"Files & support",L"Experimental"};
        static const wchar_t *descriptions[]={L"Choose a category",L"Make the overlay comfortable to read",L"Controller, keyboard and shortcut options",L"Startup, game prompts and launcher behavior",L"Screenshots, updates and diagnostics",L"Optional features that may need a game restart"};
        static const wchar_t *category_names[]={L"Appearance",L"Controls",L"Game & launcher",L"Files & support",L"Performance",L"Fighter account",L"Back"};
        static const wchar_t *category_values[]={L"Theme & size",L"Input",L"Startup",L"Files",L"Graphics",L"Parsectagon",L"Return"};
        int section=state.page==PAGE_SETTINGS_HOME?0:state.page==PAGE_APPEARANCE?1:state.page==PAGE_CONTROLS?2:state.page==PAGE_GAME_SETTINGS?3:state.page==PAGE_TOOLS?4:5;
        const wchar_t *page_title=state.page==PAGE_SETTINGS?L"All settings":state.page==PAGE_THEME?L"Theme":state.page==PAGE_KEYBINDS?L"Keybinds":state.page==PAGE_BINDING?binding_names[state.binding_action]:state.page==PAGE_GAME_ICONS?L"Game input icons":state.page==PAGE_STARTUP?L"Startup screens":state.page==PAGE_PERFORMANCE?L"Performance":state.page==PAGE_CHEATS?L"Cheats":state.page==PAGE_FIGHTER_STATS?L"Fighter stats editor":state.page==PAGE_BACKUPS?L"Savegame backups":state.page==PAGE_PHOTO?L"Photo Mode":state.page==PAGE_PHOTO_CONTROLS?L"Photo controls":state.page==PAGE_PHOTO_EFFECTS?L"Filters & effects":state.page==PAGE_PHOTO_WATERMARK?L"Photo watermark":state.page==PAGE_FAVORITE_SEARCH?(state.fav_search_mode?L"Search features":L"Favorites & search"):titles[section];
        const wchar_t *page_description=state.page==PAGE_SETTINGS?L"Browse all overlay and system options":state.page==PAGE_THEME?L"Choose a color preset":state.page==PAGE_KEYBINDS?L"Assign keyboard keys and controller combinations":state.page==PAGE_BINDING?L"Record or clear an input":state.page==PAGE_GAME_ICONS?L"Choose prompts and edit game mappings":state.page==PAGE_STARTUP?L"Manage title and network bypass":state.page==PAGE_PERFORMANCE?L"PORTHEON graphics options; restart to apply":state.page==PAGE_CHEATS?L"Fight and career options for Player 1":state.page==PAGE_FIGHTER_STATS?L"Left/Right: ±1  •  A: +5  •  Saves automatically in Career":state.page==PAGE_BACKUPS?L"Save in " OVERLAY_GAME_NAME L" before backing up":state.page==PAGE_PHOTO?L"Camera, freeze and capture controls":state.page==PAGE_PHOTO_CONTROLS?L"Close the overlay to control the camera":state.page==PAGE_PHOTO_EFFECTS?L"Adjust effects while Photo Mode is active":state.page==PAGE_PHOTO_WATERMARK?L"Style the name used in screenshots":state.page==PAGE_FAVORITE_SEARCH?(state.fav_search_mode?L"Spin carousel with Left/Right, A enters or opens":L"Spin carousel with Left/Right, A enters or pins"):descriptions[section];
        int is_top_ui = menu_is_top_edge_layout(&state);
        int is_pill_ui = (state.layout_style == LAYOUT_DYNAMIC_PILL);
        int ui_box = is_pill_ui ? 3 : bindings.box_style;

        /* Unified 4-Tab Career & Fighter Stats Card Grid: LB [Career] [Stand-Up] [Grappling] [Health] RB */
        if (state.page == PAGE_FIGHTER_STATS && is_top_ui) {
            static const wchar_t *short_stat_names[CAREER_STAT_COUNT] = {
                L"Punch Speed", L"Punch Power", L"Accuracy", L"Blocking", L"Head Movement", L"Footwork", L"Switch Stance", L"Kick Speed", L"Kick Power",
                L"Takedowns", L"Takedown Defense", L"Top Control", L"Bottom Control", L"Sub Offense", L"Sub Defense", L"Ground Striking", L"Clinch Striking", L"Clinch Control", L"Clinch Throws",
                L"Cardio", L"Chin", L"Body", L"Legs", L"Recovery", L"Cut Resistance"
            };
            static const wchar_t *cat_names[4] = { L"Career", L"Stand-Up", L"Grappling", L"Health" };
            int cat = (state.stat_category >= 0 && state.stat_category < 4) ? state.stat_category : 0;
            int cat_start = menu_stat_cat_start(cat);
            int cat_cnt = menu_stat_cat_count(cat);
            int back_idx = (cat == 0) ? 9 : (2 + cat_cnt);

            int pill_w = r.right - 32; if (pill_w > 930) pill_w = 930;
            int pill_l = (r.right - pill_w) / 2;
            RECT pill = { is_pill_ui ? pill_l : 10, 6, is_pill_ui ? (pill_l + pill_w) : (r.right - 10), 52 };
            row_surface(dc, pill, ui_box, is_pill_ui ? 23 : 10, paint_theme.surface, paint_theme.border);
            if (!is_pill_ui) { RECT ab = { pill.left + 2, pill.top, pill.right - 2, pill.top + 3 }; HBRUSH hb = CreateSolidBrush(paint_theme.accent); FillRect(dc, &ab, hb); DeleteObject(hb); }
            HBRUSH dotb = CreateSolidBrush(paint_theme.accent); HPEN dotp = CreatePen(PS_SOLID, 1, paint_theme.accent);
            HGDIOBJ ob = SelectObject(dc, dotb), op = SelectObject(dc, dotp);
            Ellipse(dc, pill.left + 16, pill.top + 18, pill.left + 26, pill.top + 28);
            SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(dotb); DeleteObject(dotp);
            RECT pt = { pill.left + 34, pill.top, pill.left + 146, pill.bottom };
            text(dc, font_stat_label, L"CAREER", pt, RGB(255, 255, 255), DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            /* 4 Centered Category Tabs inside top pill: LB [Career] [Stand-Up] [Grappling] [Health] RB */
            int ctab_w = 104, ctab_gap = 6, total_ctw = 4 * ctab_w + 3 * ctab_gap;
            int ctab_x = (pill.left + pill.right - total_ctw) / 2;
            controller_artwork_draw(dc, ctab_x - 32, pill.top + 12, 26, 22, PAD_LB, ps);
            for (int c = 0; c < 4; ++c) {
                RECT tb = { ctab_x + c * (ctab_w + ctab_gap), pill.top + 9, ctab_x + (c + 1) * ctab_w + c * ctab_gap, pill.bottom - 9 };
                int act = (c == cat);
                if (act) row_surface(dc, tb, ui_box, is_pill_ui ? 14 : 6, paint_theme.accent, paint_theme.focus_border);
                text(dc, font_small, cat_names[c], tb, act ? RGB(255, 255, 255) : paint_theme.muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
            controller_artwork_draw(dc, ctab_x + total_ctw + 6, pill.top + 12, 26, 22, PAD_RB, ps);

            if (career_state.ready) {
                wchar_t funds[64]; swprintf(funds, 64, L"$%lu · %lu SP", (unsigned long)career_state.balance[0], (unsigned long)career_state.balance[1]);
                RECT fr = { pill.right - 178, pill.top + 10, pill.right - 14, pill.bottom - 10 };
                row_surface(dc, fr, ui_box, is_pill_ui ? 12 : 6, RGB(18, 42, 28), RGB(46, 130, 78));
                text(dc, font_small, funds, fr, RGB(120, 240, 160), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }

            RECT drawer = { 16, 60, r.right - 16, r.bottom - 10 };
            row_surface(dc, drawer, ui_box, is_pill_ui ? 18 : 10, paint_theme.surface, paint_theme.border);

            int col_gap = 10, row_gap = 10, card_h = 62;
            int cw = (drawer.right - drawer.left - 32 - col_gap * 2) / 3;

            if (cat == 0) {
                /* Unified Modern Career Cheats Tab: 9 cards in 3x3 grid with bars, switches, steppers & Back pill */
                static const wchar_t *c_titles[9] = {
                    L"Add Money", L"Add Skill Points", L"Longevity Protection",
                    L"Training Multiplier", L"Move XP Multiplier", L"Max Learned Moves",
                    L"Sparring Grades (A)", L"Training Camp Days", L"Fighter Fitness"
                };
                for (int idx = 0; idx < 9; ++idx) {
                    int row_i = idx / 3, col_i = idx % 3;
                    int cx = drawer.left + 16 + col_i * (cw + col_gap);
                    int cy = drawer.top + 14 + row_i * (card_h + row_gap);
                    RECT cr = { cx, cy, cx + cw, cy + card_h };
                    int foc = (state.selection == idx);
                    row_surface(dc, cr, ui_box, is_pill_ui ? 12 : 6, foc ? paint_theme.focus : RGB(14, 18, 25), foc ? paint_theme.focus_border : paint_theme.border);

                    RECT lr = { cr.left + 12, cr.top + 6, cr.right - 12, cr.top + 28 };
                    text(dc, font_small, c_titles[idx], lr, foc ? RGB(255, 255, 255) : paint_theme.text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

                    wchar_t vbuf[48] = { 0 };
                    int pct = -1;
                    COLORREF bar_col = paint_theme.accent;
                    if (idx == 0 || idx == 1) {
                        wchar_t amt[32]; format_number(menu_career_amount(&state, idx), amt);
                        swprintf(vbuf, 48, idx == 0 ? L"< +$%ls >" : L"< +%ls SP >", amt);
                        pct = (state.career_amount_index[idx] + 1) * 100 / (idx == 0 ? 5 : 9);
                        bar_col = RGB(34, 197, 94);
                    } else if (idx == 2) {
                        RECT tr = { cr.right - 68, cr.top + 32, cr.right - 12, cr.bottom - 8 };
                        toggle_switch(dc, tr, career_state.longevity_requested, foc);
                        RECT sr = { cr.left + 12, cr.top + 32, cr.right - 74, cr.bottom - 8 };
                        text(dc, font_small, career_state.longevity_requested ? L"Protected" : L"Normal", sr, career_state.longevity_requested ? RGB(120, 240, 160) : paint_theme.muted, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                    } else if (idx == 3 || idx == 4) {
                        int mult = idx == 3 ? menu_training_multiplier(&state) : menu_move_xp_multiplier(&state);
                        swprintf(vbuf, 48, mult == 1 ? L"1x (Off)" : L"%dx", mult);
                        pct = (idx == 3 ? state.training_multiplier_index : state.move_xp_multiplier_index) * 33;
                        if (mult == 10) pct = 100;
                        bar_col = mult > 1 ? RGB(96, 165, 250) : paint_theme.muted;
                    } else if (idx == 5) {
                        swprintf(vbuf, 48, L"< %ls >", move_group_label(state.move_group_index));
                        pct = 100; bar_col = RGB(168, 85, 247);
                    } else if (idx == 6) {
                        wcscpy(vbuf, career_state.sparring_grades_ready ? L"Set All A" : L"Open Camp");
                        pct = career_state.sparring_grades_ready ? 100 : 0; bar_col = RGB(250, 204, 21);
                    } else if (idx == 7) {
                        if (career_state.training_ready) { swprintf(vbuf, 48, L"%u/7 Days", (unsigned)career_state.training_days); pct = (int)(career_state.training_days * 100 / 7); }
                        else { wcscpy(vbuf, L"Refill 7"); pct = 0; }
                        bar_col = RGB(56, 189, 248);
                    } else if (idx == 8) {
                        if (career_state.fitness_ready) { unsigned fpct = (unsigned)(career_state.fitness / 100); swprintf(vbuf, 48, L"%u%%", fpct); pct = (int)(fpct > 100 ? 100 : fpct); }
                        else { wcscpy(vbuf, L"Restore"); pct = 0; }
                        bar_col = RGB(34, 197, 94);
                    }

                    if (idx != 2) {
                        RECT vr = { cr.left + 12, cr.top + 30, cr.left + 116, cr.bottom - 6 };
                        text(dc, font_small, vbuf, vr, foc ? RGB(255, 255, 255) : bar_col, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                        if (pct >= 0) {
                            int tr_l = cr.left + 118, tr_r = cr.right - 14, tr_cy = cr.top + 43;
                            RECT track = { tr_l, tr_cy - 3, tr_r, tr_cy + 3 };
                            HBRUSH tb = CreateSolidBrush(RGB(32, 38, 52)); FillRect(dc, &track, tb); DeleteObject(tb);
                            int fill_w = (tr_r - tr_l) * (pct > 100 ? 100 : pct) / 100;
                            if (fill_w > 0) {
                                RECT fill_r = { tr_l, tr_cy - 3, tr_l + fill_w, tr_cy + 3 };
                                HBRUSH fb = CreateSolidBrush(bar_col); FillRect(dc, &fill_r, fb); DeleteObject(fb);
                            }
                            int bx = tr_l + fill_w, rad = foc ? 6 : 4;
                            HBRUSH bb = CreateSolidBrush(RGB(255, 255, 255));
                            HPEN bp = CreatePen(PS_SOLID, foc ? 2 : 1, foc ? paint_theme.accent : bar_col);
                            HGDIOBJ ob2 = SelectObject(dc, bb), op2 = SelectObject(dc, bp);
                            Ellipse(dc, bx - rad, tr_cy - rad, bx + rad, tr_cy + rad);
                            SelectObject(dc, ob2); SelectObject(dc, op2); DeleteObject(bb); DeleteObject(bp);
                        }
                    }
                }
                /* Back pill at bottom row */
                RECT br = { drawer.left + 16, drawer.top + 14 + 3 * (card_h + row_gap), drawer.right - 16, drawer.top + 14 + 3 * (card_h + row_gap) + 32 };
                int bfoc = (state.selection == 9);
                row_surface(dc, br, ui_box, is_pill_ui ? 12 : 6, bfoc ? paint_theme.accent : RGB(18, 22, 31), bfoc ? paint_theme.focus_border : paint_theme.border);
                text(dc, font_small, L"Back to Cheats", br, bfoc ? RGB(255, 255, 255) : paint_theme.text, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

                RECT foot = { drawer.left + 14, drawer.bottom - 34, drawer.right - 14, drawer.bottom - 6 };
                draw_modern_footer(dc, foot, &state, &paint_theme, ui_box, ps, message[0] ? message : (conflict ? L"Game Bar active" : L"L-Stick: Move · D-Pad ◄►: Adjust · A: Apply · LB/RB: Tabs"), 0);
                return;
            }

            /* Top Quick Action Pills: Max All (100) | Boost All (+5) | Back */
            int qw = (drawer.right - drawer.left - 48) / 3;
            const wchar_t *qlabels[3] = { L"Max All Stats (100)", L"Boost All Stats (+5)", L"Back to Cheats" };
            int qsel[3] = { 0, 1, back_idx };
            for (int q = 0; q < 3; ++q) {
                int qx = drawer.left + 16 + q * (qw + 8);
                RECT qr = { qx, drawer.top + 12, qx + qw, drawer.top + 42 };
                int foc = (state.selection == qsel[q]);
                row_surface(dc, qr, ui_box, is_pill_ui ? 12 : 6, foc ? paint_theme.accent : RGB(18, 22, 31), foc ? paint_theme.focus_border : paint_theme.border);
                text(dc, font_small, qlabels[q], qr, foc ? RGB(255, 255, 255) : paint_theme.text, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }

            /* 3-column Slider Cards (Number in front + Track Bar + Draggable Thumb Ball) */
            for (int idx = 0; idx < cat_cnt; ++idx) {
                int si = cat_start + idx;
                int row_i = idx / 3, col_i = idx % 3;
                int cx = drawer.left + 16 + col_i * (cw + col_gap);
                int cy = drawer.top + 54 + row_i * (card_h + row_gap);
                RECT cr = { cx, cy, cx + cw, cy + card_h };
                int foc = (state.selection == idx + 2);
                row_surface(dc, cr, ui_box, is_pill_ui ? 12 : 6, foc ? paint_theme.focus : RGB(14, 18, 25), foc ? paint_theme.focus_border : paint_theme.border);

                /* Stat label on top */
                RECT lr = { cr.left + 12, cr.top + 6, cr.right - 12, cr.top + 28 };
                text(dc, font_small, short_stat_names[si], lr, foc ? RGB(255, 255, 255) : paint_theme.text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

                /* Number in front on the left + Slider bar & thumb ball to its right */
                int has_val = career_state.stats_ready && career_state.stats_present[si];
                unsigned val = has_val ? (unsigned)career_state.stats[si] : 0;
                wchar_t vbuf[16];
                if (has_val) swprintf(vbuf, 16, L"%u", val); else wcscpy(vbuf, L"--");
                RECT vr = { cr.left + 10, cr.top + 30, cr.left + 48, cr.bottom - 6 };
                COLORREF val_col = !has_val ? paint_theme.muted : (val >= 95 ? RGB(34, 197, 94) : (val >= 88 ? RGB(96, 165, 250) : paint_theme.accent));
                text(dc, font_main, vbuf, vr, foc ? RGB(255, 255, 255) : val_col, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

                int tr_l = cr.left + 52, tr_r = cr.right - 16;
                int tr_cy = cr.top + 43;
                RECT track = { tr_l, tr_cy - 3, tr_r, tr_cy + 3 };
                HBRUSH tb = CreateSolidBrush(RGB(32, 38, 52)); FillRect(dc, &track, tb); DeleteObject(tb);
                if (has_val) {
                    int clamped = (int)(val > 100 ? 100 : val);
                    int fill_w = (tr_r - tr_l) * clamped / 100;
                    RECT fill_r = { tr_l, tr_cy - 3, tr_l + fill_w, tr_cy + 3 };
                    HBRUSH fb = CreateSolidBrush(val_col); FillRect(dc, &fill_r, fb); DeleteObject(fb);
                    /* Thumb ball */
                    int bx = tr_l + fill_w;
                    int rad = foc ? 7 : 5;
                    HBRUSH bb = CreateSolidBrush(RGB(255, 255, 255));
                    HPEN bp = CreatePen(PS_SOLID, foc ? 2 : 1, foc ? paint_theme.accent : val_col);
                    HGDIOBJ ob2 = SelectObject(dc, bb), op2 = SelectObject(dc, bp);
                    Ellipse(dc, bx - rad, tr_cy - rad, bx + rad, tr_cy + rad);
                    SelectObject(dc, ob2); SelectObject(dc, op2); DeleteObject(bb); DeleteObject(bp);
                }
            }

            RECT foot = { drawer.left + 14, drawer.bottom - 34, drawer.right - 14, drawer.bottom - 6 };
            draw_modern_footer(dc, foot, &state, &paint_theme, ui_box, ps, message[0] ? message : (conflict ? L"Game Bar active" : L"L-Stick: Move · D-Pad ◄►: ±1 · A: +5 · LB/RB: Tabs"), 0);
            return;
        }

        /* Tabbed 2-Column Modern Settings Window with LB/RB Tabs, Section Separators, Pill Switches & Info Bar */
        if (is_top_ui && (state.page == PAGE_APPEARANCE || state.page == PAGE_CONTROLS || state.page == PAGE_GAME_SETTINGS || state.page == PAGE_TOOLS)) {
            static const wchar_t *stabs[4] = { L"Appearance", L"Controls", L"Game & Replay", L"System & Tools" };
            int stab = state.page == PAGE_APPEARANCE ? 0 : state.page == PAGE_CONTROLS ? 1 : state.page == PAGE_GAME_SETTINGS ? 2 : 3;
            int pill_w = r.right - 40; if (pill_w > 920) pill_w = 920;
            int pill_l = (r.right - pill_w) / 2;
            RECT pill = { is_pill_ui ? pill_l : 10, 6, is_pill_ui ? (pill_l + pill_w) : (r.right - 10), 52 };
            row_surface(dc, pill, ui_box, is_pill_ui ? 23 : 10, paint_theme.surface, paint_theme.border);
            if (!is_pill_ui) { RECT ab = { pill.left + 2, pill.top, pill.right - 2, pill.top + 3 }; HBRUSH hb = CreateSolidBrush(paint_theme.accent); FillRect(dc, &ab, hb); DeleteObject(hb); }
            HBRUSH dotb = CreateSolidBrush(paint_theme.accent); HPEN dotp = CreatePen(PS_SOLID, 1, paint_theme.accent);
            HGDIOBJ ob = SelectObject(dc, dotb), op = SelectObject(dc, dotp);
            Ellipse(dc, pill.left + 16, pill.top + 18, pill.left + 26, pill.top + 28);
            SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(dotb); DeleteObject(dotp);
            RECT pt = { pill.left + 34, pill.top, pill.left + 146, pill.bottom };
            text(dc, font_stat_label, L"SETTINGS", pt, RGB(255, 255, 255), DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            int tw = 122, tgap = 6, tot_tw = 4 * tw + 3 * tgap;
            int tx = (pill.left + pill.right - tot_tw) / 2;
            controller_artwork_draw(dc, tx - 30, pill.top + 12, 26, 22, PAD_LB, ps);
            for (int c = 0; c < 4; ++c) {
                RECT tb = { tx + c * (tw + tgap), pill.top + 9, tx + (c + 1) * tw + c * tgap, pill.bottom - 9 };
                int act = (c == stab);
                if (act) row_surface(dc, tb, ui_box, is_pill_ui ? 14 : 6, paint_theme.accent, paint_theme.focus_border);
                text(dc, font_small, stabs[c], tb, act ? RGB(255, 255, 255) : paint_theme.muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
            controller_artwork_draw(dc, tx + tot_tw + 4, pill.top + 12, 26, 22, PAD_RB, ps);

            RECT drawer = { 16, 60, r.right - 16, r.bottom - 10 };
            row_surface(dc, drawer, ui_box, is_pill_ui ? 18 : 10, paint_theme.surface, paint_theme.border);

            int cnt = menu_rows(&state);
            int col_gap = 12, row_h = (cnt > 14) ? 34 : 40, row_gap = (cnt > 14) ? 5 : 7;
            int cw = (drawer.right - drawer.left - 32 - col_gap) / 2;
            int ctrl_w = 152;
            int cur_y = drawer.top + 10, sec_col = 0, input_top = 0;
            wchar_t hud_desc[160];
            const wchar_t *foc_desc = L"Use Left Stick to navigate, D-Pad ◄► to adjust values, LB/RB to switch tabs.";

            for (int i = 0; i < cnt; ++i) {
                int id = menu_setting_id(state.page, i);
                /* Section separators */
                const wchar_t *sec = NULL;
                if (stab == 0) {
                    if (i == 0) sec = L"INTERFACE & THEME";
                    else if (i == 4) sec = L"BACKGROUND & FOCUS";
                    else if (i == 7) sec = L"INPUT & BEHAVIOR";
                } else if (stab == 1) {
                    if (i == 0) sec = L"CONTROLLER & BINDINGS";
                } else if (stab == 2) {
                    if (i == 0) sec = L"LAUNCHER & STARTUP";
                    else if (menu_setting_id(PAGE_GAME_SETTINGS,i) == SETTING_AUDIO_FOCUS) sec = L"AUDIO, REPLAYS & ONLINE";
                } else {
                    if (i == 0) sec = L"SCREENSHOTS & UPDATES";
                    else if (i == 4) sec = L"COMMUNITY & RESET";
                }
                if (sec) {
                    if (sec_col == 1) { cur_y += row_h + row_gap; sec_col = 0; }
                    if (i > 0) cur_y += 4;
                    RECT sl = { drawer.left + 18, cur_y, drawer.left + 250, cur_y + 18 };
                    text(dc, font_stat_label, sec, sl, paint_theme.accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                    RECT line_r = { drawer.left + 210, cur_y + 9, drawer.right - 18, cur_y + 10 };
                    HBRUSH lb = CreateSolidBrush(paint_theme.border); FillRect(dc, &line_r, lb); DeleteObject(lb);
                    cur_y += 22;
                }
                int col = sec_col,row_y=cur_y;
                if(stab==0&&i>=7){
                    if(i==7)input_top=cur_y;
                    int grid_row;settings_grid_pos(stab,i,&grid_row,&col);
                    row_y=input_top+(grid_row-4)*(row_h+row_gap);
                }
                int rx = drawer.left + 16 + col * (cw + col_gap);
                RECT row_r = { rx, row_y, rx + cw, row_y + row_h };
                int focused = (i == state.selection);
                row_surface(dc, row_r, ui_box, is_pill_ui ? 12 : 6, focused ? paint_theme.focus : RGB(14, 18, 25), focused ? paint_theme.focus_border : paint_theme.border);
                RECT label_r = { row_r.left + 12, row_r.top, row_r.right - ctrl_w - 8, row_r.bottom };
                RECT control_r = { row_r.right - ctrl_w - 8, row_r.top + 6, row_r.right - 8, row_r.bottom - 6 };
                text(dc, font_small, setting_labels[id], label_r, focused ? RGB(255, 255, 255) : paint_theme.text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

                const wchar_t *val = NULL; int toggle = -1, arrows = 0; wchar_t tmp[48];
                switch (id) {
                    case SETTING_UI_STYLE: val = menu_is_modern_ui(state.layout_style) ? L"Modern" : L"Classic"; arrows = 1; if (focused) foc_desc = L"Modern uses sleek top-edge pills and cards. Classic keeps the original boxed layouts."; break;
                    case SETTING_LAYOUT_STYLE: val = layout_style_names[state.layout_style]; arrows = 1; if (focused) foc_desc = L"Choose a layout within the selected UI Style."; break;
                    case SETTING_THEME: val = theme_choices[bindings.theme_choice]; if (focused) foc_desc = L"Open color theme presets or load custom #RRGGBB colors."; break;
                    case SETTING_SCALE: swprintf(tmp, 48, L"%d%%", menu_scale(&state)); val = tmp; arrows = 1; if (focused) foc_desc = L"Scale the overlay size from 50% to 300%. Press A to reset to default."; break;
                    case SETTING_SCRIM_MODE: { static const wchar_t *m[] = { L"Off", L"Full Screen", L"Top Half" }; val = m[state.scrim_mode >= 0 && state.scrim_mode <= 2 ? state.scrim_mode : 1]; arrows = 1; if (focused) foc_desc = L"Dim the game behind the overlay (Full Screen, feathered Top Half, or Off)."; break; }
                    case SETTING_SCRIM_PRESET: { static const wchar_t *p[] = { L"Octagon Arena", L"Fight Night", L"Championship Gold", L"Carbon Mesh", L"Pure Black" }; val = p[state.scrim_preset >= 0 && state.scrim_preset < 5 ? state.scrim_preset : 0]; arrows = 1; if (focused) foc_desc = L"Choose a GPU-rendered arena spotlight & cage mesh background style."; break; }
                    case SETTING_SCRIM_OPACITY: if (focused) foc_desc = L"Adjust background dim intensity from 0% to 85% in 5% steps (D-Pad ◄►)."; break;
                    case SETTING_ICONS: val = state.playstation_icons == OVERLAY_ICONS_XBOX ? L"Xbox" : state.playstation_icons == OVERLAY_ICONS_KEYBOARD ? L"Keyboard" : L"PlayStation"; arrows = 1; if (focused) foc_desc = L"Switch button prompt icons shown inside the overlay."; break;
                    case SETTING_FAVORITES_FIRST: toggle = state.open_favorites_first; if (focused) foc_desc = L"Open on your pinned favorites. Off keeps the tab you last used."; break;
                    case SETTING_KEYBINDS: val = L"Open"; if (focused) foc_desc = L"Customize keyboard hotkeys and controller button combos."; break;
                    case SETTING_AUTO_ICONS: toggle = state.auto_icons; if (focused) foc_desc = L"Follow the last input device. Turn Off to lock the manual overlay icon style."; break;
                    case SETTING_GUIDE: toggle = menu_guide_enabled(&state); if (focused) foc_desc = L"Allow the Xbox / Guide button to open and close the overlay."; break;
                    case SETTING_GAMEBAR: toggle = !conflict; if (focused) foc_desc = L"Toggle Windows Game Bar shortcut conflict prevention."; break;
                    case SETTING_ACCESS: val = state.first_player_only ? L"Player 1 Only" : L"All Pads"; arrows = 1; if (focused) foc_desc = L"Restrict overlay navigation to Player 1 or allow all connected controllers."; break;
                    case SETTING_AUTO_LAUNCH: toggle = menu_auto_launch(&state); if (focused) foc_desc = L"Automatically relaunch the game after a PC restart."; break;
                    case SETTING_SKIP_SPLASHES: toggle = state.skip_splashes; if (focused) foc_desc = L"Skip intro splash screens on startup."; break;
                    case SETTING_SUPPRESS_ONLINE_NOTICES: toggle = state.suppress_online_notices; if (focused) foc_desc = L"Hide offline/server connection warning popups."; break;
                    case SETTING_AUDIO_FOCUS: toggle = state.mute_background; if (focused) foc_desc = L"Automatically mute game audio when UFC 6 is not the active window."; break;
                    case SETTING_DECISION_REPLAY: toggle = state.decision_replays; if (focused) foc_desc = L"Offer post-fight replays after decision wins."; break;
                    case SETTING_INSTANT_REPLAY: toggle = state.instant_replay; if (focused) foc_desc = L"Enable Instant Replay inside the in-game pause menu for new offline fights."; break;
                    case SETTING_REMOVE_GLOVES:toggle=state.remove_gloves;if(focused)foc_desc=remove_gloves_description(state.remove_gloves);break;
                    case SETTING_ASSIST_TEST_PRESET: case SETTING_ASSIST_SPEED_PERCENT: case SETTING_ASSIST_DURATION_PERCENT: case SETTING_NO_SLOWMO_ASSISTS: val=assist_setting_value(&state,id,tmp,48);arrows=1;if(focused)foc_desc=assist_setting_description(id);break;
                    case SETTING_BLOOD_GORE: { static const wchar_t *gl[] = { L"Off (Clean)", L"Low", L"Normal", L"Heavy", L"Brutal" }; val = gl[(state.blood_gore_level >= 0 && state.blood_gore_level <= 4) ? state.blood_gore_level : 2]; arrows = 1; if (focused) foc_desc = L"Scale blood spray, cuts, bruising, cloth soak, drip transfer and octagon canvas splatter live in fights."; break; }
                    case SETTING_NO_DOCTOR_STOPPAGE: toggle = state.no_doctor_stoppage; if (focused) foc_desc = L"Prevent doctor checks and cut stoppages even with heavy facial cuts (great with Heavy/Brutal gore)."; break;
                    case SETTING_HIDE_GAME_HUD: toggle = state.hide_game_hud; if (focused) foc_desc = hide_hud_description(hud_desc, 160); break;
                    case SETTING_FIGHT_SPEED: { static const wchar_t *fs[] = { L"0.50x Slow-Mo", L"0.75x Tactical", L"1.0x Normal", L"1.25x Fast", L"1.50x Turbo" }; val = fs[(state.fight_speed >= 0 && state.fight_speed <= 4) ? state.fight_speed : 2]; arrows = 1; if (focused) foc_desc = L"Scale live fight simulation speed from 0.50x slow-mo up to 1.50x turbo (auto-restores on menus/pause)."; break; }
                    case SETTING_REF_STOPPAGE: { static const wchar_t *rs[] = { L"Normal", L"Late (Yamasaki)", L"Disabled (No Stop)" }; val = rs[(state.ref_stoppage_mode >= 0 && state.ref_stoppage_mode <= 2) ? state.ref_stoppage_mode : 0]; arrows = 1; if (focused) foc_desc = L"Mario Yamasaki mode: delay ref stoppages for extra follow-up shots, or disable ref stoppages completely."; break; }
                    case SETTING_FIGHT_RULESET: { static const wchar_t *fr[] = { L"Normal", L"Bare-Knuckle", L"Glass Cannon", L"Iron Chin", L"Rampage Slams" }; val = fr[(state.fight_ruleset >= 0 && state.fight_ruleset <= 4) ? state.fight_ruleset : 0]; arrows = 1; if (focused) foc_desc = L"Bare-Knuckle also enables glove removal for new fights. Use Remove gloves to override it; wait at the main menu until ready."; break; }
                    case SETTING_AI_STYLE: { static const wchar_t *ai[] = { L"Normal", L"Stand & Bang", L"Brawler", L"Dagestani", L"Sub Hunter" }; val = ai[(state.ai_fight_style >= 0 && state.ai_fight_style <= 4) ? state.ai_fight_style : 0]; arrows = 1; if (focused) foc_desc = L"Override CPU fight tendencies live: Stand & Bang (no takedowns), Brawler, Dagestani wrestling or Sub Hunter."; break; }
                    case SETTING_BROADCAST_FOV: { static const wchar_t *bf[] = { L"Default", L"Cinematic (-8\x00B0)", L"Wide (+10\x00B0)", L"Ultra-Wide (+20\x00B0)", L"Max (+30\x00B0)" }; val = bf[(state.broadcast_fov >= 0 && state.broadcast_fov <= 4) ? state.broadcast_fov : 0]; arrows = 1; if (focused) foc_desc = L"Widen or tighten the live fight camera FOV across all broadcast/gameplay angles."; break; }
                    case SETTING_HIDE_REFEREE: toggle = state.hide_referee; if (focused) foc_desc = L"Turn the referee invisible during fights so he never blocks FPV, Ref-Cam or Photo Mode shots."; break;
                    case SETTING_REPLACE_ONLINE: toggle = state.replace_online_tab; if (focused) foc_desc = L"Replace the in-game Online tab with the Parsectagon multiplayer lobby."; break;
                    case SETTING_SCREENSHOT_UI: toggle = state.screenshot_include_ui; if (focused) foc_desc = L"Include the overlay itself when saving screenshots."; break;
                    case SETTING_AVATAR_REPAIR: val = state.avatar_mode==AVATAR_READBACK_REPAIR?L"Finish repair":L"Open"; if(focused)foc_desc=L"Rebuild the Saved Careers portrait using temporary image readback."; break;
                    case SETTING_BACK: val = L"Back"; if (focused) foc_desc = L"Return to the main overlay."; break;
                    default: val = L"Open"; break;
                }
                if (id == SETTING_SCRIM_OPACITY) {
                    int opv = (state.scrim_opacity >= 0 && state.scrim_opacity <= 85) ? state.scrim_opacity : 20;
                    wchar_t opb[16]; swprintf(opb, 16, L"%d%%", opv);
                    RECT vr = { control_r.left, control_r.top, control_r.left + 40, control_r.bottom };
                    text(dc, font_small, opb, vr, focused ? RGB(255, 255, 255) : paint_theme.accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                    int tr_l = control_r.left + 42, tr_r = control_r.right - 8, tr_cy = (control_r.top + control_r.bottom) / 2;
                    RECT track = { tr_l, tr_cy - 3, tr_r, tr_cy + 3 }; HBRUSH tb = CreateSolidBrush(RGB(32, 38, 52)); FillRect(dc, &track, tb); DeleteObject(tb);
                    int fw = (tr_r - tr_l) * opv / 85;
                    if (fw > 0) { RECT fr = { tr_l, tr_cy - 3, tr_l + fw, tr_cy + 3 }; HBRUSH fb = CreateSolidBrush(paint_theme.accent); FillRect(dc, &fr, fb); DeleteObject(fb); }
                    int bx = tr_l + fw, rad = focused ? 6 : 4;
                    HBRUSH bb = CreateSolidBrush(RGB(255, 255, 255)); HPEN bp = CreatePen(PS_SOLID, focused ? 2 : 1, paint_theme.accent);
                    HGDIOBJ ob2 = SelectObject(dc, bb), op2 = SelectObject(dc, bp); Ellipse(dc, bx - rad, tr_cy - rad, bx + rad, tr_cy + rad);
                    SelectObject(dc, ob2); SelectObject(dc, op2); DeleteObject(bb); DeleteObject(bp);
                } else if (toggle >= 0) {
                    toggle_switch(dc, control_r, toggle, focused);
                } else {
                    value_chip(dc, control_r, val ? val : L"Open", focused, arrows);
                }

                if (sec_col == 1 || i == cnt - 1) { cur_y += row_h + row_gap; sec_col = 0; } else { sec_col = 1; }
            }

            /* Info strip right above footer explaining the focused setting */
            RECT info_r = { drawer.left + 16, drawer.bottom - 66, drawer.right - 16, drawer.bottom - 40 };
            row_surface(dc, info_r, ui_box, is_pill_ui ? 10 : 6, RGB(12, 16, 24), paint_theme.border);
            RECT info_t = { info_r.left + 12, info_r.top, info_r.right - 12, info_r.bottom };
            wchar_t tuned_desc[320];text(dc, font_small, tuning_description(menu_setting_id(state.page,state.selection), foc_desc, tuned_desc, 320), info_t, RGB(220, 228, 240), DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

            RECT foot = { drawer.left + 14, drawer.bottom - 34, drawer.right - 14, drawer.bottom - 6 };
            draw_modern_footer(dc, foot, &state, &paint_theme, ui_box, ps, message[0] ? message : (conflict ? L"Game Bar active" : L"L-Stick: Move · D-Pad ◄►: Change · LB/RB: Tabs"), 0);
            return;
        }

        int fav_ids[FAV_CATALOG_COUNT];
        int fav_match_count=state.page==PAGE_FAVORITE_SEARCH?fav_filter_items(state.fav_search_category,state.fav_search_query,fav_ids,FAV_CATALOG_COUNT):0;
        int list_top = 126, row_h = 42, row_step = 48;
        RECT panel={24,16,r.right-24,r.bottom-16};
        int rows=menu_rows(&state),visible=menu_visible_rows(&state),first=menu_first_row(&state);
        if (is_top_ui) {
            int pill_w = r.right - 120; if (pill_w > 840) pill_w = 840;
            int pill_l = (r.right - pill_w) / 2;
            RECT pill = { is_pill_ui ? pill_l : 10, 4, is_pill_ui ? (pill_l + pill_w) : (r.right - 10), 50 };
            row_surface(dc, pill, ui_box, is_pill_ui ? 23 : 10, paint_theme.surface, paint_theme.border);
            if (!is_pill_ui) { RECT ab = { pill.left + 2, pill.top, pill.right - 2, pill.top + 3 }; HBRUSH hb = CreateSolidBrush(paint_theme.accent); FillRect(dc, &ab, hb); DeleteObject(hb); }
            HBRUSH dotb = CreateSolidBrush(paint_theme.accent); HPEN dotp = CreatePen(PS_SOLID, 1, paint_theme.accent);
            HGDIOBJ ob = SelectObject(dc, dotb), op = SelectObject(dc, dotp);
            Ellipse(dc, pill.left + 16, pill.top + 18, pill.left + 26, pill.top + 28);
            SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(dotb); DeleteObject(dotp);
            wchar_t hdr_buf[96]; swprintf(hdr_buf, 96, L"PARSECTAGON  ▸  %ls", page_title);
            RECT pt = { pill.left + 34, pill.top, pill.right - 160, pill.bottom };
            text(dc, font_stat_label, hdr_buf, pt, RGB(255, 255, 255), DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            RECT br = { pill.right - 120, pill.top + 10, pill.right - 14, pill.bottom - 10 };
            row_surface(dc, br, ui_box, is_pill_ui ? 12 : 6, RGB(24, 28, 38), paint_theme.border);
            text(dc, font_small, L"B  Back", br, paint_theme.muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            panel = (RECT){ 16, 58, r.right - 16, r.bottom - 8 };
            row_surface(dc, panel, ui_box, is_pill_ui ? 18 : 10, paint_theme.surface, paint_theme.border);
            list_top = 88; row_h = 36; row_step = 42;
            RECT info={panel.left+18,panel.top+5,rows>visible?panel.right-190:panel.right-18,panel.top+29};
            text(dc,font_small,page_description,info,paint_theme.muted,DT_LEFT|DT_SINGLELINE|DT_END_ELLIPSIS);
            if(rows>visible){
                wchar_t range[48];swprintf(range,48,L"Items %d–%d of %d  ↕",first+1,first+visible,rows);
                RECT range_box={panel.right-186,panel.top+5,panel.right-18,panel.top+29};
                text(dc,font_small,range,range_box,paint_theme.accent,DT_RIGHT|DT_SINGLELINE);
            }
        } else {
            row_surface(dc,panel,bindings.box_style,bindings.box_style==3?22:12,paint_theme.surface,paint_theme.border);
            RECT eyebrow={50,30,r.right-50,54},heading={50,52,r.right-50,96};
            text(dc,font_stat_label,L"PARSECTAGON OVERLAY  /  SETTINGS",eyebrow,paint_theme.accent,DT_LEFT|DT_SINGLELINE);
            text(dc,font_title,page_title,heading,paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
            RECT info={50,96,rows>visible?r.right-220:r.right-50,120};
            text(dc,font_small,page_description,info,paint_theme.muted,DT_LEFT|DT_SINGLELINE|DT_END_ELLIPSIS);
            if(rows>visible){
                wchar_t range[48];swprintf(range,48,L"Items %d–%d of %d  ↕",first+1,first+visible,rows);
                RECT range_box={r.right-216,96,r.right-50,120};
                text(dc,font_small,range,range_box,paint_theme.accent,DT_RIGHT|DT_SINGLELINE);
            }
        }
        for(int idx=0;idx<visible;++idx){
            int i=first+idx,top=list_top+idx*row_step,focused=i==state.selection;
            RECT row={is_top_ui?(panel.left+16):48,top,is_top_ui?(panel.right-16):(r.right-48),top+row_h};
            row_surface(dc,row,ui_box,ui_box==3?14:7,focused?paint_theme.focus:RGB(15,20,28),focused?paint_theme.focus_border:paint_theme.border);
            if(focused){RECT marker={row.left+1,top+6,row.left+4,top+row_h-6};HBRUSH b=CreateSolidBrush(paint_theme.accent);FillRect(dc,&marker,b);DeleteObject(b);}
            int id=menu_setting_page(state.page)?menu_setting_id(state.page,i):-1;
            if(state.page==PAGE_FAVORITE_SEARCH&&i==1){
                wchar_t qlabel[64]={0};
                if(state.fav_search_query[0]){wchar_t q[36]={0};for(int k=0;state.fav_search_query[k]&&k<31;++k)q[k]=(wchar_t)(unsigned char)state.fav_search_query[k];swprintf(qlabel,64,L"\"%ls\"",q);}
                else wcscpy(qlabel,L"Type or spin");
                RECT qbox={row.left+18,top+2,row.left+196,top+40};
                text(dc,font_main,qlabel,qbox,state.fav_search_query[0]?(focused?RGB(255,255,255):paint_theme.text):paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
                int strip_left=row.left+204,strip_right=row.right-16,slots=11,slot_w=(strip_right-strip_left)/slots;
                for(int sidx=0;sidx<slots;++sidx){
                    int offset=sidx-5;
                    int cidx=(state.fav_carousel_index+offset+FAV_CAROUSEL_COUNT)%FAV_CAROUSEL_COUNT;
                    wchar_t ch[2]={(wchar_t)(unsigned char)fav_carousel_char(cidx),0};
                    int sx=strip_left+sidx*slot_w;
                    RECT sb={sx+1,top+5,sx+slot_w-1,top+37};
                    if(offset==0){
                        row_surface(dc,sb,bindings.box_style,bindings.box_style==3?10:6,focused?paint_theme.accent:paint_theme.focus,paint_theme.focus_border);
                        text(dc,font_main,ch,sb,RGB(255,255,255),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
                    }else{
                        COLORREF col=(offset>=-2&&offset<=2)?paint_theme.text:paint_theme.muted;
                        text(dc,font_small,ch,sb,col,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
                    }
                }
                continue;
            }
            wchar_t fav_row_label[96]={0};
            if(state.page==PAGE_FAVORITE_SEARCH){
                if(i==0)wcscpy(fav_row_label,L"Category");
                else if(i==fav_match_count+2)wcscpy(fav_row_label,state.fav_search_mode?L"Back":L"Back to Favorites");
                else{const FavoriteCatalogItem *it=fav_catalog_item(fav_ids[i-2]);if(it)wcscpy(fav_row_label,it->label);}
            }
            const wchar_t *label=state.page==PAGE_FAVORITE_SEARCH?fav_row_label:state.page==PAGE_SETTINGS_HOME?category_names[i]:state.page==PAGE_THEME?theme_choices[i]:state.page==PAGE_KEYBINDS?(i==BIND_COUNT?L"Back":binding_names[i]):state.page==PAGE_BINDING?binding_labels[i]:state.page==PAGE_GAME_ICONS?game_icons_labels[i]:state.page==PAGE_STARTUP?startup_labels[i]:state.page==PAGE_PERFORMANCE?performance_labels[i]:state.page==PAGE_CHEATS?cheat_labels[i]:state.page==PAGE_FIGHTER_STATS?fighter_stat_labels[i]:state.page==PAGE_BACKUPS?backup_labels[i]:state.page==PAGE_PHOTO?photo_labels[i]:state.page==PAGE_PHOTO_CONTROLS?photo_control_labels[i]:state.page==PAGE_PHOTO_EFFECTS?effect_labels[i]:state.page==PAGE_PHOTO_WATERMARK?mark_labels[i]:setting_labels[id];
            RECT label_box={row.left+18,top+2,row.right-270,top+40};
            int dim=ufc4_row_unavailable(state.page,i,id);
            text(dc,font_main,label,label_box,dim?paint_theme.muted:(focused?RGB(255,255,255):paint_theme.text),DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
            RECT control={row.right-258,top+6,row.right-14,top+36};
            if(state.page==PAGE_SETTINGS_HOME){value_chip(dc,control,category_values[i],focused,0);continue;}
            if(id<0){
                wchar_t detail[80]={0};const wchar_t *special=L"Open";int special_toggle=-1,special_arrows=0;
                if(state.page==PAGE_THEME)special=i==6?L"Back":i==bindings.theme_choice?L"Selected":L"Choose";
                else if(state.page==PAGE_KEYBINDS){if(i<BIND_COUNT){binding_chip(dc,control,&bindings.actions[i],focused,ps,i==BIND_OPEN,NULL);continue;}special=L"Back";}
                else if(state.page==PAGE_BINDING){special=state.capturing?L"Recording...":i==4?L"Back":i<2?L"Record":L"Clear";}
                else if(state.page==PAGE_GAME_ICONS)special=i==4?L"Back":i==3?L"Open":(i==0&&icon_state==GAME_ICONS_XBOX)||(i==1&&icon_state==GAME_ICONS_KEYBOARD)||(i==2&&icon_state==GAME_ICONS_PS)?L"Active":L"Choose";
                else if(state.page==PAGE_STARTUP)special=i==2?L"Back":i==0?L"Enable":L"Restore";
                else if(state.page==PAGE_PERFORMANCE){if(i<PERF_SCALE&&state.performance_available){const int flags[]={state.performance.crowd_off,state.performance.particles_off,state.performance.dof_off,state.performance.drs_off};special_toggle=!flags[i];}else if(i==PERF_SCALE){if(state.performance.render_scale)swprintf(detail,80,L"%d%%",state.performance.render_scale);else wcscpy(detail,L"Launcher default");special=detail;special_arrows=1;}else special=i==PERF_BACK?L"Back":L"Save";if(!state.performance_available&&i<PERF_SAVE)special=L"Unavailable";}
                else if(state.page==PAGE_CHEATS){
#ifdef UFC4_OVERLAY
                    if(i<2)special_toggle=cheat_enabled[i];else if(i==2)special=ko_state==1?L"Armed / Cancel":L"Arm";else if(i==3)special_toggle=state.unlock_dlc;else special=L"Back";
#else
                    if(i<2)special_toggle=cheat_enabled[i];else if(i==2)special=ko_state==1?L"Armed / Cancel":L"Arm";else if(i==3||i==4){wchar_t amount[32];format_number(menu_career_amount(&state,i-3),amount);swprintf(detail,80,i==3?L"$%ls":L"%ls",amount);special=detail;special_arrows=1;}else if(i==7)special_toggle=career_state.longevity_requested;else if(i==8){int multiplier=menu_training_multiplier(&state);swprintf(detail,80,multiplier==1?L"1x (Off)":L"%dx",multiplier);special=detail;special_arrows=1;}else if(i==10){special=move_group_label(state.move_group_index);special_arrows=1;}else if(i==11){int multiplier=menu_move_xp_multiplier(&state);swprintf(detail,80,multiplier==1?L"1x (Off)":L"%dx",multiplier);special=detail;special_arrows=1;}else special=i==14?L"Back":L"Open";
#endif
                }
                else if(state.page==PAGE_FIGHTER_STATS){
                    if(i==0)special=career_state.stats_ready?L"Set 100":L"Open career";
                    else if(i==1)special=career_state.stats_ready?L"+5 All":L"Open career";
                    else if(i>=2&&i<2+CAREER_STAT_COUNT){
                        int si=i-2;
                        if(career_state.stats_ready&&career_state.stats_present[si]){swprintf(detail,80,L"%u",(unsigned)career_state.stats[si]);special=detail;special_arrows=1;}
                        else special=career_state.stats_ready?L"N/A":L"Open career";
                    }else special=L"Back";
                }
                else if(state.page==PAGE_BACKUPS)special=i==2?L"Back":L"Open";
                else if(state.page==PAGE_PHOTO){if(i==1)special_toggle=state.photo_frozen;else if(i==2)special_toggle=state.photo_hud;else if(i==3)special_toggle=state.photo_cage;else if(i==4)special_toggle=!state.photo_help_hidden;else special=i==0?(state.photo_active?L"Active":L"Enter"):i==11?menu_photo_speed_label(state.photo_speed):i==12?L"Back":L"Open";}
                else if(state.page==PAGE_PHOTO_CONTROLS)special=i==11?L"Back":L"Guide";
                else if(state.page==PAGE_PHOTO_EFFECTS){if(i<FX_RESET){photo_effect_value(&state.effects,i,detail,80);special=detail;special_arrows=1;}else special=i==FX_RESET?L"Reset":L"Back";}
                else if(state.page==PAGE_PHOTO_WATERMARK){if(i==MARK_ENABLED)special_toggle=state.effects.watermark&&state.effects.name[0];else if(i<MARK_BACK){special=photo_mark_value(&state.effects,i,detail,80);special_arrows=i!=MARK_NAME;}else special=L"Back";}
                else if(state.page==PAGE_FAVORITE_SEARCH){if(i==0){special=fav_category_names[state.fav_search_category];special_arrows=1;}else if(i==1){fav_carousel_label(state.fav_carousel_index,detail,80);special=detail;special_arrows=1;}else if(i==fav_match_count+2)special=L"Back";else if(state.fav_search_mode){const FavoriteCatalogItem *it=fav_catalog_item(fav_ids[i-2]);special=it?it->category_label:L"Open";}else{int pinned=fav_is_pinned(state.favorites,state.favorite_count,fav_ids[i-2]);special=pinned?L"Pinned":state.favorite_count>=MENU_MAX_FAVORITES?L"Full (5/5)":L"Pin";}}
                if(special_toggle>=0)toggle_switch(dc,control,special_toggle,focused);else value_chip(dc,control,special,focused,special_arrows);
                continue;
            }
            int toggle=-1;const wchar_t *value=NULL;wchar_t formatted[80]={0};int arrows=0;
            switch(id){
                case SETTING_ICONS:value=menu_overlay_icons_label(state.playstation_icons);arrows=1;break;
                case SETTING_SCALE:swprintf(formatted,80,L"%d%%",menu_scale(&state));value=formatted;arrows=1;break;
                case SETTING_AUTO_LAUNCH:toggle=menu_auto_launch(&state);break;
                case SETTING_AUTO_ICONS:toggle=state.auto_icons;break;
                case SETTING_GUIDE:toggle=menu_guide_enabled(&state);break;
                case SETTING_GAMEBAR:toggle=!state.gamebar_shortcut;break;
                case SETTING_ACCESS:value=state.first_player_only?L"Player 1":L"Either pad";arrows=1;break;
                case SETTING_FONT:swprintf(formatted,80,L"%d px",16+state.font_index*2);value=formatted;arrows=1;break;
                case SETTING_BOX_STYLE:{static const wchar_t *names[]={L"Rounded",L"Square",L"Outline",L"Pill",L"Octagon"};value=names[state.box_style];arrows=1;break;}
                case SETTING_WINDOW_SIZE:{static const wchar_t *names[]={L"Compact",L"Expanded",L"Tall"};value=names[state.window_size];arrows=1;break;}
                case SETTING_SKIP_SPLASHES:toggle=state.skip_splashes;break;
                case SETTING_SUPPRESS_ONLINE_NOTICES:toggle=state.suppress_online_notices;break;
                case SETTING_STARTUP_POPUPS:toggle=state.startup_popups;break;
                case SETTING_SCREENSHOT_UI:toggle=state.screenshot_include_ui;break;
                case SETTING_AUDIO_FOCUS:toggle=state.mute_background;break;
                case SETTING_DECISION_REPLAY:toggle=state.decision_replays;break;
                case SETTING_REPLACE_ONLINE:toggle=state.replace_online_tab;break;
                case SETTING_UNLOCK_DLC:toggle=state.unlock_dlc;break;
                case SETTING_FAVORITES_FIRST:toggle=state.open_favorites_first;break;
                case SETTING_LINK_PARSECTAGON:value=L"parsectagon.cc";break;
                case SETTING_LINK_DISCORD:value=L"discord.gg";break;
                case SETTING_LINK_GITHUB:value=L"GitHub";break;
                case SETTING_INSTANT_REPLAY:toggle=state.instant_replay;break;
                case SETTING_REMOVE_GLOVES:toggle=state.remove_gloves;break;
                case SETTING_ASSIST_TEST_PRESET: case SETTING_ASSIST_SPEED_PERCENT: case SETTING_ASSIST_DURATION_PERCENT: case SETTING_NO_SLOWMO_ASSISTS:value=assist_setting_value(&state,id,formatted,80);arrows=1;break;
                case SETTING_BLOOD_GORE:{static const wchar_t *gl[]={L"Off (Clean)",L"Low",L"Normal",L"Heavy",L"Brutal"};value=gl[(state.blood_gore_level>=0&&state.blood_gore_level<=4)?state.blood_gore_level:2];arrows=1;break;}
                case SETTING_NO_DOCTOR_STOPPAGE:toggle=state.no_doctor_stoppage;break;
                case SETTING_HIDE_GAME_HUD:toggle=state.hide_game_hud;break;
                case SETTING_FIGHT_SPEED:{static const wchar_t *fs[]={L"0.50x Slow-Mo",L"0.75x Tactical",L"1.0x Normal",L"1.25x Fast",L"1.50x Turbo"};value=fs[(state.fight_speed>=0&&state.fight_speed<=4)?state.fight_speed:2];arrows=1;break;}
                case SETTING_REF_STOPPAGE:{static const wchar_t *rs[]={L"Normal",L"Late (Yamasaki)",L"Disabled (No Stop)"};value=rs[(state.ref_stoppage_mode>=0&&state.ref_stoppage_mode<=2)?state.ref_stoppage_mode:0];arrows=1;break;}
                case SETTING_FIGHT_RULESET:{static const wchar_t *fr[]={L"Normal",L"Bare-Knuckle",L"Glass Cannon",L"Iron Chin",L"Rampage Slams"};value=fr[(state.fight_ruleset>=0&&state.fight_ruleset<=4)?state.fight_ruleset:0];arrows=1;break;}
                case SETTING_AI_STYLE:{static const wchar_t *ai[]={L"Normal",L"Stand & Bang",L"Brawler",L"Dagestani",L"Sub Hunter"};value=ai[(state.ai_fight_style>=0&&state.ai_fight_style<=4)?state.ai_fight_style:0];arrows=1;break;}
                case SETTING_BROADCAST_FOV:{static const wchar_t *bf[]={L"Default",L"Cinematic (-8\x00B0)",L"Wide (+10\x00B0)",L"Ultra-Wide (+20\x00B0)",L"Max (+30\x00B0)"};value=bf[(state.broadcast_fov>=0&&state.broadcast_fov<=4)?state.broadcast_fov:0];arrows=1;break;}
                case SETTING_HIDE_REFEREE:toggle=state.hide_referee;break;
                case SETTING_AVATAR_ALWAYS:toggle=state.avatar_mode==2;break;
                case SETTING_UI_STYLE:value=menu_is_modern_ui(state.layout_style)?L"Modern":L"Classic";arrows=1;break;
                case SETTING_MASTER_PRESET:value=master_preset_names[state.master_preset];arrows=1;break;
                case SETTING_LAYOUT_STYLE:value=layout_style_names[state.layout_style];arrows=1;break;
                case SETTING_BACKDROP_STYLE:value=state.backdrop_style==BACKDROP_GLASS?L"Glass":L"Opaque";arrows=1;break;
                case SETTING_SCRIM_MODE:{static const wchar_t *m[]={L"Off",L"Full Screen",L"Top Half"};value=m[state.scrim_mode>=0&&state.scrim_mode<=2?state.scrim_mode:1];arrows=1;break;}
                case SETTING_SCRIM_OPACITY:{static wchar_t opbuf[16];swprintf(opbuf,16,L"%d%%",state.scrim_opacity>=0&&state.scrim_opacity<=85?state.scrim_opacity:20);value=opbuf;arrows=1;break;}
                case SETTING_SCRIM_PRESET:{static const wchar_t *p[]={L"Octagon Arena",L"Fight Night",L"Championship Gold",L"Carbon Mesh",L"Pure Black"};value=p[state.scrim_preset>=0&&state.scrim_preset<5?state.scrim_preset:0];arrows=1;break;}
                case SETTING_THEME:value=theme_choices[bindings.theme_choice];break;
                case SETTING_EXPERIMENTAL:value=L"Open";break;
                case SETTING_BACK:value=L"Back";break;
                default:value=L"Open";break;
            }
#ifdef UFC4_OVERLAY
            if(id==SETTING_LAUNCHER||id==SETTING_AVATAR_REPAIR||id==SETTING_AVATAR_ALWAYS||id==SETTING_DECISION_REPLAY||id==SETTING_INSTANT_REPLAY||id==SETTING_NO_SLOWMO_ASSISTS||id==SETTING_ASSIST_TEST_PRESET||id==SETTING_ASSIST_SPEED_PERCENT||id==SETTING_ASSIST_DURATION_PERCENT||id==SETTING_BLOOD_GORE||id==SETTING_NO_DOCTOR_STOPPAGE||id==SETTING_HIDE_GAME_HUD||id==SETTING_FIGHT_SPEED||id==SETTING_REF_STOPPAGE||id==SETTING_FIGHT_RULESET||id==SETTING_REMOVE_GLOVES||id==SETTING_AI_STYLE||id==SETTING_BROADCAST_FOV||id==SETTING_HIDE_REFEREE||id==SETTING_STARTUP_PATCH||id==SETTING_UPDATE||id==SETTING_DIAGNOSTICS){value=L"Unavailable";toggle=-1;arrows=0;}
#endif
            if(toggle>=0)toggle_switch(dc,control,toggle,focused);
            else if(menu_setting_page(state.page)&&id==SETTING_SCRIM_OPACITY){
                int op=(state.scrim_opacity>=0&&state.scrim_opacity<=85)?state.scrim_opacity:20;
                wchar_t opb[16];swprintf(opb,16,L"%d%%",op);
                RECT vr={control.left,control.top,control.left+44,control.bottom};
                text(dc,font_small,opb,vr,focused?RGB(255,255,255):paint_theme.accent,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
                int tr_l=control.left+48,tr_r=control.right-10,tr_cy=(control.top+control.bottom)/2;
                RECT track={tr_l,tr_cy-3,tr_r,tr_cy+3};HBRUSH tb=CreateSolidBrush(RGB(32,38,52));FillRect(dc,&track,tb);DeleteObject(tb);
                int fill_w=(tr_r-tr_l)*op/85;
                if(fill_w>0){RECT fr={tr_l,tr_cy-3,tr_l+fill_w,tr_cy+3};HBRUSH fb=CreateSolidBrush(paint_theme.accent);FillRect(dc,&fr,fb);DeleteObject(fb);}
                int bx=tr_l+fill_w,rad=focused?7:5;
                HBRUSH bb=CreateSolidBrush(RGB(255,255,255));HPEN bp=CreatePen(PS_SOLID,focused?2:1,paint_theme.accent);
                HGDIOBJ ob2=SelectObject(dc,bb),op2=SelectObject(dc,bp);Ellipse(dc,bx-rad,tr_cy-rad,bx+rad,tr_cy+rad);
                SelectObject(dc,ob2);SelectObject(dc,op2);DeleteObject(bb);DeleteObject(bp);
            }
            else value_chip(dc,control,value?value:L"Open",focused,arrows);
        }
        RECT foot={48,r.bottom-58,r.right-48,r.bottom-24};
        draw_modern_footer(dc,foot,&state,&paint_theme,bindings.box_style,ps,message[0]?message:(conflict?L"Game Bar active":L""),1);
        return;
    }
    if(menu_modern_welcome_page(&state)){
        RECT panel={24,16,r.right-24,r.bottom-16};
        row_surface(dc,panel,bindings.box_style,bindings.box_style==3?22:12,paint_theme.surface,paint_theme.border);
        RECT eyebrow={50,30,r.right-50,54},title_box={50,53,r.right-50,100},intro={50,101,r.right-50,129};
        text(dc,font_stat_label,L"FIRST RUN",eyebrow,paint_theme.accent,DT_LEFT|DT_SINGLELINE);
        text(dc,font_title,OVERLAY_APP_TITLE,title_box,paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_small,L"Review the active defaults and your game compatibility.",intro,paint_theme.muted,DT_LEFT|DT_SINGLELINE);
        const wchar_t *names[]={L"Skip intros",L"Suppress online notices",L"Guide button opens overlay",L"Launch " OVERLAY_GAME_NAME L" after PC restart"};
        const int enabled[]={state.skip_splashes,state.suppress_online_notices,menu_guide_enabled(&state),menu_auto_launch(&state)};
        RECT section={50,145,r.right-50,171};text(dc,font_stat_label,L"CURRENT SETTINGS",section,paint_theme.accent,DT_LEFT|DT_SINGLELINE);
        for(int i=0;i<4;++i){int y=176+i*47;RECT box={48,y,r.right-48,y+41};row_surface(dc,box,bindings.box_style,bindings.box_style==3?19:7,RGB(15,20,28),paint_theme.border);RECT label={box.left+18,y+4,box.right-100,y+37},value={box.right-83,y+4,box.right-18,y+37};text(dc,font_main,names[i],label,paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE);text(dc,font_small,enabled[i]?L"On":L"Off",value,enabled[i]?paint_theme.accent:paint_theme.muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        RECT compatibility={50,373,r.right-50,398};text(dc,font_stat_label,L"GAME & CHEAT COMPATIBILITY",compatibility,paint_theme.accent,DT_LEFT|DT_SINGLELINE);
        RECT version={48,405,r.right-48,447};row_surface(dc,version,bindings.box_style,bindings.box_style==3?19:7,RGB(15,20,28),paint_theme.border);RECT version_label={66,409,r.right-235,443},version_value={r.right-226,409,r.right-66,443};text(dc,font_main,L"Installed " OVERLAY_GAME_NAME,version_label,paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE);text(dc,font_small,installed_game_version.known?installed_game_version.label:L"Unknown",version_value,installed_game_version.older_than_01006?RGB(255,196,94):paint_theme.accent,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
        RECT advice_box={48,454,r.right-48,500},advice={65,460,r.right-65,494};row_surface(dc,advice_box,bindings.box_style,bindings.box_style==3?18:7,RGB(45,39,25),RGB(158,121,53));
#ifdef UFC4_OVERLAY
        const wchar_t *advice_text=L"UFC 4 v28.00 overlay: Live cheats & fight reports active; Career/Photo coming soon.";
#else
        const wchar_t *advice_text=installed_game_version.older_than_01006?L"Cheats may fail. Update UFC 6 to v01.006 or newer.":installed_game_version.known?L"Cheats target v01.006; older versions may not work.":L"Cheat support unknown. UFC 6 v01.006 is recommended.";
#endif
        text(dc,font_small,advice_text,advice,RGB(255,207,105),DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        RECT button={48,521,r.right-48,565};row_surface(dc,button,bindings.box_style,bindings.box_style==3?18:7,paint_theme.focus,paint_theme.focus_border);RECT button_text={68,525,r.right-68,561};text(dc,font_main,L"Continue to overlay",button_text,paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        RECT foot={48,r.bottom-58,r.right-48,r.bottom-24};
        draw_modern_footer(dc,foot,&state,&paint_theme,bindings.box_style,ps,L"Continue",1);
        return;
    }
    if(menu_modern_dialog_page(&state)){
        const wchar_t *heading=state.page==PAGE_LOBBY_ACCOUNT?L"Parsectagon account":state.page==PAGE_AVATAR_REPAIR?L"Fix career avatar":state.page==PAGE_AVATAR_ALWAYS?L"Image readback always on":state.page==PAGE_STARTUP_CONFIRM?(state.startup_patch_enable?L"Enable startup bypass?":L"Restore startup screens?"):state.page==PAGE_PERFORMANCE_RESTART?L"Save and restart?":state.page==PAGE_PERFORMANCE_DISCARD?L"Discard edits?":state.page==PAGE_GAME_ICONS_CONFIRM?(state.game_icons_style==0?L"Apply Xbox icons?":state.game_icons_style==1?L"Apply keyboard icons?":L"Restore PlayStation icons?"):state.page==PAGE_CAREER_ADD?(state.career_kind==CAREER_MOVES?L"Max all learned moves?":state.career_kind==CAREER_GRADES?L"Set all grades to A?":state.career_kind==CAREER_DAYS?L"Refill training days?":state.career_kind==CAREER_FITNESS?L"Restore fitness?":state.career_kind==0?L"Add money?":L"Add skill points?"):state.page==PAGE_SCREENSHOT?L"Screenshot saved":state.page==PAGE_RESET?L"Reset settings?":state.page==PAGE_RESTART?L"Restart game?":state.page==PAGE_QUIT?L"Quit game?":state.page==PAGE_REBOOT?(state.shutdown_countdown?L"Restarting PC":L"Restart PC?"):(state.shutdown_countdown?L"Shutting down PC":L"Shut down PC?");
        const wchar_t *description=state.page==PAGE_LOBBY_ACCOUNT?L"Link in your browser. Only fight reports can be uploaded.":state.page==PAGE_AVATAR_REPAIR?L"Rebuild a striped Saved Careers portrait.":state.page==PAGE_AVATAR_ALWAYS?L"Experimental image readback; a restart is required.":state.page==PAGE_STARTUP_CONFIRM?L"Save your progress before the game restarts.":state.page==PAGE_PERFORMANCE_RESTART?L"Save graphics settings and relaunch through PORTHEON.":state.page==PAGE_PERFORMANCE_DISCARD?L"Keep editing or discard unsaved graphics changes.":state.page==PAGE_GAME_ICONS_CONFIRM?L"The game will close and relaunch through your launcher.":state.page==PAGE_CAREER_ADD?L"This change applies once and is included in normal game saves.":state.page==PAGE_SCREENSHOT?L"The capture is saved in your Windows Screenshots folder.":state.page==PAGE_RESET?L"Restore overlay and launcher defaults.":state.page==PAGE_RESTART?L"Close this session and use the saved launcher settings.":state.page==PAGE_QUIT?L"Close " OVERLAY_GAME_NAME L" normally through your launcher.":state.page==PAGE_REBOOT?(menu_auto_launch(&state)?L"Game auto-launch: On. Change it in Settings.":L"Game auto-launch: Off. Change it in Settings."):L"Close the game and turn off this PC.";
        RECT panel={24,16,r.right-24,r.bottom-16};
        row_surface(dc,panel,bindings.box_style,bindings.box_style==3?22:12,paint_theme.surface,paint_theme.border);
        RECT eyebrow={50,30,r.right-50,54},title_box={50,52,r.right-50,96},info={50,97,r.right-50,123};
        text(dc,font_stat_label,L"PARSECTAGON OVERLAY  /  CONFIRMATION",eyebrow,paint_theme.accent,DT_LEFT|DT_SINGLELINE);
        text(dc,font_title,heading,title_box,paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        text(dc,font_small,description,info,paint_theme.muted,DT_LEFT|DT_SINGLELINE|DT_END_ELLIPSIS);
        wchar_t detail[256]=L"",detail2[256]=L"";
        if(state.page==PAGE_LOBBY_ACCOUNT){
            if(lobby.account_status==2)swprintf(detail,256,L"Linked fighter: %ls  ·  %ls",lobby.account_name[0]?lobby.account_name:L"Fighter",lobby.account_rank[0]?lobby.account_rank:L"Unranked");
            else if(lobby.account_status==1)swprintf(detail,256,L"Waiting for browser approval  ·  Code %ls",lobby.account_code[0]?lobby.account_code:L"...");
            else if(lobby.account_status<0)swprintf(detail,256,L"Link failed: %ls",lobby.account_error[0]?lobby.account_error:L"Check the browser and server URL.");
            else wcscpy(detail,L"This PC is not linked to a Parsectagon fighter.");
            wcscpy(detail2,L"Upload-only key. Your password stays in the browser.");
        }else if(state.page==PAGE_AVATAR_REPAIR||state.page==PAGE_AVATAR_ALWAYS){
            const wchar_t *steps[4];
            if(state.page==PAGE_AVATAR_ALWAYS){steps[0]=L"Read back GPU images on every game launch.";steps[1]=L"Untested in long gameplay; performance may drop.";steps[2]=(southpaw_input_is_host()?L"Applies to the UFC 6 entry in Southpaw settings.":L"Applies to both PORTHEON UFC 6 engines.");steps[3]=L"Restart to apply; Off restores your prior setting.";}
            else if(state.avatar_mode==1){steps[0]=L"Image readback is On for this repair session.";steps[1]=L"Open Edit Appearance; save without changes.";steps[2]=L"Check the portrait in Saved Careers.";steps[3]=L"Finish restores settings and restarts UFC 6.";}
            else if(state.avatar_mode==2){steps[0]=L"Image readback is already always On.";steps[1]=L"Open Edit Appearance; save without changes.";steps[2]=L"Check the portrait in Saved Careers.";steps[3]=L"Use the switch to turn readback Off later.";}
            else{steps[0]=L"Save your game progress before starting.";steps[1]=L"Restart UFC 6 with image readback On.";steps[2]=L"Open Edit Appearance; save without changes.";steps[3]=L"Return here; Finish restores settings and restarts.";}
            for(int i=0;i<4;++i){RECT step={56,142+i*30,r.right-56,170+i*30};text(dc,font_small,steps[i],step,i==1&&state.page==PAGE_AVATAR_ALWAYS?RGB(245,190,88):paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
        }else if(state.page==PAGE_SCREENSHOT){swprintf(detail,256,L"Saved file: %ls",filename);}
        else if(state.page==PAGE_CAREER_ADD){wchar_t amount[32],balance[32];int kind=state.career_kind;format_number((kind==CAREER_GRADES||kind==CAREER_MOVES)?0:kind==CAREER_DAYS?7:kind==CAREER_FITNESS?100:menu_career_amount(&state,kind),amount);format_number((kind==CAREER_GRADES||kind==CAREER_MOVES)?0:kind==CAREER_DAYS?career_state.training_days:kind==CAREER_FITNESS?career_state.fitness/100:career_state.balance[kind],balance);swprintf(detail,256,kind==CAREER_MOVES?L"Upgrade %ls to 5★":kind==CAREER_GRADES?L"Set every sparring challenge pack to Grade A":kind==CAREER_DAYS?L"Restore 7 days in this training week":kind==CAREER_FITNESS?L"Set this career fighter to 100%% fitness":kind==0?L"Add $%ls to this career":L"Add %ls skill points to this career",kind==CAREER_MOVES?move_group_label(state.move_group_index):amount);swprintf(detail2,256,kind==CAREER_MOVES?L"Unlearned slots stay untouched. Save normally.":kind==CAREER_GRADES?L"Includes unattempted packs. Save normally.":kind==CAREER_DAYS?L"Current training days: %ls":kind==CAREER_FITNESS?L"Current fitness: %ls%%":kind==0?L"Current balance: $%ls":L"Current skill points: %ls",balance);}
        else if(state.page==PAGE_RESET){wcscpy(detail,L"Windows Game Bar preference and screenshots are kept.");}
        else if(state.page==PAGE_STARTUP_CONFIRM){wcscpy(detail,state.startup_patch_enable?L"No image matching or button presses are needed.":L"Restore the original title and offline-warning scripts.");wcscpy(detail2,L"Original scripts are backed up and verified locally.");}
        else if(state.page==PAGE_GAME_ICONS_CONFIRM){wcscpy(detail,state.game_icons_style==0?L"Use Xbox prompts throughout the game.":state.game_icons_style==1?L"Use selected keyboard and mouse bindings.":L"Restore original PlayStation prompts.");wcscpy(detail2,state.game_icons_style==2?L"Uses your verified local restore backup.":L"Original artwork is backed up first.");}
        else if(state.page==PAGE_PERFORMANCE_RESTART){wcscpy(detail,L"Save your game progress first. Settings apply at startup.");}
        else if(state.page==PAGE_PERFORMANCE_DISCARD){wcscpy(detail,L"Discarding keeps settings currently saved in PORTHEON.");}
        else if(state.page==PAGE_REBOOT||state.page==PAGE_SHUTDOWN){if(state.shutdown_countdown)swprintf(detail,256,L"%d seconds to cancel",state.shutdown_seconds);else wcscpy(detail,L"Hold the confirm button for three seconds. A ten-second cancel window follows.");}
        else if(state.page==PAGE_RESTART||state.page==PAGE_QUIT){wcscpy(detail,L"Unsaved game progress may be lost.");}
        if(detail[0]){RECT line={56,152,r.right-56,184};text(dc,font_main,detail,line,state.page==PAGE_REBOOT||state.page==PAGE_SHUTDOWN||state.page==PAGE_LOBBY_ACCOUNT?paint_theme.accent:paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
        if(detail2[0]){RECT line={56,192,r.right-56,222};text(dc,font_small,detail2,line,paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
        if(menu_power_page(&state)&&state.shutdown_holding){RECT track={56,256,r.right-56,265};HBRUSH background=CreateSolidBrush(paint_theme.border);FillRect(dc,&track,background);DeleteObject(background);RECT fill=track;fill.right=fill.left+(fill.right-fill.left)*state.shutdown_progress/3000;HBRUSH accent=CreateSolidBrush(paint_theme.accent);FillRect(dc,&fill,accent);DeleteObject(accent);}
        int rows=menu_rows(&state);
        for(int i=0;i<rows;++i){const wchar_t *label=state.page==PAGE_STARTUP_CONFIRM?(i==0?L"Cancel":state.startup_patch_enable?L"Enable and restart game":L"Restore and restart game"):state.page==PAGE_LOBBY_ACCOUNT?lobby_account_labels[i]:state.page==PAGE_AVATAR_REPAIR?avatar_repair_labels[i]:state.page==PAGE_AVATAR_ALWAYS?avatar_always_labels[i]:state.page==PAGE_PERFORMANCE_RESTART?performance_restart[i]:state.page==PAGE_PERFORMANCE_DISCARD?performance_discard[i]:state.page==PAGE_GAME_ICONS_CONFIRM?game_icons_confirm_labels[i]:state.page==PAGE_CAREER_ADD?career_labels[i]:state.page==PAGE_SCREENSHOT?screenshot_labels[i]:state.page==PAGE_RESET?reset_labels[i]:state.page==PAGE_QUIT?quit_labels[i]:menu_power_page(&state)?shutdown_labels[i]:restart_labels[i];int top=304+i*50,focused=i==state.selection;RECT row={48,top,r.right-48,top+44};row_surface(dc,row,bindings.box_style,bindings.box_style==3?18:7,focused?paint_theme.focus:RGB(15,20,28),focused?paint_theme.focus_border:paint_theme.border);if(focused){RECT marker={row.left+1,top+7,row.left+4,top+37};HBRUSH b=CreateSolidBrush(paint_theme.accent);FillRect(dc,&marker,b);DeleteObject(b);}RECT text_box={row.left+20,top+2,row.right-20,top+42};text(dc,font_main,label,text_box,focused?paint_theme.text:paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
        RECT foot={48,r.bottom-58,r.right-48,r.bottom-24};
        draw_modern_footer(dc,foot,&state,&paint_theme,bindings.box_style,ps,message[0]?message:(conflict?L"Game Bar active":L""),1);
        return;
    }
    if(state.page==PAGE_AVATAR_REPAIR||state.page==PAGE_AVATAR_ALWAYS){
        const wchar_t *steps[4];
        if(state.page==PAGE_AVATAR_ALWAYS){
            steps[0]=L"Read back GPU images on every game launch.";
            steps[1]=L"Untested in long gameplay; performance may drop.";
            steps[2]=(southpaw_input_is_host()?L"Applies to the UFC 6 entry in Southpaw settings.":L"Applies to both PORTHEON UFC 6 engines.");
            steps[3]=L"Restart to apply; Off restores your prior setting.";
        }else if(state.avatar_mode==1){
            steps[0]=L"Image readback is On for this repair session.";
            steps[1]=L"Open Edit Appearance; save without changes.";
            steps[2]=L"Check the portrait in Saved Careers.";
            steps[3]=L"Finish restores settings and restarts UFC 6.";
        }else if(state.avatar_mode==2){
            steps[0]=L"Image readback is already always On.";
            steps[1]=L"Open Edit Appearance; save without changes.";
            steps[2]=L"Check the portrait in Saved Careers.";
            steps[3]=L"Use the switch to turn readback Off later.";
        }else{
            steps[0]=L"Save your game progress before starting.";
            steps[1]=L"Restart UFC 6 with image readback On.";
            steps[2]=L"Open Edit Appearance; save without changes.";
            steps[3]=L"Return here; Finish restores settings and restarts.";
        }
        for(int i=0;i<4;++i){RECT box={49,92+i*24,527,116+i*24};
            text(dc,font_small,steps[i],box,i==1&&state.page==PAGE_AVATAR_ALWAYS?RGB(245,190,88):paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
    }
    int first=menu_first_row(&state);
    for(int i=0;i<menu_rows(&state);++i) {
        if(menu_scroll_page(state.page)&&(i<first||i>=first+menu_visible_rows(&state)))continue;
        int gi=menu_setting_id(state.page,i);
        int top,height;row_geometry(state.page,i,first,state.lobby_room_count,lobby_grid_columns(&state),lobby_visible_rooms(&state),state.online_takeover,&top,&height);
        RECT row={36,top,r.right-36,top+height};
        int focused=i==selection;
        int danger=(state.page==PAGE_MAIN&&(i==MAIN_QUIT||i==MAIN_REBOOT||i==MAIN_SHUTDOWN))||(menu_power_page(&state)&&i==1);
        RECT surface=row;
        row_surface(dc,surface,bindings.box_style,bindings.box_style==1?0:bindings.box_style==3?height:10,focused?(danger?RGB(54,35,41):paint_theme.focus):(bindings.box_style==2?paint_theme.background:paint_theme.surface),focused?(danger?RGB(173,98,106):paint_theme.focus_border):paint_theme.border);
        if(focused){RECT accent={37,top+6,40,top+height-6};HBRUSH mark=CreateSolidBrush(danger?RGB(245,143,150):paint_theme.accent);FillRect(dc,&accent,mark);DeleteObject(mark);}
        COLORREF color=ufc4_row_unavailable(state.page,i,gi)?paint_theme.muted:(focused?RGB(244,250,246):danger?RGB(227,159,165):paint_theme.text);
        RECT control=row;
        row.left+=18;
        RECT label_row=row;
        if(state.page==PAGE_MAIN&&i==MAIN_LOBBY)label_row.left+=27;
        if(state.page==PAGE_MAIN&&i==MAIN_REBOOT)label_row.right=330;
        if(menu_setting_page(state.page)&&gi==SETTING_SHORTCUT)label_row.right=280;
        else if(menu_setting_page(state.page)&&(gi==SETTING_ICONS||gi==SETTING_SCALE||gi==SETTING_ACCESS||gi==SETTING_FONT||gi==SETTING_BOX_STYLE||gi==SETTING_WINDOW_SIZE||gi==SETTING_UI_STYLE||gi==SETTING_MASTER_PRESET||gi==SETTING_LAYOUT_STYLE||gi==SETTING_BACKDROP_STYLE||gi==SETTING_SCRIM_MODE||gi==SETTING_SCRIM_OPACITY||gi==SETTING_SCRIM_PRESET))label_row.right=345;
        else if((menu_setting_page(state.page)&&(gi==SETTING_UNLOCK_DLC||gi==SETTING_REPLACE_ONLINE||gi==SETTING_SCREENSHOT_UI||gi==SETTING_INSTANT_REPLAY||gi==SETTING_NO_SLOWMO_ASSISTS||gi==SETTING_ASSIST_TEST_PRESET||gi==SETTING_ASSIST_SPEED_PERCENT||gi==SETTING_ASSIST_DURATION_PERCENT||gi==SETTING_BLOOD_GORE||gi==SETTING_NO_DOCTOR_STOPPAGE||gi==SETTING_HIDE_GAME_HUD||gi==SETTING_FIGHT_SPEED||gi==SETTING_REF_STOPPAGE||gi==SETTING_FIGHT_RULESET||gi==SETTING_REMOVE_GLOVES||gi==SETTING_AI_STYLE||gi==SETTING_BROADCAST_FOV||gi==SETTING_HIDE_REFEREE||gi==SETTING_AVATAR_ALWAYS||gi==SETTING_STARTUP_POPUPS||gi==SETTING_SKIP_SPLASHES||gi==SETTING_SUPPRESS_ONLINE_NOTICES||gi==SETTING_AUTO_LAUNCH||gi==SETTING_AUTO_ICONS||gi==SETTING_GUIDE||gi==SETTING_GAMEBAR))||(state.page==PAGE_CHEATS&&(i<2||i==7)))label_row.right=410;
        else if(state.page==PAGE_CHEATS&&(i==2||i==3||i==4||i==8))label_row.right=300;
        if(state.page==PAGE_KEYBINDS&&i<BIND_COUNT)label_row.right=285;
        if(state.page==PAGE_BINDING&&i<2)label_row.right=280;
        if(state.page==PAGE_PHOTO_EFFECTS||state.page==PAGE_PHOTO_WATERMARK)label_row.right=300;
        wchar_t lobby_label[160]={0};
        if(state.page==PAGE_LOBBY){
            if(i==0)wcscpy(lobby_label,L"Open fight lobby in browser");
            else if(i<=lobby.room_count)lstrcpynW(lobby_label,lobby.rooms[i-1].title,160);
            else wcscpy(lobby_label,i==state.lobby_room_count+1?L"Refresh rooms":L"Back");
            if(i>0&&i<=lobby.room_count)label_row.right=r.right-245;
        }
        static const int main_binding[]={-1,BIND_SCREENSHOT,BIND_RESTART,BIND_CHEATS,BIND_PHOTO,-1,BIND_SETTINGS,BIND_QUIT,BIND_REBOOT,BIND_SHUTDOWN};
        int bound=state.page==PAGE_MAIN?main_binding[i]:state.page==PAGE_CHEATS&&i==10?BIND_BACKUP:-1;
        int has_binding=bound>=0&&(bindings.actions[bound].key||bindings.actions[bound].pad);
        if(state.page==PAGE_PERFORMANCE&&i<PERF_SAVE)label_row.right=i==PERF_SCALE?300:410;
        if(has_binding)label_row.right=300;
        if(state.page==PAGE_MAIN&&bindings.font_size==20){--label_row.top;++label_row.bottom;}
        if(state.page==PAGE_LOBBY&&i>0&&i<=lobby.room_count){
            LobbyRoom *room=&lobby.rooms[i-1];wchar_t detail[256];
            swprintf(detail,256,L"%ls   ·   %ls   ·   %ls   ·   %dW %dL",room->host,room->region,room->mode,room->wins,room->losses);
            RECT presence={row.left-14,top+12,row.left-7,top+19};HBRUSH dot=CreateSolidBrush(RGB(112,208,154));FillRect(dc,&presence,dot);DeleteObject(dot);
            RECT heading={row.left,top+4,r.right-250,top+30},meta={row.left,top+30,r.right-250,top+53};
            text(dc,font_main,lobby_label,heading,color,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
            text(dc,font_small,detail,meta,focused?RGB(209,226,215):paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
            lobby_rank_badge(dc,control,room,focused);
        }
        else text(dc,font_main,state.page==PAGE_LOBBY?lobby_label:state.page==PAGE_LOBBY_ACCOUNT?lobby_account_labels[i]:state.page==PAGE_AVATAR_REPAIR?avatar_repair_labels[i]:state.page==PAGE_AVATAR_ALWAYS?avatar_always_labels[i]:state.page==PAGE_WELCOME?welcome_labels[i]:state.page==PAGE_PERFORMANCE?performance_labels[i]:state.page==PAGE_PERFORMANCE_RESTART?performance_restart[i]:state.page==PAGE_PERFORMANCE_DISCARD?performance_discard[i]:state.page==PAGE_PHOTO_EFFECTS?effect_labels[i]:state.page==PAGE_PHOTO_WATERMARK?mark_labels[i]:state.page==PAGE_PHOTO?photo_labels[i]:state.page==PAGE_PHOTO_CONTROLS?photo_control_labels[i]:state.page==PAGE_SETTINGS_HOME?category_labels[i]:state.page==PAGE_KEYBINDS?(i==BIND_COUNT?L"Back":binding_names[i]):state.page==PAGE_BINDING?binding_labels[i]:state.page==PAGE_THEME?theme_choices[i]:state.page==PAGE_QUIT?quit_labels[i]:state.page==PAGE_BACKUPS?backup_labels[i]:state.page==PAGE_STARTUP?startup_labels[i]:state.page==PAGE_STARTUP_CONFIRM?game_icons_confirm_labels[i]:state.page==PAGE_GAME_ICONS?game_icons_labels[i]:state.page==PAGE_GAME_ICONS_CONFIRM?game_icons_confirm_labels[i]:state.page==PAGE_CHEATS?cheat_labels[i]:state.page==PAGE_MAIN?main_labels[i]:menu_setting_page(state.page)?setting_labels[gi]:state.page==PAGE_SCREENSHOT?screenshot_labels[i]:state.page==PAGE_RESET?reset_labels[i]:state.page==PAGE_CAREER_ADD?career_labels[i]:menu_power_page(&state)?shutdown_labels[i]:restart_labels[i],label_row,color,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        if(state.page==PAGE_MAIN&&i==MAIN_LOBBY){
            lobby_brand_mark_draw(dc,control.left+7,top+1);
            RECT badge={control.right-150,top+3,control.right-22,top+height-3};
            rounded_box(dc,badge,6,RGB(54,43,31),RGB(162,116,60));
            text(dc,font_stat_label,L"CLOSED BETA",badge,RGB(255,201,121),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }
        if(has_binding)binding_chip(dc,control,&bindings.actions[bound],focused,ps,0,bound==BIND_REBOOT?(menu_auto_launch(&state)?L"Auto: On":L"Auto: Off"):NULL);
        if(state.page==PAGE_PERFORMANCE&&i<PERF_SAVE){
            if(!state.performance_available)value_chip(dc,control,L"Unavailable",focused,0);
            else if(i<PERF_SCALE){const int flags[]={state.performance.crowd_off,state.performance.particles_off,state.performance.dof_off,state.performance.drs_off};toggle_switch(dc,control,!flags[i],focused);}
            else{wchar_t scale[64];if(state.performance.render_scale)swprintf(scale,64,L"%d%%",state.performance.render_scale);else wcscpy(scale,L"Launcher default");value_chip(dc,control,scale,focused,1);}
        }
        if(state.page==PAGE_PHOTO_EFFECTS&&i<FX_RESET){wchar_t value[64];photo_effect_value(&state.effects,i,value,64);value_chip(dc,control,value,focused,1);}
        if(state.page==PAGE_PHOTO_WATERMARK&&i<MARK_BACK){wchar_t value[64];PhotoEffects *p=&state.effects;
            if(i==MARK_ENABLED)toggle_switch(dc,control,p->watermark&&p->name[0],focused);
            else value_chip(dc,control,photo_mark_value(p,i,value,64),focused,i!=MARK_NAME);}
        if(state.page==PAGE_PHOTO&&i==2)toggle_switch(dc,control,state.photo_hud,focused);
        if(state.page==PAGE_PHOTO&&i==3)toggle_switch(dc,control,state.photo_cage,focused);
        if(state.page==PAGE_PHOTO&&i==4)toggle_switch(dc,control,!state.photo_help_hidden,focused);
        if(state.page==PAGE_PHOTO&&i==1)toggle_switch(dc,control,state.photo_frozen,focused);
        if(state.page==PAGE_PHOTO&&i==0)value_chip(dc,control,state.photo_active?L"Active":L"Off",focused,0);
        if(state.page==PAGE_PHOTO&&i==11)value_chip(dc,control,menu_photo_speed_label(state.photo_speed),focused,1);
        if(state.page==PAGE_PHOTO_CONTROLS&&i==8)controller_artwork_draw(dc,control.right-44,control.top+2,26,26,PAD_UP,ps);
        if(state.page==PAGE_PHOTO_CONTROLS&&i>=4&&i<=7){const uint32_t icons[]={PAD_A,0x8000,0x1000,PAD_B};controller_artwork_draw(dc,control.right-44,control.top+2,26,26,icons[i-4],ps);}
        if(state.page==PAGE_KEYBINDS&&i<BIND_COUNT)binding_chip(dc,control,&bindings.actions[i],focused,ps,i==BIND_OPEN,NULL);
        if(state.page==PAGE_BINDING&&i<2){
            if(state.capturing)value_chip(dc,control,L"Recording...",focused,0);
            else if(i==0){wchar_t label[100];binding_key_label(bindings.actions[state.binding_action].key,label,100);value_chip(dc,control,label,focused,0);}
            else{ActionBinding chord={.pad=bindings.actions[state.binding_action].pad};binding_chip(dc,control,&chord,focused,ps,0,NULL);}
        }
        if(state.page==PAGE_THEME&&i<6&&i==bindings.theme_choice)value_chip(dc,control,i==0?paint_theme.name:L"Selected",focused,0);
#ifdef UFC4_OVERLAY
        if(state.page==PAGE_CHEATS&&i==3)toggle_switch(dc,control,state.unlock_dlc,focused);
        if(state.page==PAGE_CHEATS&&i==2)value_chip(dc,control,ko_state==1?L"Armed / Cancel":L"Arm",focused,0);
        if(state.page==PAGE_CHEATS&&i<2)toggle_switch(dc,control,cheat_enabled[i],focused);
#else
        if(state.page==PAGE_CHEATS&&i==8){wchar_t factor[32];int multiplier=menu_training_multiplier(&state);swprintf(factor,32,multiplier==1?L"1x (Off)":L"%dx",multiplier);value_chip(dc,control,factor,focused,1);}
        if(state.page==PAGE_CHEATS&&i==10)value_chip(dc,control,move_group_label(state.move_group_index),focused,1);
        if(state.page==PAGE_CHEATS&&i==11){wchar_t factor[32];int multiplier=menu_move_xp_multiplier(&state);swprintf(factor,32,multiplier==1?L"1x (Off)":L"%dx",multiplier);value_chip(dc,control,factor,focused,1);}
        if(state.page==PAGE_CHEATS&&i==7)toggle_switch(dc,control,career_state.longevity_requested,focused);
        if(state.page==PAGE_CHEATS&&i==2)value_chip(dc,control,ko_state==1?L"Armed / Cancel":L"Arm",focused,0);
        if(state.page==PAGE_CHEATS&&i<2)toggle_switch(dc,control,cheat_enabled[i],focused);
        if(state.page==PAGE_CHEATS&&(i==3||i==4)){
            wchar_t amount[32],value_text[64];format_number(menu_career_amount(&state,i-3),amount);
            int pending=career_state.status==CAREER_PENDING&&career_state.kind==i-3;
            swprintf(value_text,64,pending?L"Pending...":i==3?L"$%ls":L"%ls",amount);
            value_chip(dc,control,value_text,focused,!pending);
        }
#endif
        if(menu_power_page(&state)&&i==1&&state.shutdown_holding){
            wchar_t progress[40];swprintf(progress,40,L"%.1f / 3 s",state.shutdown_progress/1000.0);
            RECT value={330,row.top+5,r.right-55,row.bottom};text(dc,font_small,progress,value,color,DT_RIGHT|DT_SINGLELINE);
            RECT bar={36,top+height-4,36+(r.right-72)*state.shutdown_progress/3000,top+height};
            HBRUSH fill_bar=CreateSolidBrush(RGB(221,246,197));FillRect(dc,&bar,fill_bar);DeleteObject(fill_bar);
        }
        if(state.page==PAGE_MAIN&&i==MAIN_REBOOT&&!has_binding){
            int on=menu_auto_launch(&state),middle=(control.top+control.bottom)/2;
            RECT dot={control.right-145,middle-3,control.right-139,middle+3};
            rounded_box(dc,dot,6,on?RGB(113,211,141):RGB(128,141,157),on?RGB(113,211,141):RGB(128,141,157));
            RECT value={control.right-134,control.top,control.right-14,control.bottom};
            text(dc,font_small,on?L"Auto-launch: On":L"Auto-launch: Off",value,focused?RGB(229,234,242):RGB(168,184,202),DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
        }
        if(menu_setting_page(state.page)&&gi==SETTING_INSTANT_REPLAY)toggle_switch(dc,control,state.instant_replay,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_REMOVE_GLOVES)toggle_switch(dc,control,state.remove_gloves,focused);
        if(menu_setting_page(state.page)&&(gi==SETTING_NO_SLOWMO_ASSISTS||gi==SETTING_ASSIST_TEST_PRESET||gi==SETTING_ASSIST_SPEED_PERCENT||gi==SETTING_ASSIST_DURATION_PERCENT)){wchar_t value[48];text(dc,font_small,assist_setting_value(&state,gi,value,48),control,focused?paint_theme.accent:paint_theme.text,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        if(menu_setting_page(state.page)&&gi==SETTING_BLOOD_GORE){static const wchar_t *gl[]={L"Off",L"Low",L"Normal",L"Heavy",L"Brutal"};text(dc,font_small,gl[(state.blood_gore_level>=0&&state.blood_gore_level<=4)?state.blood_gore_level:2],control,focused?paint_theme.accent:paint_theme.text,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        if(menu_setting_page(state.page)&&gi==SETTING_NO_DOCTOR_STOPPAGE)toggle_switch(dc,control,state.no_doctor_stoppage,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_HIDE_GAME_HUD)toggle_switch(dc,control,state.hide_game_hud,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_FIGHT_SPEED){static const wchar_t *fs[]={L"0.50x",L"0.75x",L"1.0x",L"1.25x",L"1.50x"};text(dc,font_small,fs[(state.fight_speed>=0&&state.fight_speed<=4)?state.fight_speed:2],control,focused?paint_theme.accent:paint_theme.text,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        if(menu_setting_page(state.page)&&gi==SETTING_REF_STOPPAGE){static const wchar_t *rs[]={L"Normal",L"Yamasaki",L"Disabled"};text(dc,font_small,rs[(state.ref_stoppage_mode>=0&&state.ref_stoppage_mode<=2)?state.ref_stoppage_mode:0],control,focused?paint_theme.accent:paint_theme.text,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        if(menu_setting_page(state.page)&&gi==SETTING_FIGHT_RULESET){static const wchar_t *fr[]={L"Normal",L"Bare-Knuckle",L"Glass Cannon",L"Iron Chin",L"Rampage"};text(dc,font_small,fr[(state.fight_ruleset>=0&&state.fight_ruleset<=4)?state.fight_ruleset:0],control,focused?paint_theme.accent:paint_theme.text,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        if(menu_setting_page(state.page)&&gi==SETTING_AI_STYLE){static const wchar_t *ai[]={L"Normal",L"Stand & Bang",L"Brawler",L"Dagestani",L"Sub Hunter"};text(dc,font_small,ai[(state.ai_fight_style>=0&&state.ai_fight_style<=4)?state.ai_fight_style:0],control,focused?paint_theme.accent:paint_theme.text,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        if(menu_setting_page(state.page)&&gi==SETTING_BROADCAST_FOV){static const wchar_t *bf[]={L"Default",L"-8\x00B0",L"+10\x00B0",L"+20\x00B0",L"+30\x00B0"};text(dc,font_small,bf[(state.broadcast_fov>=0&&state.broadcast_fov<=4)?state.broadcast_fov:0],control,focused?paint_theme.accent:paint_theme.text,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        if(menu_setting_page(state.page)&&gi==SETTING_HIDE_REFEREE)toggle_switch(dc,control,state.hide_referee,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_AVATAR_ALWAYS)toggle_switch(dc,control,state.avatar_mode==2,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_DECISION_REPLAY)toggle_switch(dc,control,state.decision_replays,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_REPLACE_ONLINE)toggle_switch(dc,control,state.replace_online_tab,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_UNLOCK_DLC)toggle_switch(dc,control,state.unlock_dlc,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_AUDIO_FOCUS)toggle_switch(dc,control,state.mute_background,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_SCREENSHOT_UI)toggle_switch(dc,control,state.screenshot_include_ui,focused);
        if(menu_setting_page(state.page)&&(gi==SETTING_STARTUP_POPUPS||gi==SETTING_SKIP_SPLASHES||gi==SETTING_SUPPRESS_ONLINE_NOTICES))toggle_switch(dc,control,gi==SETTING_STARTUP_POPUPS?state.startup_popups:gi==SETTING_SKIP_SPLASHES?state.skip_splashes:state.suppress_online_notices,focused);
        if(menu_setting_page(state.page)&&gi==SETTING_AUTO_LAUNCH)toggle_switch(dc,control,menu_auto_launch(&state),focused);
        if(menu_setting_page(state.page)&&gi==SETTING_AUTO_ICONS)toggle_switch(dc,control,state.auto_icons,focused);
        if(menu_setting_page(state.page)&&(gi==SETTING_GUIDE||gi==SETTING_GAMEBAR)){
            if(gi==SETTING_GAMEBAR&&state.gamebar_shortcut<0)value_chip(dc,control,L"Unavailable",focused,0);
            else toggle_switch(dc,control,gi==SETTING_GUIDE?menu_guide_enabled(&state):state.gamebar_shortcut,focused);
        }
        if(menu_setting_page(state.page)&&gi==SETTING_ACCESS)value_chip(dc,control,state.first_player_only?L"Player 1 only":L"Either",focused,1);
        if(menu_setting_page(state.page)&&gi==SETTING_ICONS)value_chip(dc,control,menu_overlay_icons_label(state.playstation_icons),focused,1);
        if(menu_setting_page(state.page)&&gi==SETTING_SHORTCUT){ActionBinding chord={.pad=menu_shortcut(&state)};if(state.capturing)value_chip(dc,control,L"Recording...",focused,0);else binding_chip(dc,control,&chord,focused,ps,0,NULL);}
        if(menu_setting_page(state.page)&&gi==SETTING_FONT){wchar_t size[32];swprintf(size,32,L"%d px",16+state.font_index*2);value_chip(dc,control,size,focused,1);}
        if(menu_setting_page(state.page)&&gi==SETTING_WINDOW_SIZE){const wchar_t *sizes[]={L"Compact (6 rows)",L"Expanded (9 rows)",L"Tall (12 rows)"};value_chip(dc,control,sizes[state.window_size],focused,1);}
        if(menu_setting_page(state.page)&&gi==SETTING_BOX_STYLE){const wchar_t *styles[]={L"Rounded",L"Square",L"Outline",L"Pill",L"Octagon"};value_chip(dc,control,styles[state.box_style],focused,1);}
        if(menu_setting_page(state.page)&&gi==SETTING_UI_STYLE)value_chip(dc,control,menu_is_modern_ui(state.layout_style)?L"Modern":L"Classic",focused,1);
        if(menu_setting_page(state.page)&&gi==SETTING_MASTER_PRESET)value_chip(dc,control,master_preset_names[state.master_preset],focused,1);
        if(menu_setting_page(state.page)&&gi==SETTING_LAYOUT_STYLE){value_chip(dc,control,layout_style_names[state.layout_style],focused,1);}
        if(menu_setting_page(state.page)&&gi==SETTING_BACKDROP_STYLE)value_chip(dc,control,state.backdrop_style==BACKDROP_GLASS?L"Glass":L"Opaque",focused,1);
        if(menu_setting_page(state.page)&&gi==SETTING_SCRIM_MODE){static const wchar_t *m[]={L"Off",L"Full Screen",L"Top Half"};value_chip(dc,control,m[state.scrim_mode>=0&&state.scrim_mode<=2?state.scrim_mode:1],focused,1);}
        if(menu_setting_page(state.page)&&gi==SETTING_SCRIM_OPACITY){wchar_t op[16];swprintf(op,16,L"%d%%",state.scrim_opacity>=0&&state.scrim_opacity<=85?state.scrim_opacity:20);value_chip(dc,control,op,focused,1);}
        if(menu_setting_page(state.page)&&gi==SETTING_SCRIM_PRESET){static const wchar_t *p[]={L"Octagon Arena",L"Fight Night",L"Championship Gold",L"Carbon Mesh",L"Pure Black"};value_chip(dc,control,p[state.scrim_preset>=0&&state.scrim_preset<5?state.scrim_preset:0],focused,1);}
        if(menu_setting_page(state.page)&&gi==SETTING_SCALE){wchar_t scale[40];swprintf(scale,40,L"%d%%",menu_scale(&state));value_chip(dc,control,scale,focused,1);}
        if(state.page==PAGE_STARTUP&&((i==0&&startup_state==GAME_ICONS_XBOX)||(i==1&&startup_state==GAME_ICONS_PS)))value_chip(dc,control,L"Active",focused,0);
        if(state.page==PAGE_GAME_ICONS&&((i==0&&icon_state==GAME_ICONS_XBOX)||(i==1&&icon_state==GAME_ICONS_KEYBOARD)||(i==2&&icon_state==GAME_ICONS_PS)))value_chip(dc,control,L"Active",focused,0);
        int simple=(state.page==PAGE_PERFORMANCE&&i>=PERF_SAVE)||(state.page==PAGE_MAIN&&i!=MAIN_REBOOT&&!has_binding)||(menu_setting_page(state.page)&&(gi==SETTING_LAUNCHER||gi==SETTING_SCREENSHOTS||gi==SETTING_RESET||gi==SETTING_GAME_ICONS||gi==SETTING_STARTUP_PATCH||gi==SETTING_UPDATE||gi==SETTING_DIAGNOSTICS||gi==SETTING_KEYBINDS||gi==SETTING_THEME||gi==SETTING_BACK))||(state.page==PAGE_CHEATS&&i>=5&&i!=7&&i!=8&&i!=10&&i!=11)||state.page==PAGE_BACKUPS;
        if(simple&&!has_binding)arrow_mark(dc,control.right-21,(control.top+control.bottom)/2,1,focused?paint_theme.accent:RGB(112,132,155));
    }
    if(state.page==PAGE_WELCOME){
        RECT heading={38,83,r.right-38,110};
        text(dc,font_small,L"CURRENT SETTINGS",heading,paint_theme.accent,DT_LEFT|DT_SINGLELINE);
        const wchar_t *names[]={L"Skip intros",L"Suppress online notices",L"Guide button opens overlay",L"Launch " OVERLAY_GAME_NAME L" after PC restart"};
        const int enabled[]={state.skip_splashes,state.suppress_online_notices,menu_guide_enabled(&state),menu_auto_launch(&state)};
        for(int i=0;i<4;++i){
            int y=110+i*35;RECT box={36,y,r.right-36,y+31};
            row_surface(dc,box,bindings.box_style,bindings.box_style==3?30:8,paint_theme.surface,paint_theme.border);
            RECT label={53,y+3,r.right-112,y+28},value={r.right-105,y+3,r.right-53,y+28};
            text(dc,font_body,names[i],label,paint_theme.text,DT_LEFT|DT_SINGLELINE|DT_VCENTER);
            text(dc,font_small,enabled[i]?L"On":L"Off",value,enabled[i]?paint_theme.accent:paint_theme.muted,DT_RIGHT|DT_SINGLELINE|DT_VCENTER);
        }
        RECT section={38,260,r.right-38,287};
        text(dc,font_small,L"GAME & CHEAT COMPATIBILITY",section,paint_theme.accent,DT_LEFT|DT_SINGLELINE);
        RECT version_box={36,289,r.right-36,322};
        row_surface(dc,version_box,bindings.box_style,bindings.box_style==3?30:8,paint_theme.surface,paint_theme.border);
        RECT version_label={53,293,r.right-180,318},version_value={r.right-170,293,r.right-53,318};
        text(dc,font_body,L"Installed " OVERLAY_GAME_NAME,version_label,paint_theme.text,DT_LEFT|DT_SINGLELINE|DT_VCENTER);
        text(dc,font_small,installed_game_version.known?installed_game_version.label:L"Unknown",version_value,installed_game_version.older_than_01006?RGB(255,196,94):paint_theme.accent,DT_RIGHT|DT_SINGLELINE|DT_VCENTER);
        RECT advice_box={36,328,r.right-36,361},advice={51,331,r.right-51,358};
        row_surface(dc,advice_box,bindings.box_style,bindings.box_style==3?30:8,RGB(45,39,25),RGB(158,121,53));
#ifdef UFC4_OVERLAY
        const wchar_t *advice_text=L"UFC 4 v28.00: live cheats and fight reports available.";
#else
        const wchar_t *advice_text=installed_game_version.older_than_01006?L"Cheats may fail. Update UFC 6 to v01.006 or newer.":installed_game_version.known?L"Cheats target v01.006; older versions may not work.":L"Cheat support unknown. UFC 6 v01.006 is recommended.";
#endif
        text(dc,font_small,advice_text,advice,RGB(255,207,105),DT_LEFT|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
    }
#ifndef UFC4_OVERLAY
    if(state.page==PAGE_CHEATS&&first<=3){RECT heading={38,180-32*first,r.right-36,204-32*first};text(dc,font_small,L"Career cheats",heading,paint_theme.muted,DT_LEFT|DT_SINGLELINE);}
#endif
    if(state.page==PAGE_PERFORMANCE_RESTART||state.page==PAGE_PERFORMANCE_DISCARD){
        RECT explain={36,98,r.right-36,156};text(dc,font_small,state.page==PAGE_PERFORMANCE_RESTART?L"Save your game progress first. Settings are applied at startup.":L"Discarding keeps the settings currently saved in PORTHEON.",explain,paint_theme.muted,DT_LEFT|DT_WORDBREAK);}
    if(state.page==PAGE_STARTUP_CONFIRM){
        RECT scope={36,98,r.right-36,132},backup={36,133,r.right-36,171};
        text(dc,font_small,state.startup_patch_enable?L"No image matching or button presses are needed.":L"Restore the original title and offline-warning scripts.",scope,paint_theme.text,DT_LEFT|DT_WORDBREAK);
        text(dc,font_small,L"Original scripts are backed up and verified locally.",backup,paint_theme.muted,DT_LEFT|DT_WORDBREAK);
    }
    if(state.page==PAGE_GAME_ICONS_CONFIRM){
        RECT scope={36,98,r.right-36,126},backup={36,133,r.right-36,159};
        text(dc,font_small,state.game_icons_style==0?L"Use Xbox prompts throughout the game.":state.game_icons_style==1?L"Use the selected keyboard and mouse bindings.":L"Restore the original PlayStation game prompts.",scope,RGB(234,238,244),DT_CENTER|DT_SINGLELINE);
        text(dc,font_small,state.game_icons_style==2?L"Uses your verified local restore backup.":L"Original artwork is backed up before any changes.",backup,paint_theme.muted,DT_CENTER|DT_SINGLELINE);
    }
    if(state.page==PAGE_CAREER_ADD){
        wchar_t amount[32],balance[32],line[100];int kind=state.career_kind;
        format_number((kind==CAREER_GRADES||kind==CAREER_MOVES)?0:kind==CAREER_DAYS?7:kind==CAREER_FITNESS?100:menu_career_amount(&state,kind),amount);format_number((kind==CAREER_GRADES||kind==CAREER_MOVES)?0:kind==CAREER_DAYS?career_state.training_days:kind==CAREER_FITNESS?career_state.fitness/100:career_state.balance[kind],balance);
        swprintf(line,100,kind==CAREER_MOVES?L"Upgrade %ls to 5★":kind==CAREER_GRADES?L"Set every sparring challenge pack to Grade A":kind==CAREER_DAYS?L"Restore 7 days in this training week":kind==CAREER_FITNESS?L"Set this career fighter to 100%% fitness":kind==0?L"Add $%ls to this career":L"Add %ls skill points to this career",kind==CAREER_MOVES?move_group_label(state.move_group_index):amount);
        RECT label={36,94,r.right-36,128},current={36,133,r.right-36,159};text(dc,font_body,line,label,RGB(234,238,244),DT_CENTER|DT_SINGLELINE);
        swprintf(line,100,(kind==CAREER_DAYS?career_state.training_ready:kind==CAREER_FITNESS?career_state.fitness_ready:career_state.ready)?(kind==CAREER_FITNESS?L"Current fitness: %ls%%. Applies once; save normally.":kind==0?L"Current balance: $%ls":L"Current balance: %ls skill points"):L"Open the career hub to load your values.",balance);
        if(kind==CAREER_DAYS)swprintf(line,100,career_state.training_ready?L"Days remaining: %u. Week %u. Applies once.":L"Open an active training camp to refill days.",career_state.training_days,career_state.training_week);
        if(kind==CAREER_GRADES)swprintf(line,100,L"Includes unattempted packs. Save normally.");
        if(kind==CAREER_MOVES)swprintf(line,100,L"Unlearned slots stay untouched. Save normally.");
        text(dc,font_small,line,current,paint_theme.muted,DT_CENTER|DT_SINGLELINE);
    }else if(state.page==PAGE_SCREENSHOT){
        RECT label={36,94,r.right-36,117},name={36,121,r.right-36,161};
        text(dc,font_small,L"Saved file",label,paint_theme.muted,DT_CENTER|DT_SINGLELINE);
        text(dc,font_small,filename,name,RGB(234,238,244),DT_CENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    }else if(state.page==PAGE_RESET){
        RECT scope={36,97,r.right-36,123},keep={36,130,r.right-36,159};
        text(dc,font_small,L"Restores overlay preferences and launcher settings.",scope,RGB(234,238,244),DT_CENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        text(dc,font_small,L"Windows Game Bar preference and screenshots are kept.",keep,paint_theme.muted,DT_CENTER|DT_SINGLELINE);
    }
    if(menu_scroll_page(state.page)){
        COLORREF color=paint_theme.muted;HBRUSH fill=CreateSolidBrush(color);HPEN pen=CreatePen(PS_SOLID,1,color);
        HGDIOBJ old_brush=SelectObject(dc,fill),old_pen=SelectObject(dc,pen);
        int arrow_x=r.right-27,arrow_bottom=state.page==PAGE_LOBBY?r.bottom-124:252+extra;
        POINT above[]={{arrow_x-6,103},{arrow_x+6,103},{arrow_x,94}},below[]={{arrow_x-6,arrow_bottom},{arrow_x+6,arrow_bottom},{arrow_x,arrow_bottom+9}};
        if(first>0)Polygon(dc,above,3);
        if(first+menu_visible_rows(&state)<menu_rows(&state))Polygon(dc,below,3);
        SelectObject(dc,old_brush);SelectObject(dc,old_pen);DeleteObject(fill);DeleteObject(pen);
    }
    if(menu_power_page(&state)&&state.shutdown_countdown){
        wchar_t countdown[40];swprintf(countdown,40,L"%d seconds",state.shutdown_seconds);
        RECT number={36,187,r.right-36,239};text(dc,font_title,countdown,number,RGB(246,247,250),DT_CENTER|DT_SINGLELINE);
    }
    int y=state.page==PAGE_LOBBY?r.bottom-96:(state.page==PAGE_MAIN?314:state.page==PAGE_CHEATS?310:279)+extra;
    if(state.page==PAGE_LOBBY){
        if(lobby.connected){
            const wchar_t *labels[]={L"ONLINE",L"LOOKING",L"OPEN ROOMS"};int values[]={lobby.online,lobby.looking,lobby.open_rooms};
            for(int n=0;n<3;++n){int left=36+n*260;RECT box={left,y+39,left+248,y+71};
                rounded_box(dc,box,8,paint_theme.surface,paint_theme.border);
                RECT label={left+12,y+42,left+186,y+68},value={left+188,y+42,left+236,y+68};wchar_t number[20];swprintf(number,20,L"%d",values[n]);
                text(dc,font_small,labels[n],label,paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
                text(dc,font_main,number,value,values[n]?paint_theme.accent:paint_theme.text,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
            }
        }else{
            RECT line={36,y+42,r.right-36,y+68};text(dc,font_small,lobby.error[0]?lobby.error:L"Connecting to the lobby...",line,RGB(245,190,88),DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        }
        if(lobby.connected&&!lobby.room_count){RECT empty={54,234,r.right-54,280};text(dc,font_main,L"No open fight rooms right now.",empty,paint_theme.muted,DT_CENTER|DT_VCENTER|DT_SINGLELINE);}
    }
    if(conflict){
        wchar_t chord[100],fallback[150];shortcut_label(menu_shortcut(&state),ps,chord,100);
        swprintf(fallback,150,L"Fallback: %ls  |  F10",chord);
        RECT help={30,y,r.right-30,y+22},keys={30,y+22,r.right-30,y+44};
        text(dc,font_small,L"Press Guide again or click the game to restore input.",help,RGB(255,196,94),DT_CENTER|DT_SINGLELINE);
        text(dc,font_small,fallback,keys,RGB(255,196,94),DT_CENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    }else if(state.key_capturing){
        RECT prompt={36,279+extra,r.right-36,307+extra},cancel={36,308+extra,r.right-36,333+extra};
        text(dc,font_small,L"Press a key, with optional Ctrl / Alt / Shift, then release.",prompt,paint_theme.text,DT_CENTER|DT_SINGLELINE);
        text(dc,font_small,L"Esc cancels. F10 remains the recovery shortcut.",cancel,paint_theme.muted,DT_CENTER|DT_SINGLELINE);
    }else if(state.capturing) {
        RECT prompt={36,279+extra,r.right-36,307+extra};
        text(dc,font_small,state.capture_error?L"Use 2 to 4 buttons; hold briefly, then release.":L"Hold 2 to 4 buttons, then release to save.",prompt,RGB(220,231,245),DT_CENTER|DT_SINGLELINE);
        RECT cancel={36,308+extra,r.right-36,333+extra};
        text(dc,font_small,ps==OVERLAY_ICONS_PLAYSTATION?L"Circle alone cancels. F10 always closes the overlay.":L"B alone cancels. F10 always closes the overlay.",cancel,RGB(158,170,188),DT_CENTER|DT_SINGLELINE);
    } else {
        dpad_icon(dc,44,y,ps);
        RECT select={84,y+5,190,y+28};text(dc,font_small,L"Select",select,RGB(187,196,209),DT_LEFT);
        button_icon(dc,210,y,0,ps);
        int setting=menu_setting_id(state.page,selection);
        const wchar_t *confirm=state.page==PAGE_CHEATS?(selection==2?(ko_state==1?L"Cancel":L"Arm"):(selection<2||selection==7||selection==8||selection==11)?L"Change":selection>=3&&selection<5?L"Add...":L"Confirm"):menu_setting_page(state.page)?(setting==SETTING_SHORTCUT?L"Record":(setting==SETTING_REPLACE_ONLINE||setting==SETTING_INSTANT_REPLAY||setting==SETTING_NO_SLOWMO_ASSISTS||setting==SETTING_BLOOD_GORE||setting==SETTING_NO_DOCTOR_STOPPAGE||setting==SETTING_HIDE_GAME_HUD||setting==SETTING_FIGHT_SPEED||setting==SETTING_REF_STOPPAGE||setting==SETTING_FIGHT_RULESET||setting==SETTING_REMOVE_GLOVES||setting==SETTING_AI_STYLE||setting==SETTING_BROADCAST_FOV||setting==SETTING_HIDE_REFEREE||setting==SETTING_DECISION_REPLAY||setting==SETTING_AUDIO_FOCUS||setting==SETTING_SCREENSHOT_UI||setting==SETTING_ICONS||setting==SETTING_AUTO_LAUNCH||setting==SETTING_AUTO_ICONS||setting==SETTING_GUIDE||setting==SETTING_GAMEBAR||setting==SETTING_ACCESS||setting==SETTING_FONT||setting==SETTING_BOX_STYLE||setting==SETTING_WINDOW_SIZE||setting==SETTING_UI_STYLE||setting==SETTING_MASTER_PRESET||setting==SETTING_LAYOUT_STYLE||setting==SETTING_BACKDROP_STYLE||setting==SETTING_SCRIM_MODE||setting==SETTING_SCRIM_OPACITY||setting==SETTING_SCRIM_PRESET)?L"Change":setting==SETTING_SCALE?L"Reset":L"Confirm"):menu_power_page(&state)?(state.shutdown_countdown?L"Cancel":selection==1?L"Hold 3s":L"Confirm"):L"Confirm";
        RECT yes={250,y+5,367,y+28};text(dc,font_small,confirm,yes,RGB(187,196,209),DT_LEFT);
        button_icon(dc,386,y,1,ps);
        RECT back={426,y+5,530,y+28};text(dc,font_small,state.page==PAGE_MAIN?L"Resume":L"Back",back,RGB(187,196,209),DT_LEFT);
        if(state.page==PAGE_KEYBINDS||state.page==PAGE_BINDING||state.page==PAGE_THEME){RECT hint={30,314+extra,r.right-30,338+extra};
            text(dc,font_small,state.page==PAGE_THEME?L"ufc6-overlay-theme.cfg | Presets and #RRGGBB colors":L"Hold combos 0.8s. Exit and power actions ask first.",hint,paint_theme.muted,DT_CENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
        if(menu_setting_page(state.page)) {
            int selection=menu_setting_id(state.page,state.selection);
            wchar_t chord[100],line[130];shortcut_label(menu_shortcut(&state),ps,chord,100);
            swprintf(line,130,L"Open: %ls  |  F10",chord);
            if(selection==SETTING_DECISION_REPLAY)wcscpy(line,L"Enable before a new offline fight. Requires recorded clips.");
            if(selection==SETTING_REPLACE_ONLINE)wcscpy(line,L"Off keeps " OVERLAY_GAME_NAME L"'s Online tab. F10 > Parsectagon still works.");
            if(selection==SETTING_UNLOCK_DLC)wcscpy(line,L"Unlocks DLC fighters, vanity clothing, hats & accessories offline.");
            if(selection==SETTING_INSTANT_REPLAY)wcscpy(line,L"Appears in the game pause menu for new offline fights.");
            if(selection==SETTING_NO_SLOWMO_ASSISTS||selection==SETTING_ASSIST_TEST_PRESET||selection==SETTING_ASSIST_SPEED_PERCENT||selection==SETTING_ASSIST_DURATION_PERCENT)swprintf(line,130,L"%ls",assist_setting_description(selection));
            if(selection==SETTING_BLOOD_GORE)wcscpy(line,L"Adjust blood spray, cuts, bruising, cloth soak and canvas splatter live.");
            if(selection==SETTING_NO_DOCTOR_STOPPAGE)wcscpy(line,L"Disable doctor checks and cut stoppages during fights.");
            if(selection==SETTING_HIDE_GAME_HUD){wchar_t key[40];binding_hint(BIND_HIDE_HUD,key,40);swprintf(line,130,key[0]?L"Hide in-game health bars & clock during live fights (%ls toggles live).":L"Hide in-game health bars & clock during live fights.",key);}
            if(selection==SETTING_FIGHT_SPEED)wcscpy(line,L"Scale live fight simulation speed (0.50x Slow-Mo to 1.50x Turbo).");
            if(selection==SETTING_REF_STOPPAGE)wcscpy(line,L"Mario Yamasaki mode: late ref stoppages or disable stoppages completely.");
            if(selection==SETTING_FIGHT_RULESET)wcscpy(line,L"Bare-Knuckle enables glove removal for new fights; leaving it restores gloves. Other presets change combat values.");
            if(selection==SETTING_REMOVE_GLOVES)swprintf(line,130,L"%ls",remove_gloves_description(state.remove_gloves));
            if(selection==SETTING_AI_STYLE)wcscpy(line,L"CPU tendencies: Stand & Bang, Brawler, Dagestani wrestling or Sub Hunter.");
            if(selection==SETTING_BROADCAST_FOV)wcscpy(line,L"Adjust live fight camera FOV across all broadcast/gameplay angles.");
            if(selection==SETTING_HIDE_REFEREE)wcscpy(line,L"Turn the referee invisible during fights (great for FPV/Ref-Cam/Photo).");
            if(tuning_group(selection)>=0){wchar_t tuned[130];if(tuning_description(selection,L"",tuned,130)==tuned)wcscpy(line,tuned);}
            if(selection==SETTING_AVATAR_REPAIR)wcscpy(line,L"Restart, save Edit Appearance, then restore settings.");
            if(selection==SETTING_AVATAR_ALWAYS)wcscpy(line,L"Untested long-term. Extra GPU readback may lower FPS.");
            if(selection==SETTING_AUDIO_FOCUS)wcscpy(line,engine_profile==3||engine_profile==4?L"Mute only " OVERLAY_GAME_NAME L" through its Windows audio session.":L"Silence only " OVERLAY_GAME_NAME L" while minimized or in the background.");
            if(selection==SETTING_GAME_ICONS)wcscpy(line,L"Patch the game controller icons. Restart required.");
            if(selection==SETTING_ICONS)wcscpy(line,L"Choose a fixed icon style; automatic detection turns Off.");
            if(selection==SETTING_AUTO_ICONS)wcscpy(line,L"Off locks the manual style. Virtual Xbox pads may need this.");
            if(selection==SETTING_SCALE)wcscpy(line,L"Left/right: resize   |   Confirm: reset to 100%");
    if(selection==SETTING_AUTO_LAUNCH)wcscpy(line,L"Reopen " OVERLAY_GAME_NAME L" after PC restart and Windows sign-in.");
            if(selection==SETTING_GUIDE)wcscpy(line,L"Turn Game Bar shortcut Off if Guide navigation stalls.");
            if(selection==SETTING_GAMEBAR)wcscpy(line,L"Windows setting for this user. Win+G still opens Game Bar.");
            if(selection==SETTING_DIAGNOSTICS)wcscpy(line,L"Create a local ZIP with logs and component checks.");
            if(selection==SETTING_UPDATE)wcscpy(line,L"Opens the desktop updater. Mouse/keyboard required.");
            if(selection==SETTING_LAUNCHER)wcscpy(line,L"Opens desktop launcher settings. Mouse/keyboard required.");
            if(selection==SETTING_ACCESS)wcscpy(line,L"Player 1 only, or either controller. F10 always works.");
            if(selection==SETTING_SCREENSHOTS)wcscpy(line,L"Open the Windows screenshots folder on the desktop.");
            if(selection==SETTING_SCREENSHOT_UI)wcscpy(line,L"Optional: use normal screenshot controls to capture the overlay.");
            if(selection==SETTING_KEYBINDS)wcscpy(line,L"Configure action shortcuts for keyboard and controller.");
            if(selection==SETTING_THEME)wcscpy(line,L"Launcher config or a saved theme preset.");
            if(selection==SETTING_WINDOW_SIZE)wcscpy(line,L"Show more rows without increasing text size.");
            if(selection==SETTING_FONT)wcscpy(line,L"Change text size consistently across overlay pages.");
            if(selection==SETTING_BOX_STYLE)wcscpy(line,L"Rounded, square, outline, pill or octagonal menu rows.");
            if(selection==SETTING_UI_STYLE)wcscpy(line,L"Switch between Modern top-edge UIs and Classic layouts.");
            if(selection==SETTING_MASTER_PRESET)wcscpy(line,L"Choose a preset for the selected UI style.");
            if(selection==SETTING_LAYOUT_STYLE)wcscpy(line,L"Choose a layout from the selected UI style.");
            if(selection==SETTING_BACKDROP_STYLE)wcscpy(line,L"Choose a glass or opaque backdrop.");
            if(selection==SETTING_RESET)wcscpy(line,L"Restore overlay defaults. Windows Game Bar is kept.");
            RECT shortcut={30,314+extra,r.right-30,338+extra};text(dc,font_small,line,shortcut,RGB(158,170,188),DT_CENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        }
    }
    if(state.page==PAGE_CHEATS&&!conflict){
        wchar_t balances[120],money[32],points[32];format_number(career_state.balance[0],money);format_number(career_state.balance[1],points);
        swprintf(balances,120,career_state.ready?L"Money: $%ls  |  Skill points: %ls":L"Open a career screen to load money and skill points.",money,points);
        const wchar_t *help=selection>=3&&selection<5?balances:selection<2&&cheat_states[selection]==LIVE_LAUNCHER?L"Disable in PORTHEON, then restart once to use live control.":selection<2&&(cheat_states[selection]==LIVE_UNSUPPORTED||cheat_states[selection]==LIVE_ERROR)?L"This game version could not be verified for live cheats.":L"Player 1 follows the controller, even when fighters move.";
        if(!message[0])lstrcpynW(message,selection==2?L"Arm for 25 seconds. Land a head strike; confirm again to cancel.":selection==5?L"Set career fitness to 100% once. Save normally afterward.":selection==6?L"Restore 7 training days once, without advancing the week.":selection==7?L"Saved choice. Activates when a valid career loads.":selection==8?L"Multiplies sparring challenge evolution-point rewards.":selection==9?L"Upgrade completed sparring records to A for simulation.":selection==10?L"Left/right: move category. Confirm: upgrade learned moves to 5★.":selection==11?L"Multiplies move XP earned from sparring and fights.":selection==12?L"Back up your saved progress before using career cheats.":help,120);
    }
    if(state.page==PAGE_BACKUPS&&!conflict){
        RECT info={38,226,r.right-38,274};
        text(dc,font_small,backup_message,info,backup_state==BACKUP_ERROR?RGB(244,157,160):paint_theme.muted,DT_CENTER|DT_WORDBREAK);
        RECT hint={20,314+extra,r.right-20,338+extra};text(dc,font_small,L"Unsaved progress is not included.",hint,RGB(158,170,188),DT_CENTER|DT_SINGLELINE);
        if(!message[0])wcscpy(message,L"Documents / UFC 6 Parsectagon Overlay / SaveBackups");
    }
    if(state.page==PAGE_GAME_ICONS&&!conflict){
        const wchar_t *label=icon_state==GAME_ICONS_PS?L"Currently installed: PlayStation":icon_state==GAME_ICONS_XBOX?L"Currently installed: Xbox":icon_state==GAME_ICONS_KEYBOARD?L"Currently installed: Keyboard & mouse":icon_state==GAME_ICONS_MIXED?L"Mixed icons: choose a theme to repair":icon_state==GAME_ICONS_CHECKING?L"Checking installed game icons...":L"Game icons unavailable; see the message below.";
        RECT hint={20,314+extra,r.right-20,338+extra};text(dc,font_small,label,hint,paint_theme.muted,DT_CENTER|DT_SINGLELINE);
    }
    if(state.page==PAGE_PERFORMANCE){
        static const wchar_t *hints[]={L"Turns off both crowd rendering and crowd animation.",L"Controls sparks, sweat spray, smoke and other emitters.",L"Controls the game's depth-of-field blur.",L"On lets the game vary resolution and restores launcher scale.",L"Fixed scale turns dynamic resolution Off. GPU limits still apply.",L"Preserves unrelated launcher settings and game files.",L"Save progress first. The next screen asks before restarting.",L"Unsaved edits ask before being discarded."};
        RECT hint={20,314+extra,r.right-20,338+extra};text(dc,font_small,hints[selection],hint,paint_theme.muted,DT_CENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        wcscpy(message,!state.performance_available?L"PORTHEON launcher/settings not found.":state.performance_feedback==3?L"Settings changed in PORTHEON. Reopen this page to reload.":state.performance_feedback==2?L"Could not save. Check folder access and retry.":state.performance_feedback==4?L"Saved. Restart the game through PORTHEON to apply.":state.performance_dirty?L"Unsaved changes. Current gameplay is unchanged.":state.performance_feedback==1?L"Saved for next launch. Restart the game to apply.":L"Changes take effect after the game restarts.");}
    if(state.page==PAGE_LOBBY_ACCOUNT){
        RECT badge={r.right-206,22,r.right-36,49};
        text(dc,font_small,lobby.account_status==2?L"CONNECTED":lobby.account_status==1?L"AWAITING APPROVAL":lobby.account_status<0?L"LINK ERROR":L"NOT LINKED",badge,
             lobby.account_status==2?RGB(112,208,154):lobby.account_status<0?RGB(245,157,160):paint_theme.muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
        RECT box={36,326,r.right-36,416};rounded_box(dc,box,10,paint_theme.surface,paint_theme.border);
        wchar_t line[200];
        if(lobby.account_status==2)swprintf(line,200,L"Linked: %ls  ·  %ls",lobby.account_name[0]?lobby.account_name:L"Fighter",lobby.account_rank[0]?lobby.account_rank:L"Unranked");
        else if(lobby.account_status==1)swprintf(line,200,L"Waiting for browser approval  ·  Code %ls",lobby.account_code[0]?lobby.account_code:L"...");
        else if(lobby.account_status<0)swprintf(line,200,L"Link failed: %ls",lobby.account_error[0]?lobby.account_error:L"Check your browser and server URL.");
        else wcscpy(line,L"This PC is not linked to a Parsectagon fighter.");
        RECT state_label={50,330,r.right-50,356};
        text(dc,font_small,lobby.account_status==2?L"LINKED FIGHTER":lobby.account_status==1?L"COMPLETE APPROVAL IN YOUR BROWSER":lobby.account_status<0?L"ACCOUNT LINK ERROR":L"ACCOUNT STATUS",state_label,paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        RECT state_row={50,354,r.right-50,385};
        text(dc,font_main,line,state_row,lobby.account_status<0?RGB(245,157,160):lobby.account_status==2?RGB(112,208,154):paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        RECT help={50,387,r.right-50,414};
        text(dc,font_small,lobby.account_status==1?L"Switch to the browser window to approve this code.":L"Upload-only key. Password stays in your browser.",help,paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    }
    RECT note = {20, state.page==PAGE_LOBBY?r.bottom-27:345+extra, r.right - 20, state.page==PAGE_LOBBY?r.bottom-3:369+extra};
    wchar_t lobby_source[300];swprintf(lobby_source,300,L"Server: %ls  ·  [Menu] LobbyServerURL",lobby.url[0]?lobby.url:L"https://parsectagon.cc");
    text(dc,font_small,state.page==PAGE_LOBBY?(message[0]?message:lobby_source):state.page==PAGE_PERFORMANCE_RESTART?L"Unsaved game progress may be lost.":state.page==PAGE_PERFORMANCE_DISCARD?L"Keep editing preserves your pending choices.":conflict?L"In Settings, turn Windows Game Bar shortcut Off.":menu_power_page(&state)?(state.shutdown_countdown?L"Back or F10 cancels. Switching apps also cancels.":L"Unsaved game progress may be lost."):message[0]?message:state.page==PAGE_STARTUP?startup_reason:state.page==PAGE_GAME_ICONS?icon_reason:save_failed?L"Settings could not be saved.":state.page==PAGE_RESTART?L"Unsaved progress may be lost.":state.page==PAGE_CHEATS&&selection>=3&&selection<5?(career_state.status==CAREER_PENDING?L"Pending: resume and reopen a career screen.":career_state.status==CAREER_ADDED?L"Added once. The game saves changes normally.":L"Left/right: amount. Confirm: review addition."):(state.photo_active||state.page==PAGE_PHOTO||state.page==PAGE_PHOTO_CONTROLS)?L"Esc exits Photo Mode. F10 opens the tools.":L"The game keeps running while this menu is open.",note,
         RGB(137,148,164), DT_CENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}
