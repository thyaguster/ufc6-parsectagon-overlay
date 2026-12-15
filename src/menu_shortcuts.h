/* Part of quit_menu.c, which includes this file once and owns the shared state.
   Quick keys, controller bindings and Photo Mode controls. */
static void status_with_key(const wchar_t *message,int id){
    wchar_t key[40],line[120];binding_hint(id,key,40);
    swprintf(line,120,key[0]?L"%ls (%ls).":L"%ls.",message,key);status(line);
}
/* Shortcuts that change one option without opening the menu. */
static int run_quick_binding(int id){
    int changed=0,value=0;
    if(id==BIND_FIGHT_SPEED){
        static const wchar_t *names[]={L"Fight speed: 0.50x Slow-Mo",L"Fight speed: 0.75x Tactical",L"Fight speed: 1.0x Normal",L"Fight speed: 1.25x Fast",L"Fight speed: 1.50x Turbo"};
        if(!live_cheats_fight_ready())return 1;
        EnterCriticalSection(&lock);if(!menu.visible&&!menu.photo_active){value=menu.fight_speed=(menu.fight_speed+1)%5;changed=1;}LeaveCriticalSection(&lock);
        if(changed){photo_mode_set_fight_speed(value,1);save_settings();status_with_key(names[value],id);}
        return 1;
    }
    if(id==BIND_CAMERA){
        static const wchar_t *names[]={L"Camera: Off",L"Camera: Fighter 1 FPV",L"Camera: Fighter 2 FPV",L"Camera: Ref-Cam",L"Camera: Ringside"};
        if(!live_cheats_fight_ready())return 1;
        EnterCriticalSection(&lock);if(!menu.visible&&!menu.photo_active){value=menu.fpv_mode=(menu.fpv_mode+1)%5;changed=1;}LeaveCriticalSection(&lock);
        if(changed){photo_mode_fpv_set(value);status_with_key(names[value],id);}
        return 1;
    }
    if(id==BIND_HIDE_HUD){
        EnterCriticalSection(&lock);if(!menu.photo_active){value=menu.hide_game_hud=!menu.hide_game_hud;changed=1;}LeaveCriticalSection(&lock);
        if(changed){
            photo_mode_set_live_hide_hud(value,live_cheats_fight_ready());save_settings();
            if(!value){wchar_t key[40],line[120];binding_hint(id,key,40);swprintf(line,120,key[0]?L"Game HUD restored (%ls to hide).":L"Game HUD restored.",key);status(line);}
        }
        return 1;
    }
    if(id==BIND_HUD_STYLE){
        EnterCriticalSection(&lock);
        if(photo_help_visible()){menu.photo_hud_style=(menu.photo_hud_style+1)%5;changed=1;}
        else if(!menu.visible&&photo_mode_fpv_active()){menu.fpv_hud_style=(menu.fpv_hud_style+1)%4;menu.fpv_hud_ghost=0;changed=1;}
        LeaveCriticalSection(&lock);
        if(changed)save_settings();
        return 1;
    }
    if(id==BIND_HUD_GLASS){
        EnterCriticalSection(&lock);
        if(photo_help_visible()||fpv_hud_visible()){int opacity=menu_hud_opacity(&menu)+10;menu.hud_opacity=opacity>85?25:opacity;changed=1;}
        LeaveCriticalSection(&lock);
        if(changed)save_settings();
        return 1;
    }
    if(id==BIND_FPV_FEEL||id==BIND_FPV_HEAD||id==BIND_FPV_SWITCH){
        EnterCriticalSection(&lock);int ready=!menu.visible&&!menu.photo_active;LeaveCriticalSection(&lock);
        if(!ready||!photo_mode_fpv_active())return 1;
        if(id==BIND_FPV_FEEL){
            static const wchar_t *names[]={L"FPV head feel: Gimbal",L"FPV head feel: Natural",L"FPV head feel: Helmet Cam"};
            value=(photo_mode_fpv_get_feel()+1)%3;photo_mode_fpv_set_feel(value);
            EnterCriticalSection(&lock);menu.fpv_head_feel=value;LeaveCriticalSection(&lock);
            status_with_key(names[value],id);
        }else if(id==BIND_FPV_HEAD){
            int automatic=0;photo_mode_fpv_get_extras(&value,&automatic);value=!value;photo_mode_fpv_set_extras(value,automatic);
            EnterCriticalSection(&lock);menu.fpv_hide_head=value;LeaveCriticalSection(&lock);
            status_with_key(value?L"FPV head: Hidden":L"FPV head: Visible",id);
        }else if((value=photo_mode_fpv_switch_fighter())!=0){
            EnterCriticalSection(&lock);if(menu.fpv_mode==1||menu.fpv_mode==2)menu.fpv_mode=value;LeaveCriticalSection(&lock);
            status_with_key(value==2?L"Camera: Fighter 2 FPV":L"Camera: Fighter 1 FPV",id);
        }
        return 1;
    }
    return id==BIND_PHOTO_PAGE; /* Consumed by the photo input poll. */
}
static void run_binding(int id){
    if(id<0||id>=BIND_COUNT||(!test_mode&&!foreground())||input_redirected()||launcher_setup_active)return;
    EnterCriticalSection(&lock);int blocked=menu.capturing||menu.draining||menu.shutdown_holding||menu.shutdown_countdown;LeaveCriticalSection(&lock);if(blocked)return;
    if(id==BIND_OPEN){toggle_menu();return;}
    if(id==BIND_SCREENSHOT){request_screenshot();return;}
    if(id==BIND_PHOTO){start_photo();return;}
    if(run_quick_binding(id))return;
    if(photo_mode_blocks_input())photo_mode_command(PHOTO_STOP);
    EnterCriticalSection(&lock);
    if(!menu.visible){menu_show(&menu);reset_menu_owner();neutralize();}
    if(id==BIND_CHEATS&&menu_is_top_edge_layout(&menu)){menu.page=PAGE_MAIN;menu.topbar_tab=TOPBAR_CHEATS;menu.cheats_subtab=0;}
    else if(id==BIND_SETTINGS&&menu_is_top_edge_layout(&menu)){menu.page=PAGE_MAIN;menu.topbar_tab=TOPBAR_SETTINGS;menu.settings_subtab=0;}
    else menu.page=id==BIND_SEARCH?PAGE_FAVORITE_SEARCH:id==BIND_CHEATS?(menu.layout_style!=LAYOUT_CLASSIC?PAGE_FIGHTER_STATS:PAGE_CHEATS):id==BIND_SETTINGS?(menu.settings_legacy?PAGE_SETTINGS:PAGE_SETTINGS_HOME):id==BIND_BACKUP?PAGE_BACKUPS:id==BIND_RESTART?PAGE_RESTART:id==BIND_QUIT?PAGE_QUIT:id==BIND_REBOOT?PAGE_REBOOT:PAGE_SHUTDOWN;
    if(id==BIND_CHEATS&&menu.page==PAGE_FIGHTER_STATS)menu.stat_category=0;
    if(id==BIND_SEARCH){menu.fav_search_mode=1;menu.fav_search_category=FAV_CAT_ALL;menu.fav_search_query[0]=0;}
    menu.selection=0;menu.armed=0;menu_cancel_shutdown(&menu);action(MENU_OPEN);
    if(id==BIND_BACKUP)action(MENU_BACKUP_CREATE);
    LeaveCriticalSection(&lock);
}
static void poll_action_bindings(uint64_t now,int active,int controller_active){
    unsigned char keys[256]={0};
    unsigned char key_pressed[256]={0};
#ifdef QUIT_MENU_TEST
    if(test_mode)memcpy(keys,test_keys,sizeof(keys));else
#endif
    {
        for(int k=0;k<256;++k){int needed=menu.auto_icons||menu.key_capturing||k==VK_CONTROL||k==VK_MENU||k==VK_SHIFT;
            for(int id=0;id<BIND_COUNT&&!needed;++id)needed=(preferences.actions[id].key&255)==(unsigned)k;
            if(needed){SHORT state=GetAsyncKeyState(k);keys[k]=(state&0x8000)!=0;key_pressed[k]=(state&1)!=0;}
        }
    }
    static unsigned char icon_keys[256];
    int keyboard_icon_input=0;
    for(int k=8;k<256;++k)if(keys[k]&&!icon_keys[k]&&k!=VK_SHIFT&&k!=VK_CONTROL&&k!=VK_MENU&&!(k>=VK_LSHIFT&&k<=VK_RMENU))keyboard_icon_input=1;
    memcpy(icon_keys,keys,sizeof(icon_keys));
    if(active&&menu.auto_icons&&keyboard_icon_input)menu.detected_icons=OVERLAY_ICONS_KEYBOARD;
    if(menu.key_capturing){
        if(!active){key_capture_ready=0;captured_key=0;return;}
        int held=0;for(int k=8;k<256;++k)if(keys[k]&&k!=VK_SHIFT&&k!=VK_CONTROL&&k!=VK_MENU&&!(k>=VK_LSHIFT&&k<=VK_RMENU))held=1;
        if(!key_capture_ready){if(!held)key_capture_ready=1;return;}
        if(keys[VK_ESCAPE]){menu.capturing=menu.key_capturing=0;menu.armed=0;captured_key=0;return;}
        if(!captured_key&&held)for(int k=8;k<256;++k)if(keys[k]&&k!=VK_SHIFT&&k!=VK_CONTROL&&k!=VK_MENU&&!(k>=VK_LSHIFT&&k<=VK_RMENU)){
            captured_key=(uint32_t)k|(keys[VK_CONTROL]?KEY_CTRL:0)|(keys[VK_MENU]?KEY_ALT:0)|(keys[VK_SHIFT]?KEY_SHIFT:0);break;}
        if(captured_key&&!keys[captured_key&255]){uint32_t value=captured_key;captured_key=0;menu.capturing=menu.key_capturing=0;menu.armed=0;save_binding(menu.binding_action,1,value);}
        return;
    }
    int enabled=active&&!menu.capturing&&!menu.draining&&!launcher_setup_active&&!menu.shutdown_holding&&!menu.shutdown_countdown;
    for(int id=0;id<BIND_COUNT;++id){
        int fired=id==BIND_PHOTO?binding_poll_photo_key(&key_bindings[id],preferences.actions[id].key,keys,key_pressed[preferences.actions[id].key&255],enabled,photo_mode_blocks_input()):binding_poll_key(&key_bindings[id],preferences.actions[id].key,keys,enabled);
        if(id)for(int slot=0;slot<20;++slot){uint32_t buttons=0;int allowed=0;
            if(slot<16){buttons=devices[slot].used?devices[slot].buttons:0;allowed=devices[slot].used&&native_allowed(&devices[slot]);}
            else{int pad=slot-16;buttons=raw_connected[pad]?xinput_menu_buttons(raw_states[pad].Gamepad.wButtons):0;allowed=raw_connected[pad]&&raw_allowed(pad);}
            if(binding_poll_pad(&pad_bindings[id][slot],preferences.actions[id].pad,buttons,now,enabled&&controller_active&&allowed))fired=1;
        }
        if(fired&&id==BIND_PHOTO){
            /* Stop before the next game frame is composed. A queued toggle can be
               handled after the native replay UI has already reclaimed focus. */
            if(photo_mode_blocks_input()){
                log_line("Photo Mode shortcut exit requested.");
                photo_mode_command(PHOTO_STOP);
            }else if(!photo_mode_stop_pending()&&!photo_shortcut_entry_queued){
                photo_shortcut_entry_queued=1;
                log_line("Photo Mode shortcut entry requested.");
                if(!PostThreadMessageW(ui_thread,WM_BINDING_ACTION,id,0))photo_shortcut_entry_queued=0;
            }
        }else if(fired&&id==BIND_PHOTO_PAGE)photo_page_request=menu.photo_active&&!menu.visible;
        else if(fired&&(binding_scope(id)&(menu.photo_active?BIND_IN_PHOTO:BIND_IN_FIGHT)))PostThreadMessageW(ui_thread,WM_BINDING_ACTION,id,0);
    }
}
/* Photo controls are polled from one controller only; never combine pads. */
static int photo_pad=-1,photo_armed,photo_last_state;
static uint32_t photo_previous;
static unsigned photo_previous_keys;
static float photo_axis(float value){float a=fabsf(value);return a<.18f?0:(value<0?-1:1)*fminf(1,(a-.18f)/.82f);}
static void start_photo(void){
    if(photo_mode_stop_pending())return;
    if(photo_mode_blocks_input()){photo_mode_command(PHOTO_STOP);return;}
    EnterCriticalSection(&lock);
    photo_pad=raw_owner>=0?16+raw_owner:menu_device>=0&&devices[menu_device].used?menu_device:-1;
    if(photo_pad<0){for(int i=0;i<4;++i)if(raw_connected[i]&&raw_allowed(i)){photo_pad=16+i;break;}}
    if(photo_pad<0){for(int i=0;i<16;++i)if(devices[i].used&&native_allowed(&devices[i])){photo_pad=i;break;}}
    ReplaySnapshot playback;replay_snapshot(&playback);
    int ready=!test_mode&&(playback.available||live_cheats_fight_ready());
    int result=photo_mode_start(ready);
    if(result>0){
        neutralize();if(menu.visible)action(menu_close(&menu,MENU_RESUME));
        photo_armed=0;photo_previous=0;photo_previous_keys=0;menu.photo_panel_page=0;
        status(L"Starting Photo Mode. Esc exits; F10 opens controls.");
    }else {
        status(result==PHOTO_START_BUILD?L"Photo Mode is unavailable on this engine build.":result==PHOTO_START_HOOKS?L"Photo Mode hooks could not load. Restart the game and retry.":L"Photo Mode needs a running fight or practice session.");
        log_line(result==PHOTO_START_HOOKS?"Photo Mode start rejected: native hook installation failed.":result==PHOTO_START_BUILD?"Photo Mode start rejected: unsupported engine.":"Photo Mode start rejected: no fresh fighter-presence observation.");
    }
    LeaveCriticalSection(&lock);
}
static void photo_freeze_action(void){
    ReplaySnapshot replay;replay_snapshot(&replay);
    if(replay.available)replay_toggle_pause();else photo_mode_command(PHOTO_FREEZE);
}
static int photo_key(int key){
    /* User shortcuts take priority over built-in photo controls. */
    for(int i=0;i<BIND_COUNT;++i)if((binding_scope(i)&BIND_IN_PHOTO)&&preferences.actions[i].key&&(preferences.actions[i].key&255)==(unsigned)key)return 0;
    return !!(GetAsyncKeyState(key)&0x8000);
}
static void poll_photo(int active){
#ifdef QUIT_MENU_TEST
    if(test_photo_help_override){if(photo_page_request){uint32_t pad=0;photo_page_request=0;photo_panel_controls(&menu,&pad,PHOTO_PANEL_PAGE_KEY);}return;}
#endif
    PhotoSnapshot snap;photo_mode_snapshot(&snap);
    replay_offer_decisions(menu.decision_replays);
    static unsigned decision_events;unsigned events=replay_decision_events();if(events!=decision_events){decision_events=events;log_line("Decision replay fallback applied using validated native clips.");}
    menu.photo_active=photo_mode_blocks_input();replay_poll(active,menu.photo_active);
    ReplaySnapshot replay;replay_snapshot(&replay);menu.replay_ready=replay.available;menu.replay_paused=replay.paused;menu.replay_position_ms=replay.position_ms;menu.replay_duration_ms=replay.duration_ms;menu.replay_extended=replay.extended;menu.replay_range_failed=replay.range_failed;menu.replay_coverage_known=replay.coverage_known;menu.replay_coverage_ms=replay.coverage_ms;menu.replay_coverage_pending=replay.coverage_pending;
    if(!test_mode&&!menu.photo_active&&(menu.fpv_auto_trigger||photo_mode_fpv_get()))photo_mode_fpv_tick_auto(live_cheats_fight_ready(),replay.available,fight_report_match_state());
    if(menu.photo_panel_page==3&&replay.available&&!replay.coverage_known)replay_request_coverage();
    menu.photo_frozen=replay.available?replay.paused:snap.frozen;menu.photo_fov=snap.fov;menu.photo_hud=snap.hud_hidden;menu.photo_cage=snap.cage_visible;
    if(snap.state!=photo_last_state){
        char cage_log[180];snprintf(cage_log,sizeof(cage_log),"Photo Mode state=%d cage_hooks=%d panels=%d visible=%d writes=%d restored=%d",snap.state,snap.cage_available,snap.cage_count,snap.cage_visible,snap.cage_writes,snap.cage_restores);log_line(cage_log);
        log_timeline(snap.state==2?"photo_entered":snap.state==3?"photo_restored":"photo_state_other");
        if(snap.state==2)status(L"Photo Mode On. F10: tools. Esc: exit.");
        else if(photo_last_state==2&&snap.state==3)status(L"Photo Mode Off. Gameplay restored.");
        else if(snap.state<0)status(L"Photo Mode could not take camera control.");
        photo_last_state=snap.state;
    }
    PhotoInput in={0};in.speed=menu_photo_speed_mult(&menu);uint32_t buttons=0;int connected=1;
    if(menu.photo_active&&photo_pad>=16){int slot=photo_pad-16;connected=raw_connected[slot]&&raw_allowed(slot);
        if(connected){XINPUT_GAMEPAD *p=&raw_states[slot].Gamepad;buttons=xinput_menu_buttons(p->wButtons);
            in.right=photo_axis(p->sThumbLX/32767.f);in.forward=photo_axis(p->sThumbLY/32767.f);
            in.yaw=-photo_axis(p->sThumbRX/32767.f);in.pitch=photo_axis(p->sThumbRY/32767.f);
            in.zoom=photo_axis(p->bLeftTrigger/255.f)-photo_axis(p->bRightTrigger/255.f);}}
    else if(menu.photo_active&&photo_pad>=0){InputDevice *p=&devices[photo_pad];connected=p->used&&native_allowed(p);
        if(connected){buttons=p->buttons;in.right=photo_axis((p->axes[0]-128)/127.f);in.forward=-photo_axis((p->axes[1]-128)/127.f);
            in.yaw=-photo_axis((p->axes[2]-128)/127.f);in.pitch=-photo_axis((p->axes[3]-128)/127.f);
            in.zoom=photo_axis(p->axes[4]/255.f)-photo_axis(p->axes[5]/255.f);}}
    if(menu.photo_active&&!connected)photo_mode_command(PHOTO_STOP);
    unsigned keys=0;
    if(active&&menu.photo_active&&!menu.visible&&!menu.draining){
        if(!buttons)photo_armed=1;
        in.up=(!!(buttons&PAD_RB))-(!!(buttons&PAD_LB));
        in.right+=photo_key('L')-photo_key('J');in.forward+=photo_key('I')-photo_key('K');in.up+=photo_key('U')-photo_key('O');
        in.yaw+=photo_key(VK_LEFT)-photo_key(VK_RIGHT);in.pitch+=photo_key(VK_UP)-photo_key(VK_DOWN);
        in.zoom+=photo_key(VK_NEXT)-photo_key(VK_PRIOR);in.fast=photo_key(VK_SHIFT);
        keys=(photo_key('P')?1u:0)|(photo_key(VK_HOME)?2u:0)|(photo_key(VK_ESCAPE)?4u:0)|(photo_key('H')?8u:0)|(photo_key(VK_TAB)?16u:0)|(photo_key('C')?32u:0)|(photo_key('W')?PHOTO_PANEL_UP_KEY:0)|(photo_key('S')?PHOTO_PANEL_DOWN_KEY:0)|(photo_key('A')?PHOTO_PANEL_LEFT_KEY:0)|(photo_key('D')?PHOTO_PANEL_RIGHT_KEY:0);
        unsigned pressed=(keys&~photo_previous_keys)|(photo_page_request?PHOTO_PANEL_PAGE_KEY:0);photo_page_request=0;uint32_t pad=photo_armed?buttons&~photo_previous:0;
        for(int id=0;id<BIND_COUNT;++id)if((binding_scope(id)&BIND_IN_PHOTO)&&preferences.actions[id].pad&&(buttons&preferences.actions[id].pad)==preferences.actions[id].pad){pad=0;memset(&in,0,sizeof(in));break;}
        if((pressed&16)||((pad&PAD_DOWN)&&!photo_panel_editing(&menu))){menu.photo_help_hidden=!menu.photo_help_hidden;pad&=~PAD_DOWN;}
        if(photo_panel_editing(&menu)&&menu.photo_panel_page==3)in.up=photo_key('U')-photo_key('O');
        int panel_action=photo_panel_controls(&menu,&pad,pressed);
        if(panel_action==PHOTO_PANEL_EFFECTS_CHANGED)action(MENU_PHOTO_EFFECTS_CHANGED);
        else if(panel_action==PHOTO_PANEL_REPLAY_STEP_CHANGED)save_settings();
        else if(panel_action==PHOTO_PANEL_REPLAY_SPEED)replay_set_speed(menu.replay_speed_index);
        else if(panel_action==PHOTO_PANEL_REPLAY_RANGE)replay_toggle_range();
        else if(panel_action==PHOTO_PANEL_REPLAY_TOGGLE)replay_toggle_pause();
        else if(panel_action==PHOTO_PANEL_REPLAY_BACK)replay_step_ms(-1,menu_replay_step_ms(&menu));
        else if(panel_action==PHOTO_PANEL_REPLAY_FORWARD)replay_step_ms(1,menu_replay_step_ms(&menu));
        else if(panel_action==PHOTO_PANEL_PRESET_SAVE){
            if(snap.state!=2||snap.fov<20)status(L"Camera is busy. Try saving the preset again.");
            else {int slot=menu.photo_preset_slot;PhotoPreset saved;photo_preset_capture(&saved,&menu.effects,snap.fov,snap.hud_hidden,snap.cage_visible);
                if(photo_preset_save(&saved,slot,settings_path)){menu.photo_presets[slot]=saved;status(L"Photo preset saved.");}
                else status(L"Could not save the photo preset.");}
        }
        else if(panel_action==PHOTO_PANEL_PRESET_LOAD){
            int fov,hud,cage,slot=menu.photo_preset_slot;
            if(snap.state!=2)status(L"Enter Photo Mode before applying a preset.");
            else if(!photo_preset_apply(&menu.photo_presets[slot],&menu.effects,&fov,&hud,&cage))status(L"This preset slot is empty.");
            else {photo_mode_set_fov(fov);if(hud!=snap.hud_hidden)photo_mode_command(PHOTO_HUD);if(cage!=snap.cage_visible)photo_mode_command(PHOTO_CAGE);save_settings();status(L"Photo preset applied.");}
        }
#ifdef UFC4_OVERLAY
        {
            static ULONGLONG scrub_hold_start, scrub_next_tick;
            int hold_l = !!(buttons & PAD_LEFT) || !!(keys & PHOTO_PANEL_LEFT_KEY);
            int hold_r = !!(buttons & PAD_RIGHT) || !!(keys & PHOTO_PANEL_RIGHT_KEY);
            if (menu.photo_panel_page == 3 && menu.replay_ready && menu.photo_replay_row == 1 && (hold_l ^ hold_r)) {
                ULONGLONG now_t = GetTickCount64();
                if (!scrub_hold_start) { scrub_hold_start = now_t; scrub_next_tick = now_t + 250; }
                else if (now_t >= scrub_next_tick) {
                    replay_step_ms(hold_l ? -1 : 1, menu_replay_step_ms(&menu));
                    scrub_next_tick = now_t + 50;
                }
            } else {
                scrub_hold_start = 0;
                scrub_next_tick = 0;
            }
        }
#endif
        int editing=photo_panel_editing(&menu);
#ifdef UFC4_OVERLAY
        extern void ufc4_replay_enter(void);
        if(((pressed&1)||(pad&PAD_A))&&menu.photo_panel_page==3&&!menu.replay_ready){ufc4_replay_enter();pad&=~PAD_A;}
        else
#endif
        if(((pressed&1)||(!editing&&(pad&PAD_A)))&&!(menu.photo_panel_page==3&&!menu.replay_ready))photo_freeze_action();
        if((pressed&2)||(pad&0x1000))photo_mode_command(PHOTO_RESET);
        if((pressed&4)||(pad&PAD_B))photo_mode_command(PHOTO_STOP);
        if((pressed&8)||(!editing&&(pad&PAD_UP)))photo_mode_command(PHOTO_HUD);
        if((pressed&32)||(!editing&&(pad&PAD_RIGHT))){photo_mode_command(PHOTO_CAGE);if(snap.frozen)status(L"Cage setting changed. Unfreeze briefly to update the fence.");}
        if(pad&0x8000)request_screenshot();
    }else{memset(&in,0,sizeof(in));photo_armed=0;}
    photo_previous=buttons;photo_previous_keys=keys;
    photo_mode_poll(active,menu.visible||menu.draining,&in);
}
