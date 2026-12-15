/* Part of quit_menu.c, which includes this file once and owns the shared state.
   The selectable main-menu layouts and the rows they share. */
static void draw_favorite_tab_row(HDC dc, RECT label_rect, RECT control_rect, int i, int focused, const MenuState *state, const OverlayTheme *theme, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    if (i == state->favorite_count) {
        text(dc, font_main, state->favorite_count == 0 ? L"+ Add / Search features..." : L"Manage / Search favorites...", label_rect, focused ? RGB(255, 255, 255) : theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        wchar_t chip[32];
        swprintf(chip, 32, state->favorite_count ? L"Edit (%d/%d)" : L"Search", state->favorite_count, MENU_MAX_FAVORITES);
        value_chip(dc, control_rect, chip, focused, 0);
        return;
    }
    const FavoriteCatalogItem *it = fav_catalog_item(state->favorites[i]);
    if (!it) return;
    text(dc, font_main, it->label, label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (it->id == FAV_STAMINA || it->id == FAV_NO_DAMAGE) {
        int which = it->id == FAV_STAMINA ? LIVE_STAMINA : LIVE_HEALTH;
        if (cheat_states[which] == LIVE_LAUNCHER) value_chip(dc, control_rect, L"PORTHEON", focused, 0);
        else if (cheat_states[which] == LIVE_GAME) value_chip(dc, control_rect, L"Game setting", focused, 0);
        else if (cheat_states[which] == LIVE_WAIT && cheat_enabled[which]) value_chip(dc, control_rect, L"Pending", focused, 0);
        else toggle_switch(dc, control_rect, cheat_enabled[which], focused);
    } else if (it->id == FAV_NEXT_HIT_KO) {
        toggle_switch(dc, control_rect, ko_state == 1, focused);
    } else if (it->id == FAV_PHOTO_ENTER) {
        toggle_switch(dc, control_rect, state->photo_active, focused);
    } else if (it->id == FAV_PHOTO_FREEZE) {
        toggle_switch(dc, control_rect, state->photo_frozen, focused);
    } else if (it->id == FAV_SCREENSHOT) {
        value_chip(dc, control_rect, L"Save PNG", focused, 0);
    } else if (it->id == FAV_FIGHT_REPORT) {
        value_chip(dc, control_rect, L"View", focused, 0);
    } else if (it->id == FAV_FPV_CAMERA) {
        static const wchar_t *fpv_names[] = { L"Off", L"Fighter 1", L"Fighter 2", L"Ref-Cam", L"Ringside" };
        value_chip(dc, control_rect, fpv_names[(state->fpv_mode >= 0 && state->fpv_mode < 5) ? state->fpv_mode : 0], focused, 1);
    } else if (it->id == FAV_RESTART || it->id == FAV_QUIT) {
        value_chip(dc, control_rect, L"Confirm", focused, 0);
    } else {
        value_chip(dc, control_rect, L"Open", focused, 0);
    }
}
static void draw_focus_bar(HDC dc, RECT r, COLORREF col) {
    RECT bar = { r.left + 2, r.top + 6, r.left + 6, r.bottom - 6 };
    HBRUSH b = CreateSolidBrush(col);
    FillRect(dc, &bar, b);
    DeleteObject(b);
}
static void draw_inline_subtabs(HDC dc, RECT bar, const wchar_t *const *names, int count, int active, int ui_box, int is_pill_ui, const OverlayTheme *theme, int ps) {
    int tw = count >= 5 ? 104 : 124;
    int tgap = 6;
    int total = count * tw + (count - 1) * tgap;
    int sx = (bar.left + bar.right - total) / 2;
    int cy = (bar.top + bar.bottom) / 2;
    controller_artwork_draw(dc, sx - 34, cy - 10, 28, 20, PAD_LT, ps);
    for (int i = 0; i < count; ++i) {
        RECT tb = { sx + i * (tw + tgap), bar.top + 2, sx + (i + 1) * tw + i * tgap, bar.bottom - 2 };
        int act = (i == active);
        if (act) row_surface(dc, tb, ui_box, is_pill_ui ? 13 : 6, theme->accent, theme->focus_border);
        else row_surface(dc, tb, ui_box, is_pill_ui ? 13 : 6, RGB(18, 22, 32), theme->border);
        text(dc, font_small, names[i], tb, act ? RGB(255, 255, 255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    controller_artwork_draw(dc, sx + total + 6, cy - 10, 28, 20, PAD_RT, ps);
}
static void draw_inline_cheats_body(HDC dc, RECT drawer, int body_top, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const CareerSnapshot *career_state, const int *cheat_states, const int *cheat_enabled, int ko_state, int ui_box, int is_pill_ui) {
    int ps = menu_display_icons(state);
#ifndef UFC4_OVERLAY
    static const wchar_t *sub_names[5] = { L"Live Fight", L"Career", L"Stand-Up", L"Grappling", L"Health" };
    int sub = (state->cheats_subtab >= 0 && state->cheats_subtab < 5) ? state->cheats_subtab : 0;
    RECT subbar = { drawer.left + 14, body_top, drawer.right - 14, body_top + 30 };
    draw_inline_subtabs(dc, subbar, sub_names, 5, sub, ui_box, is_pill_ui, theme, ps);
    int content_top = subbar.bottom + 10;
#else
    int sub = 0;
    int content_top = body_top + 4;
#endif
    if (sub == 0) {
        int col_gap = 12, row_gap = 10, item_h = 46;
        int cw = (drawer.right - drawer.left - 32 - col_gap) / 2;
        int ctrl_w = 148;
#ifdef UFC4_OVERLAY
        const wchar_t *cht_items[5] = { L"Player 1 Infinite Stamina", L"Player 1 No Damage (HP)", L"Next Hit KO", L"Unlock DLC & vanity items", L"Savegame backups..." };
        int cnt = 5;
#else
        const wchar_t *cht_items[4] = { L"Player 1 Infinite Stamina", L"Player 1 No Damage (HP)", L"Next Hit KO", L"Savegame backups..." };
        int cnt = 4;
#endif
        for (int i = 0; i < cnt; ++i) {
            int row_i = i / 2, col_i = i % 2;
            int rx = drawer.left + 16 + col_i * (cw + col_gap);
            int y = content_top + row_i * (item_h + row_gap);
            RECT row_rect = { rx, y, rx + cw, y + item_h };
            int focused = (i == state->selection);
            COLORREF stripe = i == 0 ? RGB(245, 190, 55) : i == 1 ? RGB(239, 68, 68) : i == 2 ? RGB(168, 85, 247) : RGB(56, 189, 248);
            row_surface(dc, row_rect, ui_box, is_pill_ui ? 13 : 6, focused ? RGB(32, 40, 56) : RGB(14, 18, 25), focused ? theme->focus_border : theme->border);
            draw_focus_bar(dc, row_rect, stripe);
            RECT label_rect = { row_rect.left + 18, row_rect.top, row_rect.right - ctrl_w - 14, row_rect.bottom };
            RECT control_rect = { row_rect.right - ctrl_w - 10, row_rect.top + 8, row_rect.right - 10, row_rect.bottom - 8 };
            text(dc, font_main, cht_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            if (i == 0 || i == 1) {
                int which = i == 0 ? LIVE_STAMINA : LIVE_HEALTH;
                if (cheat_states[which] == LIVE_LAUNCHER) value_chip(dc, control_rect, L"PORTHEON", focused, 0);
                else if (cheat_states[which] == LIVE_GAME) value_chip(dc, control_rect, L"Game setting", focused, 0);
                else if (cheat_states[which] == LIVE_WAIT && cheat_enabled[which]) value_chip(dc, control_rect, L"Pending", focused, 0);
                else toggle_switch(dc, control_rect, cheat_enabled[which], focused);
            } else if (i == 2) {
                toggle_switch(dc, control_rect, ko_state == 1, focused);
#ifdef UFC4_OVERLAY
            } else if (i == 3) {
                toggle_switch(dc, control_rect, state->unlock_dlc, focused);
#endif
            } else {
                value_chip(dc, control_rect, L"Open", focused, 0);
            }
        }
        return;
    }
#ifndef UFC4_OVERLAY
    int col_gap = 10, row_gap = 10, card_h = 62;
    int cw = (drawer.right - drawer.left - 32 - col_gap * 2) / 3;
    if (sub == 1) {
        static const wchar_t *c_titles[9] = {
            L"Add Money", L"Add Skill Points", L"Longevity Protection",
            L"Training Multiplier", L"Move XP Multiplier", L"Max Learned Moves",
            L"Sparring Grades (A)", L"Training Camp Days", L"Fighter Fitness"
        };
        for (int idx = 0; idx < 9; ++idx) {
            int row_i = idx / 3, col_i = idx % 3;
            int cx = drawer.left + 16 + col_i * (cw + col_gap);
            int cy = content_top + row_i * (card_h + row_gap);
            RECT cr = { cx, cy, cx + cw, cy + card_h };
            int foc = (state->selection == idx);
            row_surface(dc, cr, ui_box, is_pill_ui ? 12 : 6, foc ? RGB(32, 40, 56) : RGB(14, 18, 25), foc ? theme->focus_border : theme->border);
            if (foc) draw_focus_bar(dc, cr, theme->accent);
            RECT lr = { cr.left + 12, cr.top + 6, cr.right - 12, cr.top + 28 };
            text(dc, font_small, c_titles[idx], lr, foc ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            wchar_t vbuf[48] = { 0 }; int pct = -1; COLORREF bar_col = theme->accent;
            if (idx == 0 || idx == 1) {
                wchar_t amt[32]; format_number(menu_career_amount(state, idx), amt);
                swprintf(vbuf, 48, idx == 0 ? L"< +$%ls >" : L"< +%ls SP >", amt);
                pct = (state->career_amount_index[idx] + 1) * 100 / (idx == 0 ? 5 : 9);
                bar_col = RGB(34, 197, 94);
            } else if (idx == 2) {
                RECT tr = { cr.right - 68, cr.top + 32, cr.right - 12, cr.bottom - 8 };
                toggle_switch(dc, tr, career_state && career_state->longevity_requested, foc);
                RECT sr = { cr.left + 12, cr.top + 32, cr.right - 74, cr.bottom - 8 };
                text(dc, font_small, (career_state && career_state->longevity_requested) ? L"Protected" : L"Normal", sr, (career_state && career_state->longevity_requested) ? RGB(120, 240, 160) : theme->muted, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            } else if (idx == 3 || idx == 4) {
                int mult = idx == 3 ? menu_training_multiplier(state) : menu_move_xp_multiplier(state);
                swprintf(vbuf, 48, mult == 1 ? L"1x (Off)" : L"%dx", mult);
                pct = (idx == 3 ? state->training_multiplier_index : state->move_xp_multiplier_index) * 33;
                if (mult == 10) pct = 100;
                bar_col = mult > 1 ? RGB(96, 165, 250) : theme->muted;
            } else if (idx == 5) {
                swprintf(vbuf, 48, L"< %ls >", move_group_label(state->move_group_index));
                pct = 100; bar_col = RGB(168, 85, 247);
            } else if (idx == 6) {
                wcscpy(vbuf, (career_state && career_state->sparring_grades_ready) ? L"Set All A" : L"Open Camp");
                pct = (career_state && career_state->sparring_grades_ready) ? 100 : 0; bar_col = RGB(250, 204, 21);
            } else if (idx == 7) {
                if (career_state && career_state->training_ready) { swprintf(vbuf, 48, L"%u/7 Days", (unsigned)career_state->training_days); pct = (int)(career_state->training_days * 100 / 7); }
                else { wcscpy(vbuf, L"Refill 7"); pct = 0; }
                bar_col = RGB(56, 189, 248);
            } else if (idx == 8) {
                if (career_state && career_state->fitness_ready) { unsigned fpct = (unsigned)(career_state->fitness / 100); swprintf(vbuf, 48, L"%u%%", fpct); pct = (int)(fpct > 100 ? 100 : fpct); }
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
                    if (fill_w > 0) { RECT fill_r = { tr_l, tr_cy - 3, tr_l + fill_w, tr_cy + 3 }; HBRUSH fb = CreateSolidBrush(bar_col); FillRect(dc, &fill_r, fb); DeleteObject(fb); }
                    int bx = tr_l + fill_w, rad = foc ? 6 : 4;
                    HBRUSH bb = CreateSolidBrush(RGB(255, 255, 255)); HPEN bp = CreatePen(PS_SOLID, foc ? 2 : 1, foc ? theme->accent : bar_col);
                    HGDIOBJ ob2 = SelectObject(dc, bb), op2 = SelectObject(dc, bp); Ellipse(dc, bx - rad, tr_cy - rad, bx + rad, tr_cy + rad);
                    SelectObject(dc, ob2); SelectObject(dc, op2); DeleteObject(bb); DeleteObject(bp);
                }
            }
        }
        return;
    }
    static const wchar_t *short_stat_names[CAREER_STAT_COUNT] = {
        L"Punch Speed", L"Punch Power", L"Accuracy", L"Blocking", L"Head Movement", L"Footwork", L"Switch Stance", L"Kick Speed", L"Kick Power",
        L"Takedowns", L"Takedown Defense", L"Top Control", L"Bottom Control", L"Sub Offense", L"Sub Defense", L"Ground Striking", L"Clinch Striking", L"Clinch Control", L"Clinch Throws",
        L"Cardio", L"Chin", L"Body", L"Legs", L"Recovery", L"Cut Resistance"
    };
    int cat = sub - 1;
    int cat_start = menu_stat_cat_start(cat), cat_cnt = menu_stat_cat_count(cat);
    int act_w = (drawer.right - drawer.left - 32 - col_gap) / 2;
    const wchar_t *act_labels[2] = { L"Max All Stats (100)", L"Boost All Stats (+5)" };
    for (int a = 0; a < 2; ++a) {
        RECT ar = { drawer.left + 16 + a * (act_w + col_gap), content_top, drawer.left + 16 + (a + 1) * act_w + a * col_gap, content_top + 34 };
        int foc = (state->selection == a);
        row_surface(dc, ar, ui_box, is_pill_ui ? 12 : 6, foc ? theme->accent : RGB(22, 28, 40), foc ? theme->focus_border : theme->border);
        text(dc, font_small, act_labels[a], ar, foc ? RGB(255, 255, 255) : theme->text, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    int grid_top = content_top + 44;
    for (int idx = 0; idx < cat_cnt; ++idx) {
        int si = cat_start + idx, row_i = idx / 3, col_i = idx % 3;
        int cx = drawer.left + 16 + col_i * (cw + col_gap), cy = grid_top + row_i * (card_h + row_gap);
        RECT cr = { cx, cy, cx + cw, cy + card_h };
        int foc = (state->selection == 2 + idx);
        row_surface(dc, cr, ui_box, is_pill_ui ? 12 : 6, foc ? RGB(32, 40, 56) : RGB(14, 18, 25), foc ? theme->focus_border : theme->border);
        if (foc) draw_focus_bar(dc, cr, theme->accent);
        RECT lr = { cr.left + 12, cr.top + 6, cr.right - 12, cr.top + 28 };
        text(dc, font_small, short_stat_names[si], lr, foc ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        int has_val = (career_state && career_state->stats_ready && si < CAREER_STAT_COUNT);
        unsigned val = has_val ? (unsigned)career_state->stats[si] : 0;
        wchar_t vbuf[16]; if (has_val) swprintf(vbuf, 16, L"%u", val); else wcscpy(vbuf, L"--");
        RECT vr = { cr.left + 12, cr.top + 30, cr.left + 48, cr.bottom - 6 };
        COLORREF val_col = !has_val ? theme->muted : (val >= 95 ? RGB(34, 197, 94) : (val >= 88 ? RGB(96, 165, 250) : theme->accent));
        text(dc, font_main, vbuf, vr, foc ? RGB(255, 255, 255) : val_col, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        int tr_l = cr.left + 52, tr_r = cr.right - 16, tr_cy = cr.top + 43;
        RECT track = { tr_l, tr_cy - 3, tr_r, tr_cy + 3 };
        HBRUSH tb = CreateSolidBrush(RGB(32, 38, 52)); FillRect(dc, &track, tb); DeleteObject(tb);
        if (has_val) {
            int clamped = (int)(val > 100 ? 100 : val);
            int fill_w = (tr_r - tr_l) * clamped / 100;
            RECT fill_r = { tr_l, tr_cy - 3, tr_l + fill_w, tr_cy + 3 };
            HBRUSH fb = CreateSolidBrush(val_col); FillRect(dc, &fill_r, fb); DeleteObject(fb);
            int bx = tr_l + fill_w, rad = foc ? 7 : 5;
            HBRUSH bb = CreateSolidBrush(RGB(255, 255, 255)); HPEN bp = CreatePen(PS_SOLID, foc ? 2 : 1, foc ? theme->accent : val_col);
            HGDIOBJ ob2 = SelectObject(dc, bb), op2 = SelectObject(dc, bp); Ellipse(dc, bx - rad, tr_cy - rad, bx + rad, tr_cy + rad);
            SelectObject(dc, ob2); SelectObject(dc, op2); DeleteObject(bb); DeleteObject(bp);
        }
    }
#endif
    (void)bindings;
}
static void draw_inline_settings_body(HDC dc, RECT drawer, int body_top, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, int conflict, int ui_box, int is_pill_ui) {
    static const wchar_t *stabs[4] = { L"Appearance", L"Controls", L"Game & Replay", L"System & Tools" };
    static const wchar_t *setting_labels[]={L"Overlay button icons",L"Opening shortcut",L"UI scale",L"Launch " OVERLAY_GAME_NAME L" after PC restart",L"Xbox / Guide button",L"Windows Game Bar shortcut",L"Launcher setup...",L"Controller access",L"Screenshots folder",L"Reset overlay settings...",L"Patch in-game controller icons...",L"Check for updates...",L"Export support report...",L"Keybinds...",L"Theme...",L"Back",L"Font size",L"Box style",L"Window size",L"Visual auto-confirm fallback",L"Skip intros",L"Suppress online notices",L"Include overlay in screenshots",L"Skip title & network warnings...",L"Mute when unfocused",L"Replay after decisions",L"Experimental...",L"Instant Replay in fights",L"Fix career avatar...",L"Image readback always on",L"Master preset",L"Menu layout",L"Backdrop style",L"Replace Online tab with Parsectagon",L"Open Favorites tab first",L"Parsectagon website...",L"Discord community...",L"GitHub repository...",L"Unlock DLC & vanity items",L"UI style",L"Background",L"Background opacity",L"Background preset",L"Auto-detect input icons",L"Assist prompt speed",L"Blood & Gore level",L"No doctor stoppages",L"Hide game HUD",L"Fight speed",L"Ref stoppage",L"Fight ruleset",L"AI fight style",L"Camera FOV",L"Hide referee",L"Assist timing test preset",L"Custom assist speed",L"Assist event duration cap",L"Remove gloves (new fights)"};
    int stab = (state->settings_subtab >= 0 && state->settings_subtab < 4) ? state->settings_subtab : 0;
    int spage = topbar_settings_page(state);
    int cnt = topbar_settings_count(state);
    RECT subbar = { drawer.left + 14, body_top, drawer.right - 14, body_top + 30 };
    draw_inline_subtabs(dc, subbar, stabs, 4, stab, ui_box, is_pill_ui, theme, menu_display_icons(state));

    int col_gap = 12, row_h = (cnt > 14) ? 34 : 40, row_gap = (cnt > 14) ? 5 : 6;
    int cw = (drawer.right - drawer.left - 32 - col_gap) / 2;
    int ctrl_w = 152;
    int cur_y = subbar.bottom + 8, sec_col = 0, input_top = 0;
    wchar_t hud_desc[160];
    const wchar_t *foc_desc = L"Stick / D-Pad Up-Down to move · D-Pad ◄► to adjust · LT/RT for sub-tabs.";

    for (int i = 0; i < cnt; ++i) {
        int id = menu_setting_id(spage, i);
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
            if (i > 0) cur_y += 3;
            RECT sl = { drawer.left + 18, cur_y, drawer.left + 250, cur_y + 18 };
            text(dc, font_stat_label, sec, sl, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            RECT line_r = { drawer.left + 210, cur_y + 9, drawer.right - 18, cur_y + 10 };
            HBRUSH lb = CreateSolidBrush(theme->border); FillRect(dc, &line_r, lb); DeleteObject(lb);
            cur_y += 20;
        }
        int col = sec_col,row_y=cur_y;
        if(stab==0&&i>=7){
            if(i==7)input_top=cur_y;
            int grid_row;settings_grid_pos(stab,i,&grid_row,&col);
            row_y=input_top+(grid_row-4)*(row_h+row_gap);
        }
        int rx = drawer.left + 16 + col * (cw + col_gap);
        RECT row_r = { rx, row_y, rx + cw, row_y + row_h };
        int focused = (i == state->selection);
        row_surface(dc, row_r, ui_box, is_pill_ui ? 12 : 6, focused ? RGB(32, 40, 56) : RGB(14, 18, 25), focused ? theme->focus_border : theme->border);
        if (focused) draw_focus_bar(dc, row_r, theme->accent);
        RECT label_r = { row_r.left + 14, row_r.top, row_r.right - ctrl_w - 8, row_r.bottom };
        RECT control_r = { row_r.right - ctrl_w - 8, row_r.top + 5, row_r.right - 8, row_r.bottom - 5 };
        text(dc, font_small, setting_labels[id], label_r, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        const wchar_t *val = NULL; int toggle = -1, arrows = 0; wchar_t tmp[48];
        switch (id) {
            case SETTING_UI_STYLE: val = menu_is_modern_ui(state->layout_style) ? L"Modern" : L"Classic"; arrows = 1; if (focused) foc_desc = L"Modern uses sleek top-edge pills and cards. Classic keeps the original boxed layouts."; break;
            case SETTING_LAYOUT_STYLE: val = layout_style_names[state->layout_style]; arrows = 1; if (focused) foc_desc = L"Choose a layout within the selected UI Style."; break;
            case SETTING_THEME: val = theme_choices[bindings->theme_choice]; if (focused) foc_desc = L"Open color theme presets or load custom #RRGGBB colors."; break;
            case SETTING_SCALE: swprintf(tmp, 48, L"%d%%", menu_scale(state)); val = tmp; arrows = 1; if (focused) foc_desc = L"Scale the overlay size from 50% to 300%. Press A to reset to default."; break;
            case SETTING_SCRIM_MODE: { static const wchar_t *m[] = { L"Off", L"Full Screen", L"Top Half" }; val = m[state->scrim_mode >= 0 && state->scrim_mode <= 2 ? state->scrim_mode : 1]; arrows = 1; if (focused) foc_desc = L"Dim the game behind the overlay (Full Screen, feathered Top Half, or Off)."; break; }
            case SETTING_SCRIM_PRESET: { static const wchar_t *p[] = { L"Octagon Arena", L"Fight Night", L"Championship Gold", L"Carbon Mesh", L"Pure Black" }; val = p[state->scrim_preset >= 0 && state->scrim_preset < 5 ? state->scrim_preset : 0]; arrows = 1; if (focused) foc_desc = L"Choose a GPU-rendered arena spotlight & cage mesh background style."; break; }
            case SETTING_SCRIM_OPACITY: if (focused) foc_desc = L"Adjust background dim intensity from 0% to 85% in 5% steps (D-Pad ◄►)."; break;
            case SETTING_ICONS: val = state->playstation_icons == OVERLAY_ICONS_XBOX ? L"Xbox" : state->playstation_icons == OVERLAY_ICONS_KEYBOARD ? L"Keyboard" : L"PlayStation"; arrows = 1; if (focused) foc_desc = L"Switch button prompt icons shown inside the overlay."; break;
            case SETTING_FAVORITES_FIRST: toggle = state->open_favorites_first; if (focused) foc_desc = L"Open on your pinned favorites. Off keeps the tab you last used."; break;
            case SETTING_KEYBINDS: val = L"Open"; if (focused) foc_desc = L"Customize keyboard hotkeys and controller button combos."; break;
            case SETTING_AUTO_ICONS: toggle = state->auto_icons; if (focused) foc_desc = L"Follow the last input device. Turn Off to lock the manual overlay icon style."; break;
            case SETTING_GUIDE: toggle = menu_guide_enabled(state); if (focused) foc_desc = L"Allow the Xbox / Guide button to open and close the overlay."; break;
            case SETTING_GAMEBAR: toggle = !conflict; if (focused) foc_desc = L"Toggle Windows Game Bar shortcut conflict prevention."; break;
            case SETTING_ACCESS: val = state->first_player_only ? L"Player 1 Only" : L"All Pads"; arrows = 1; if (focused) foc_desc = L"Restrict overlay navigation to Player 1 or allow all connected controllers."; break;
            case SETTING_AUTO_LAUNCH: toggle = menu_auto_launch(state); if (focused) foc_desc = L"Automatically relaunch the game after a PC restart."; break;
            case SETTING_SKIP_SPLASHES: toggle = state->skip_splashes; if (focused) foc_desc = L"Skip intro splash screens on startup."; break;
            case SETTING_SUPPRESS_ONLINE_NOTICES: toggle = state->suppress_online_notices; if (focused) foc_desc = L"Hide offline/server connection warning popups."; break;
            case SETTING_AUDIO_FOCUS: toggle = state->mute_background; if (focused) foc_desc = L"Automatically mute game audio when UFC 6 is not the active window."; break;
            case SETTING_DECISION_REPLAY: toggle = state->decision_replays; if (focused) foc_desc = L"Offer post-fight replays after decision wins."; break;
            case SETTING_INSTANT_REPLAY: toggle = state->instant_replay; if (focused) foc_desc = L"Enable Instant Replay inside the in-game pause menu for new offline fights."; break;
            case SETTING_REMOVE_GLOVES:toggle=state->remove_gloves;if(focused)foc_desc=remove_gloves_description(state->remove_gloves);break;
            case SETTING_ASSIST_TEST_PRESET: case SETTING_ASSIST_SPEED_PERCENT: case SETTING_ASSIST_DURATION_PERCENT: case SETTING_NO_SLOWMO_ASSISTS: val=assist_setting_value(state,id,tmp,48);arrows=1;if(focused)foc_desc=assist_setting_description(id);break;
            case SETTING_BLOOD_GORE: { static const wchar_t *gl[] = { L"Off (Clean)", L"Low", L"Normal", L"Heavy", L"Brutal" }; val = gl[(state->blood_gore_level >= 0 && state->blood_gore_level <= 4) ? state->blood_gore_level : 2]; arrows = 1; if (focused) foc_desc = L"Scale blood spray, cuts, bruising, cloth soak, drip transfer and octagon canvas splatter live in fights."; break; }
            case SETTING_NO_DOCTOR_STOPPAGE: toggle = state->no_doctor_stoppage; if (focused) foc_desc = L"Prevent doctor checks and cut stoppages even with heavy facial cuts (great with Heavy/Brutal gore)."; break;
            case SETTING_HIDE_GAME_HUD: toggle = state->hide_game_hud; if (focused) foc_desc = hide_hud_description(hud_desc, 160); break;
            case SETTING_FIGHT_SPEED: { static const wchar_t *fs[] = { L"0.50x Slow-Mo", L"0.75x Tactical", L"1.0x Normal", L"1.25x Fast", L"1.50x Turbo" }; val = fs[(state->fight_speed >= 0 && state->fight_speed <= 4) ? state->fight_speed : 2]; arrows = 1; if (focused) foc_desc = L"Scale live fight simulation speed from 0.50x slow-mo up to 1.50x turbo (auto-restores on menus/pause)."; break; }
            case SETTING_REF_STOPPAGE: { static const wchar_t *rs[] = { L"Normal", L"Late (Yamasaki)", L"Disabled (No Stop)" }; val = rs[(state->ref_stoppage_mode >= 0 && state->ref_stoppage_mode <= 2) ? state->ref_stoppage_mode : 0]; arrows = 1; if (focused) foc_desc = L"Mario Yamasaki mode: delay ref stoppages for extra follow-up shots, or disable ref stoppages completely."; break; }
            case SETTING_FIGHT_RULESET: { static const wchar_t *fr[] = { L"Normal", L"Bare-Knuckle", L"Glass Cannon", L"Iron Chin", L"Rampage Slams" }; val = fr[(state->fight_ruleset >= 0 && state->fight_ruleset <= 4) ? state->fight_ruleset : 0]; arrows = 1; if (focused) foc_desc = L"Bare-Knuckle also enables glove removal for new fights. Use Remove gloves to override it; wait at the main menu until ready."; break; }
            case SETTING_AI_STYLE: { static const wchar_t *ai[] = { L"Normal", L"Stand & Bang", L"Brawler", L"Dagestani", L"Sub Hunter" }; val = ai[(state->ai_fight_style >= 0 && state->ai_fight_style <= 4) ? state->ai_fight_style : 0]; arrows = 1; if (focused) foc_desc = L"Override CPU fight tendencies live: Stand & Bang (no takedowns), Brawler, Dagestani wrestling or Sub Hunter."; break; }
            case SETTING_BROADCAST_FOV: { static const wchar_t *bf[] = { L"Default", L"Cinematic (-8\x00B0)", L"Wide (+10\x00B0)", L"Ultra-Wide (+20\x00B0)", L"Max (+30\x00B0)" }; val = bf[(state->broadcast_fov >= 0 && state->broadcast_fov <= 4) ? state->broadcast_fov : 0]; arrows = 1; if (focused) foc_desc = L"Widen or tighten the live fight camera FOV across all broadcast/gameplay angles."; break; }
            case SETTING_HIDE_REFEREE: toggle = state->hide_referee; if (focused) foc_desc = L"Turn the referee invisible during fights so he never blocks FPV, Ref-Cam or Photo Mode shots."; break;
            case SETTING_REPLACE_ONLINE: toggle = state->replace_online_tab; if (focused) foc_desc = L"Replace the in-game Online tab with the Parsectagon multiplayer lobby."; break;
            case SETTING_AVATAR_REPAIR: val = state->avatar_mode==AVATAR_READBACK_REPAIR?L"Finish repair":L"Open"; if(focused)foc_desc=L"Rebuild the Saved Careers portrait using temporary image readback."; break;
            case SETTING_GAME_ICONS: val = L"Launch"; if (focused) foc_desc = L"Launch the Controller Icons Mod tool to customize in-game button icons."; break;
            case SETTING_SCREENSHOT_UI: toggle = state->screenshot_include_ui; if (focused) foc_desc = L"Include the overlay itself when saving screenshots."; break;
            default: val = L"Open"; break;
        }
        if (id == SETTING_SCRIM_OPACITY) {
            int opv = (state->scrim_opacity >= 0 && state->scrim_opacity <= 85) ? state->scrim_opacity : 20;
            wchar_t opb[16]; swprintf(opb, 16, L"%d%%", opv);
            RECT vr = { control_r.left, control_r.top, control_r.left + 40, control_r.bottom };
            text(dc, font_small, opb, vr, focused ? RGB(255, 255, 255) : theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            int tr_l = control_r.left + 42, tr_r = control_r.right - 8, tr_cy = (control_r.top + control_r.bottom) / 2;
            RECT track = { tr_l, tr_cy - 3, tr_r, tr_cy + 3 }; HBRUSH tb = CreateSolidBrush(RGB(32, 38, 52)); FillRect(dc, &track, tb); DeleteObject(tb);
            int fw = (tr_r - tr_l) * opv / 85;
            if (fw > 0) { RECT fr = { tr_l, tr_cy - 3, tr_l + fw, tr_cy + 3 }; HBRUSH fb = CreateSolidBrush(theme->accent); FillRect(dc, &fr, fb); DeleteObject(fb); }
            int bx = tr_l + fw, rad = focused ? 6 : 4;
            HBRUSH bb = CreateSolidBrush(RGB(255, 255, 255)); HPEN bp = CreatePen(PS_SOLID, focused ? 2 : 1, theme->accent);
            HGDIOBJ ob2 = SelectObject(dc, bb), op2 = SelectObject(dc, bp); Ellipse(dc, bx - rad, tr_cy - rad, bx + rad, tr_cy + rad);
            SelectObject(dc, ob2); SelectObject(dc, op2); DeleteObject(bb); DeleteObject(bp);
        } else if (toggle >= 0) {
            toggle_switch(dc, control_r, toggle, focused);
        } else {
            value_chip(dc, control_r, val ? val : L"Open", focused, arrows);
        }
        if (sec_col == 1 || i == cnt - 1) { cur_y += row_h + row_gap; sec_col = 0; } else { sec_col = 1; }
    }
    RECT info_r = { drawer.left + 16, drawer.bottom - 68, drawer.right - 16, drawer.bottom - 42 };
    row_surface(dc, info_r, ui_box, is_pill_ui ? 10 : 6, RGB(12, 16, 24), theme->border);
    RECT info_t = { info_r.left + 12, info_r.top, info_r.right - 12, info_r.bottom };
    wchar_t tuned_desc[320];text(dc, font_small, tuning_description(menu_setting_id(spage,state->selection), foc_desc, tuned_desc, 320), info_t, RGB(220, 228, 240), DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}
static void draw_modern_tab_rows_ex(HDC dc, RECT panel, int start_y, int item_h, int gap, int columns, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int style = bindings->box_style;
    if(state->topbar_tab==TOPBAR_PHOTO){
        static const wchar_t *const tabs[]={L"Photo Mode",L"FPV Camera"};
        RECT subbar={panel.left+14,start_y,panel.right-14,start_y+30};
        draw_inline_subtabs(dc,subbar,tabs,2,state->photo_subtab==1,style,style==3,theme,menu_display_icons(state));
        start_y+=40;
    }
    int item_count = topbar_tab_rows_for(state);
    int rows_needed = columns == 2 ? (item_count + 1) / 2 : item_count;
    if (rows_needed > 8) { item_h = 28; gap = 4; }
    else if (rows_needed > 6) { item_h = 34; gap = 5; }
    if(state->topbar_tab==TOPBAR_PHOTO&&item_h<40)item_h=40;
    int col_gap = 10;
    int avail_w = (panel.right - panel.left) - 32;
    int col_w = columns == 2 ? (avail_w - col_gap) / 2 : avail_w;
    int ctrl_w = col_w < 420 ? 116 : (col_w < 460 ? 132 : 156);
    for (int i = 0; i < item_count; ++i) {
        int row_i = columns == 2 ? (i / 2) : i;
        int col_i = columns == 2 ? (i % 2) : 0;
        int rx = panel.left + 16 + col_i * (col_w + col_gap);
        int y = start_y + row_i * (item_h + gap);
        RECT row_rect = { rx, y, rx + col_w, y + item_h };
        int focused = (i == state->selection);
        COLORREF fill = focused ? RGB(32, 40, 56) : RGB(14, 18, 25);
        COLORREF stroke = focused ? theme->focus_border : theme->border;
        row_surface(dc, row_rect, style, style == 3 ? 14 : 6, fill, stroke);
        if (focused) draw_focus_bar(dc, row_rect, theme->accent);

        RECT label_rect = { row_rect.left + 16, row_rect.top, row_rect.right - ctrl_w - 14, row_rect.bottom };
        RECT control_rect = { row_rect.right - ctrl_w - 10, row_rect.top + 6, row_rect.right - 10, row_rect.bottom - 6 };

        if (state->topbar_tab == TOPBAR_QUICK) {
            if (i < 5) {
                const wchar_t *act_items[] = { L"Resume game", L"Take screenshot", L"Restart game...", L"Quit game...", L"Post-fight report..." };
                text(dc, font_main, act_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                if (i == 0) value_chip(dc, control_rect, L"Back to Octagon", focused, 0);
                else if (i == 1) value_chip(dc, control_rect, L"Save PNG", focused, 0);
                else if (i == 4) value_chip(dc, control_rect, L"View", focused, 0);
                else value_chip(dc, control_rect, L"Confirm", focused, 0);
            } else {
                draw_favorite_tab_row(dc, label_rect, control_rect, i - 5, focused, state, theme, cheat_states, cheat_enabled, ko_state);
            }
        } else if (state->topbar_tab == TOPBAR_LOBBY) {
            const wchar_t *lob_items[] = { L"Parsectagon Lobby Home", L"Browse fight rooms", L"Parsec Stream Quality Presets", L"Host a fight room" };
            text(dc, font_main, lob_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            if (i == 0) value_chip(dc, control_rect, L"Lobby Home", focused, 0);
            else if (i == 1) value_chip(dc, control_rect, L"Browse Rooms", focused, 0);
            else if (i == 2) value_chip(dc, control_rect, L"Presets", focused, 0);
            else value_chip(dc, control_rect, L"Host Fight", focused, 0);
        } else if (state->topbar_tab == TOPBAR_CHEATS) {
#ifdef UFC4_OVERLAY
            const wchar_t *cht_items[] = { L"Player 1 Infinite Stamina", L"Player 1 No Damage (HP)", L"Next Hit KO", L"Unlock DLC & vanity items", L"Savegame backups..." };
#else
            const wchar_t *cht_items[] = { L"Player 1 Infinite Stamina", L"Player 1 No Damage (HP)", L"Next Hit KO", L"Savegame backups...", L"Career & Fighter Cheats" };
#endif
            text(dc, font_main, cht_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            if (i == 0 || i == 1) {
                int which = i == 0 ? LIVE_STAMINA : LIVE_HEALTH;
                if (cheat_states[which] == LIVE_LAUNCHER) value_chip(dc, control_rect, L"PORTHEON", focused, 0);
                else if (cheat_states[which] == LIVE_GAME) value_chip(dc, control_rect, L"Game setting", focused, 0);
                else if (cheat_states[which] == LIVE_WAIT && cheat_enabled[which]) value_chip(dc, control_rect, L"Pending", focused, 0);
                else toggle_switch(dc, control_rect, cheat_enabled[which], focused);
            }
            else if (i == 2) toggle_switch(dc, control_rect, ko_state == 1, focused);
#ifdef UFC4_OVERLAY
            else if (i == 3) toggle_switch(dc, control_rect, state->unlock_dlc, focused);
#endif
            else value_chip(dc, control_rect, L"Open", focused, 0);
        } else if (state->topbar_tab == TOPBAR_PHOTO) {
            int photo_item=topbar_photo_item(state,i);
            const wchar_t *pht_items[] = { L"Freecam Photo Mode", L"Freeze Fight Action", L"Visual Effects & Filters...", L"Custom Watermark & Brand...", L"FPV / POV Camera (Beta)", L"FPV Auto-Trigger", L"FPV Hide Player Head", L"FPV Pitch Angle", L"FPV Eye Height", L"FPV Forward / Back", L"FPV Field of View", L"FPV Grapple Auto-Exit", L"Photo HUD Style", L"FPV HUD Position", L"HUD Glass Opacity", L"FPV Head Feel", L"FPV Show Cage" };
            static const wchar_t *fpv_names[] = { L"Off", L"Fighter 1", L"Fighter 2", L"Ref-Cam", L"Ringside" };
            static const wchar_t *auto_names[] = { L"Off (Manual)", L"Replays Only", L"Live Fight", L"Fight + Replays" };
            static const wchar_t *photo_hud_names[] = { L"Glass Right", L"Glass Bottom-R", L"Glass Left", L"Bottom Pill", L"Classic" };
            static const wchar_t *fpv_hud_names[] = { L"Right", L"Bottom Right", L"Left", L"Bottom Left" };
            static const wchar_t *feel_names[] = { L"Gimbal", L"Natural", L"Helmet Cam" };
            wchar_t tune_buf[32];
            int fov_v = (state->fpv_fov_deg >= 60 && state->fpv_fov_deg <= 110) ? state->fpv_fov_deg : 90;
            int grp_v = (state->fpv_grapple_cm < 0) ? 0 : (state->fpv_grapple_cm == 0 ? 65 : state->fpv_grapple_cm);
            text(dc, font_main, pht_items[photo_item], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            if (photo_item == 0) toggle_switch(dc, control_rect, state->photo_active, focused);
            else if (photo_item == 1) toggle_switch(dc, control_rect, state->photo_frozen, focused);
            else if (photo_item == 2) value_chip(dc, control_rect, L"10 FX Sliders", focused, 0);
            else if (photo_item == 3) value_chip(dc, control_rect, L"PORTHEON ID", focused, 0);
            else if (photo_item == 4) value_chip(dc, control_rect, fpv_names[(state->fpv_mode >= 0 && state->fpv_mode < 5) ? state->fpv_mode : 0], focused, 1);
            else if (photo_item == 5) value_chip(dc, control_rect, auto_names[state->fpv_auto_trigger & 3], focused, 1);
            else if (photo_item == 6) toggle_switch(dc, control_rect, state->fpv_hide_head != 0, focused);
            else if (photo_item == 7) { swprintf(tune_buf, 32, L"%+d\x00B0", state->fpv_pitch_deg); value_chip(dc, control_rect, tune_buf, focused, 1); }
            else if (photo_item == 8) { swprintf(tune_buf, 32, L"%+.2f m", state->fpv_height_offset_cm * 0.01f); value_chip(dc, control_rect, tune_buf, focused, 1); }
            else if (photo_item == 9) { swprintf(tune_buf, 32, L"%+.2f m", 0.24f + state->fpv_fwd_offset_cm * 0.01f); value_chip(dc, control_rect, tune_buf, focused, 1); }
            else if (photo_item == 10) { swprintf(tune_buf, 32, L"%d\x00B0", fov_v); value_chip(dc, control_rect, tune_buf, focused, 1); }
            else if (photo_item == 11) { if (grp_v == 0) value_chip(dc, control_rect, L"Off", focused, 1); else { swprintf(tune_buf, 32, L"%.2f m", grp_v * 0.01f); value_chip(dc, control_rect, tune_buf, focused, 1); } }
            else if (photo_item == 12) value_chip(dc, control_rect, photo_hud_names[(state->photo_hud_style >= 0 && state->photo_hud_style < 5) ? state->photo_hud_style : 0], focused, 1);
            else if (photo_item == 13) value_chip(dc, control_rect, fpv_hud_names[(state->fpv_hud_style >= 0 && state->fpv_hud_style < 4) ? state->fpv_hud_style : 0], focused, 1);
            else if (photo_item == 15) value_chip(dc, control_rect, feel_names[(state->fpv_head_feel >= 0 && state->fpv_head_feel < 3) ? state->fpv_head_feel : 0], focused, 1);
            else if (photo_item == 16) toggle_switch(dc, control_rect, state->fpv_show_cage != 0, focused);
            else { swprintf(tune_buf, 32, L"%d%%", menu_hud_opacity(state)); value_chip(dc, control_rect, tune_buf, focused, 1); }
        } else if (state->topbar_tab == TOPBAR_SETTINGS) {
            const wchar_t *sett_items[] = { L"Layout", L"Appearance & theme...", L"Controls & keybinds...", L"All settings..." };
            text(dc, font_main, sett_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            if (i == 0) value_chip(dc, control_rect, layout_style_names[state->layout_style], focused, 1);
            else if (i == 1) value_chip(dc, control_rect, theme_choices[bindings->theme_choice], focused, 0);
            else if (i == 2) value_chip(dc, control_rect, L"Keybinds", focused, 0);
            else value_chip(dc, control_rect, L"Open", focused, 0);
        }
    }
}

static void draw_modern_footer(HDC dc, RECT footer, const MenuState *state, const OverlayTheme *theme, int style, int ps, const wchar_t *message, int compact) {
    row_surface(dc, footer, style, style == 3 ? 16 : 6, theme->surface, theme->border);
    int icon_sz = 20;
    int icon_y = footer.top + (footer.bottom - footer.top - icon_sz) / 2;
    int x = footer.left + 12;
    COLORREF leg = RGB(238, 242, 248);
    if (state->page == PAGE_FAVORITE_SEARCH) {
        const struct { uint32_t bit; const wchar_t *label; int w; } tips[] = {
            { PAD_A, L"Enter", 70 },
            { PAD_X, L"Del", 54 },
            { PAD_Y, L"Space", 68 },
            { PAD_LB, L"Clear", 86 },
            { PAD_B, L"Back", 58 }
        };
        for (int ti = 0; ti < 5 && x + tips[ti].w < footer.right - 8; ++ti) {
            if (tips[ti].bit == PAD_LB) {
                int by = footer.top + (footer.bottom - footer.top - 16) / 2;
                controller_artwork_draw(dc, x, by, 20, 16, PAD_LB, ps);
                controller_artwork_draw(dc, x + 22, by, 20, 16, PAD_RB, ps);
                RECT lr = { x + 46, footer.top, x + tips[ti].w, footer.bottom };
                text(dc, font_small, tips[ti].label, lr, leg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                x += tips[ti].w + 4;
            } else {
                controller_artwork_draw(dc, x, icon_y, icon_sz, icon_sz, tips[ti].bit, ps);
                RECT lr = { x + 24, footer.top, x + tips[ti].w, footer.bottom };
                text(dc, font_small, tips[ti].label, lr, leg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                x += tips[ti].w + 4;
            }
        }
        if (message && message[0] && footer.right - x > 90) {
            RECT hint = { x + 6, footer.top, footer.right - 12, footer.bottom };
            text(dc, font_small, message, hint, theme->accent, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }
        return;
    }
    controller_artwork_draw(dc, x, icon_y, icon_sz, icon_sz, 0, ps);
    RECT nav_r = { x + 26, footer.top, x + 76, footer.bottom };
    text(dc, font_small, L"Nav", nav_r, leg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    x += 78;
    controller_artwork_draw(dc, x, icon_y, icon_sz, icon_sz, PAD_A, ps);
    RECT a_r = { x + 25, footer.top, x + 80, footer.bottom };
    text(dc, font_small, L"Select", a_r, leg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    x += 82;
    controller_artwork_draw(dc, x, icon_y, icon_sz, icon_sz, PAD_B, ps);
    RECT b_r = { x + 25, footer.top, x + 76, footer.bottom };
    text(dc, font_small, L"Close", b_r, leg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    x += 78;
    if (!compact && footer.right - x > 140) {
        int bump_y = footer.top + (footer.bottom - footer.top - 16) / 2;
        controller_artwork_draw(dc, x, bump_y, 20, 16, PAD_LB, ps);
        controller_artwork_draw(dc, x + 22, bump_y, 20, 16, PAD_RB, ps);
        RECT tab_r = { x + 46, footer.top, x + 86, footer.bottom };
        text(dc, font_small, L"Tabs", tab_r, leg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        x += 88;
    }
    if (!compact && state->page == PAGE_MAIN && menu_is_top_edge_layout(state) && (state->topbar_tab == TOPBAR_CHEATS || state->topbar_tab == TOPBAR_SETTINGS) && footer.right - x > 160) {
        int trig_y = footer.top + (footer.bottom - footer.top - 16) / 2;
        controller_artwork_draw(dc, x, trig_y, 22, 16, PAD_LT, ps);
        controller_artwork_draw(dc, x + 24, trig_y, 22, 16, PAD_RT, ps);
        RECT str = { x + 50, footer.top, x + 114, footer.bottom };
        text(dc, font_small, L"Sub-tabs", str, leg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        x += 116;
    }
    if (state->page == PAGE_MAIN && state->layout_style != LAYOUT_CLASSIC && footer.right - x > 140) {
        if (state->topbar_tab == TOPBAR_PHOTO && state->photo_subtab == 1) {
            controller_artwork_draw(dc, x, icon_y, icon_sz, icon_sz, PAD_X, ps);
            RECT sr = { x + 24, footer.top, x + 104, footer.bottom };
            text(dc, font_small, L"Live HUD", sr, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            x += 106;
        } else {
            controller_artwork_draw(dc, x, icon_y, icon_sz, icon_sz, PAD_Y, ps);
            RECT sr = { x + 24, footer.top, x + 78, footer.bottom };
            text(dc, font_small, L"Search", sr, leg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            x += 80;
        }
    }
    if (footer.right - x > 90) {
        RECT hint = { x + 6, footer.top, footer.right - 12, footer.bottom };
        wchar_t buf[128];
        if (message && message[0]) lstrcpynW(buf, message, 128);
        else if (state->page == PAGE_MAIN && menu_is_top_edge_layout(state) && (state->topbar_tab == TOPBAR_CHEATS || state->topbar_tab == TOPBAR_SETTINGS || state->topbar_tab == TOPBAR_PHOTO))
            wcscpy(buf, L"D-Pad ◄►: Change");
        else swprintf(buf, 128, L"%ls", layout_style_names[state->layout_style]);
        text(dc, font_small, buf, hint, (message && message[0]) ? theme->accent : leg, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
}

static void draw_modern_tab_rows(HDC dc, RECT panel, int start_y, int item_h, int gap, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    draw_modern_tab_rows_ex(dc, panel, start_y, item_h, gap, 1, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
}

static void draw_sideblade_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, int conflict, int owner_player, int has_owner, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state), style = bindings->box_style;
    const wchar_t *tabs[] = { L"Quick", L"Lobby", L"Cheats", L"Photo", L"Settings" };
    const wchar_t *headers[] = { L"QUICK ACTIONS & FAVORITES", L"ONLINE LOBBY", L"LIVE CHEATS", L"PHOTO MODE", L"SETTINGS" };

    RECT rail = { 14, 14, 168, r.bottom - 14 };
    row_surface(dc, rail, style, style == 3 ? 16 : 8, theme->surface, theme->border);
    lobby_brand_mark_draw(dc, rail.left + 12, rail.top + 12);
    RECT b1 = { rail.left + 42, rail.top + 10, rail.right - 10, rail.top + 38 };
    text(dc, font_stat_label, L"PARSECTAGON", b1, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { rail.left + 10, rail.top + 56 + slot * 50, rail.right - 10, rail.top + 96 + slot * 50 };
        int act = (t == state->topbar_tab);
        if (act) row_surface(dc, tb, style, style == 3 ? 12 : 6, theme->accent, theme->focus_border);
        text(dc, font_main, tabs[t], tb, act ? RGB(255,255,255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }
    wchar_t owner[32];
    if (owner_player > 0) swprintf(owner, 32, L"P%d Active", owner_player);
    else wcscpy(owner, has_owner ? L"P1 Active" : L"Waiting");
    RECT ow = { rail.left + 12, rail.bottom - 38, rail.right - 12, rail.bottom - 12 };
    text(dc, font_small, owner, ow, RGB(120, 240, 160), DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    RECT panel = { rail.right + 12, 14, r.right - 14, r.bottom - 58 };
    row_surface(dc, panel, style, style == 3 ? 16 : 8, theme->surface, theme->border);
    RECT ht = { panel.left + 18, panel.top + 12, panel.right - 90, panel.top + 38 };
    text(dc, font_stat_label, headers[state->topbar_tab], ht, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    controller_artwork_draw(dc, panel.right - 76, panel.top + 12, 26, 22, PAD_LB, ps);
    controller_artwork_draw(dc, panel.right - 44, panel.top + 12, 26, 22, PAD_RB, ps);

    draw_modern_tab_rows(dc, panel, panel.top + 50, 44, 8, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    RECT foot = { panel.left, panel.bottom + 8, panel.right, r.bottom - 14 };
    draw_modern_footer(dc, foot, state, theme, style, ps, message && message[0] ? message : (conflict ? L"Game Bar active" : NULL), 1);
}

static void draw_bottomdock_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, int conflict, int owner_player, int has_owner, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state), style = bindings->box_style;
    const wchar_t *tabs[] = { L"Quick", L"Lobby", L"Cheats", L"Photo", L"Settings" };
    const wchar_t *headers[] = { L"QUICK ACTIONS & FAVORITES", L"PARSECTAGON LOBBY", L"LIVE CHEATS & LAB", L"PHOTO MODE", L"APPEARANCE & SYSTEM" };

    int item_count = topbar_tab_rows_for(state);
    int drawer_w = 640, drawer_h = 44 + item_count * 46 + 44;
    int dock_y = r.bottom - 62;
    RECT drawer = { (r.right - drawer_w) / 2, dock_y - drawer_h - 10, (r.right + drawer_w) / 2, dock_y - 10 };
    row_surface(dc, drawer, style, style == 3 ? 18 : 10, theme->surface, theme->border);
    RECT ht = { drawer.left + 20, drawer.top + 8, drawer.right - 20, drawer.top + 34 };
    text(dc, font_stat_label, headers[state->topbar_tab], ht, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT hr = { drawer.left + 20, drawer.top + 8, drawer.right - 20, drawer.top + 34 };
    text(dc, font_small, (message && message[0]) ? message : (conflict ? L"Game Bar active" : master_preset_names[state->master_preset]), hr, theme->muted, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    draw_modern_tab_rows(dc, drawer, drawer.top + 40, 40, 6, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    RECT foot = { drawer.left + 16, drawer.bottom - 40, drawer.right - 16, drawer.bottom - 8 };
    draw_modern_footer(dc, foot, state, theme, style, ps, NULL, 0);

    RECT dock = { 24, dock_y, r.right - 24, r.bottom - 14 };
    row_surface(dc, dock, style, style == 3 ? 22 : 10, theme->surface, theme->border);
    lobby_brand_mark_draw(dc, dock.left + 14, dock.top + 11);
    RECT bn = { dock.left + 44, dock.top, dock.left + 150, dock.bottom };
    text(dc, font_stat_label, OVERLAY_GAME_NAME, bn, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    int visible_tabs = 3 + UFC6_ENABLE_LOBBY + UFC6_ENABLE_PHOTO;
    int tab_x = dock.left + 146, tab_w = 102;
    controller_artwork_draw(dc, tab_x - 34, dock.top + 12, 28, 22, PAD_LB, ps);
    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { tab_x + slot * (tab_w + 6), dock.top + 9, tab_x + (slot + 1) * tab_w + slot * 6, dock.bottom - 9 };
        int act = (t == state->topbar_tab);
        if (act) row_surface(dc, tb, style, style == 3 ? 14 : 6, theme->accent, theme->focus_border);
        text(dc, font_small, tabs[t], tb, act ? RGB(255,255,255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }
    controller_artwork_draw(dc, tab_x + visible_tabs * (tab_w + 6) + 4, dock.top + 12, 28, 22, PAD_RB, ps);
    wchar_t ow[32];
    if (owner_player > 0) swprintf(ow, 32, L"P%d", owner_player); else wcscpy(ow, has_owner ? L"P1" : L"--");
    RECT ob = { dock.right - 74, dock.top + 10, dock.right - 14, dock.bottom - 10 };
    row_surface(dc, ob, style, style == 3 ? 10 : 5, RGB(18, 42, 28), RGB(40, 110, 60));
    text(dc, font_small, ow, ob, RGB(120, 240, 160), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static void draw_bento_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, int conflict, int owner_player, int has_owner, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state), style = bindings->box_style;
    const wchar_t *tabs[] = { L"Quick Actions", L"Fight Lobby", L"Live Cheats", L"Photo Mode", L"UI & Settings" };
    const wchar_t *headers[] = { L"QUICK ACTIONS & FAVORITES", L"ONLINE MATCHMAKING", L"CHEATS & SPARRING", L"CAMERA & FX", L"OVERLAY PRESETS" };

    RECT shell = { 16, 16, r.right - 16, r.bottom - 16 };
    row_surface(dc, shell, style, style == 3 ? 20 : 12, theme->surface, theme->border);

    RECT left = { shell.left + 14, shell.top + 14, shell.left + 234, shell.bottom - 14 };
    lobby_brand_mark_draw(dc, left.left + 4, left.top + 4);
    RECT bn = { left.left + 36, left.top + 2, left.right, left.top + 28 };
    text(dc, font_stat_label, L"PARSECTAGON", bn, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { left.left, left.top + 44 + slot * 44, left.right, left.top + 82 + slot * 44 };
        int act = (t == state->topbar_tab);
        row_surface(dc, tb, style, style == 3 ? 12 : 6, act ? theme->accent : RGB(18, 22, 31), act ? theme->focus_border : theme->border);
        text(dc, font_small, tabs[t], tb, act ? RGB(255,255,255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }

    RECT stat1 = { left.left, left.bottom - 72, left.left + 106, left.bottom - 14 };
    RECT stat2 = { left.left + 114, left.bottom - 72, left.right, left.bottom - 14 };
    row_surface(dc, stat1, style, 6, RGB(14, 18, 25), theme->border);
    row_surface(dc, stat2, style, 6, RGB(14, 18, 25), theme->border);
    wchar_t ow[32];
    if (owner_player > 0) swprintf(ow, 32, L"P%d Pad", owner_player); else wcscpy(ow, has_owner ? L"P1 Pad" : L"Waiting");
    text(dc, font_small, ow, stat1, RGB(120, 240, 160), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    text(dc, font_small, conflict ? L"GameBar" : L"Vulkan", stat2, theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    RECT right = { left.right + 14, shell.top + 14, shell.right - 14, shell.bottom - 58 };
    RECT ht = { right.left + 16, right.top + 4, right.right - 90, right.top + 32 };
    text(dc, font_stat_label, headers[state->topbar_tab], ht, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    controller_artwork_draw(dc, right.right - 76, right.top + 6, 26, 22, PAD_LB, ps);
    controller_artwork_draw(dc, right.right - 44, right.top + 6, 26, 22, PAD_RB, ps);

    draw_modern_tab_rows(dc, right, right.top + 42, 46, 10, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    RECT foot = { right.left + 12, shell.bottom - 50, right.right - 12, shell.bottom - 14 };
    draw_modern_footer(dc, foot, state, theme, style, ps, message, 0);
}

static void draw_broadcast_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, int conflict, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state), style = bindings->box_style;
    const wchar_t *tabs[] = { L"QUICK", L"LOBBY", L"CHEATS", L"PHOTO", L"UI" };
    RECT card = { 14, 14, r.right - 14, r.bottom - 14 };
    row_surface(dc, card, style, style == 3 ? 12 : 4, theme->surface, theme->border);
    RECT bar = { card.left, card.top + 4, card.left + 5, card.bottom - 4 };
    HBRUSH ab = CreateSolidBrush(theme->accent); FillRect(dc, &bar, ab); DeleteObject(ab);

    lobby_brand_mark_draw(dc, card.left + 16, card.top + 12);
    RECT bn = { card.left + 48, card.top + 10, card.right - 90, card.top + 34 };
    text(dc, font_stat_label, L"PARSECTAGON LIVE", bn, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    controller_artwork_draw(dc, card.right - 76, card.top + 11, 24, 20, PAD_LB, ps);
    controller_artwork_draw(dc, card.right - 46, card.top + 11, 24, 20, PAD_RB, ps);

    int tx = card.left + 16, tw = 96;
    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { tx + slot * (tw + 6), card.top + 44, tx + (slot + 1) * tw + slot * 6, card.top + 72 };
        int act = (t == state->topbar_tab);
        row_surface(dc, tb, style, 4, act ? theme->accent : RGB(18, 22, 31), act ? theme->focus_border : theme->border);
        text(dc, font_small, tabs[t], tb, act ? RGB(255,255,255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }

    draw_modern_tab_rows(dc, card, card.top + 84, 42, 6, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    RECT foot = { card.left + 14, card.bottom - 46, card.right - 14, card.bottom - 12 };
    draw_modern_footer(dc, foot, state, theme, style, ps, message && message[0] ? message : (conflict ? L"Game Bar" : NULL), 1);
}

static void draw_octagon_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, int conflict, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state);
    const wchar_t *tabs[] = { L"Quick", L"Lobby", L"Cheats", L"Photo", L"Settings" };
    const wchar_t *headers[] = { L"QUICK ACTIONS & FAVORITES", L"FIGHT LOBBY", L"LIVE CHEATS", L"PHOTO & FX", L"UI & SETTINGS" };

    RECT hub = { 20, 68, 250, r.bottom - 68 };
    row_surface(dc, hub, 4, 24, theme->surface, theme->accent);
    lobby_brand_mark_draw(dc, hub.left + 22, hub.top + 22);
    RECT bn = { hub.left + 52, hub.top + 20, hub.right - 16, hub.top + 44 };
    text(dc, font_stat_label, L"PARSECTAGON", bn, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { hub.left + 24, hub.top + 56 + slot * 34, hub.right - 24, hub.top + 86 + slot * 34 };
        int act = (t == state->topbar_tab);
        if (act) row_surface(dc, tb, 4, 8, theme->accent, theme->focus_border);
        text(dc, font_small, tabs[t], tb, act ? RGB(255,255,255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }
    controller_artwork_draw(dc, hub.left + 74, hub.bottom - 38, 26, 22, PAD_LB, ps);
    controller_artwork_draw(dc, hub.left + 128, hub.bottom - 38, 26, 22, PAD_RB, ps);

    RECT panel = { hub.right + 16, 20, r.right - 20, r.bottom - 64 };
    row_surface(dc, panel, 4, 16, theme->surface, theme->border);
    RECT ht = { panel.left + 20, panel.top + 12, panel.right - 20, panel.top + 38 };
    text(dc, font_stat_label, headers[state->topbar_tab], ht, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    draw_modern_tab_rows(dc, panel, panel.top + 48, 44, 8, state, bindings, theme, cheat_states, cheat_enabled, ko_state);

    RECT foot = { panel.left, panel.bottom + 8, panel.right, r.bottom - 18 };
    draw_modern_footer(dc, foot, state, theme, 4, ps, message && message[0] ? message : (conflict ? L"Game Bar active" : NULL), 0);
}

static void draw_apex_drop_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const CareerSnapshot *career_state, int conflict, int owner_player, int has_owner, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state), style = bindings->box_style;
    const wchar_t *tabs[] = { L"Quick", L"Lobby", L"Cheats", L"Photo", L"Settings" };
    RECT shell = { 10, 6, r.right - 10, r.bottom - 8 };
    row_surface(dc, shell, style, style == 3 ? 16 : 10, theme->surface, theme->border);
    RECT accent_bar = { shell.left + 2, shell.top, shell.right - 2, shell.top + 3 };
    HBRUSH ab = CreateSolidBrush(theme->accent); FillRect(dc, &accent_bar, ab); DeleteObject(ab);

    lobby_brand_mark_draw(dc, shell.left + 16, shell.top + 14);
    RECT bn = { shell.left + 48, shell.top + 12, shell.left + 190, shell.top + 38 };
    text(dc, font_stat_label, L"PARSECTAGON", bn, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    int visible_tabs = 3 + UFC6_ENABLE_LOBBY + UFC6_ENABLE_PHOTO;
    int tab_w = 104;
    int total_tw = visible_tabs * tab_w + (visible_tabs - 1) * 6;
    int tab_x = (shell.left + shell.right - total_tw) / 2;
    controller_artwork_draw(dc, tab_x - 34, shell.top + 14, 28, 22, PAD_LB, ps);
    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { tab_x + slot * (tab_w + 6), shell.top + 12, tab_x + (slot + 1) * tab_w + slot * 6, shell.top + 40 };
        int act = (t == state->topbar_tab);
        if (act) row_surface(dc, tb, style, style == 3 ? 12 : 6, theme->accent, theme->focus_border);
        text(dc, font_small, tabs[t], tb, act ? RGB(255, 255, 255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }
    controller_artwork_draw(dc, tab_x + total_tw + 6, shell.top + 14, 28, 22, PAD_RB, ps);

    wchar_t tel[64];
    if (career_state && career_state->ready) swprintf(tel, 64, L"$%lu · %lu SP", (unsigned long)career_state->balance[0], (unsigned long)career_state->balance[1]);
    else if (owner_player > 0) swprintf(tel, 64, L"P%d Active", owner_player);
    else wcscpy(tel, has_owner ? L"P1 Active" : L"Ready");
    RECT tr = { shell.right - 188, shell.top + 12, shell.right - 16, shell.top + 40 };
    row_surface(dc, tr, style, style == 3 ? 12 : 6, RGB(18, 34, 26), RGB(40, 100, 65));
    text(dc, font_small, tel, tr, RGB(120, 240, 160), DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    RECT div = { shell.left + 14, shell.top + 50, shell.right - 14, shell.top + 51 };
    HBRUSH db = CreateSolidBrush(theme->border); FillRect(dc, &div, db); DeleteObject(db);

    if (state->topbar_tab == TOPBAR_CHEATS)
        draw_inline_cheats_body(dc, shell, shell.top + 58, state, bindings, theme, career_state, cheat_states, cheat_enabled, ko_state, style, 0);
    else if (state->topbar_tab == TOPBAR_SETTINGS)
        draw_inline_settings_body(dc, shell, shell.top + 58, state, bindings, theme, conflict, style, 0);
    else
        draw_modern_tab_rows_ex(dc, shell, shell.top + 60, 42, 8, 2, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    RECT foot = { shell.left + 12, shell.bottom - 38, shell.right - 12, shell.bottom - 8 };
    draw_modern_footer(dc, foot, state, theme, style, ps, message && message[0] ? message : (conflict ? L"Game Bar active" : NULL), 0);
}

static void draw_corner_flyout_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const CareerSnapshot *career_state, int conflict, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state), style = bindings->box_style;
    const wchar_t *tabs[] = { L"QUICK", L"LOBBY", L"CHEATS", L"PHOTO", L"UI" };
    RECT card = { 8, 6, r.right - 8, r.bottom - 8 };
    row_surface(dc, card, style, style == 3 ? 14 : 8, theme->surface, theme->border);
    RECT edge = { card.right - 4, card.top + 4, card.right, card.bottom - 4 };
    HBRUSH ab = CreateSolidBrush(theme->accent); FillRect(dc, &edge, ab); DeleteObject(ab);

    lobby_brand_mark_draw(dc, card.left + 14, card.top + 11);
    RECT bn = { card.left + 44, card.top + 9, card.right - 120, card.top + 35 };
    text(dc, font_stat_label, L"PARSECTAGON", bn, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    if (career_state && career_state->ready) {
        wchar_t tel[48]; swprintf(tel, 48, L"$%lu · %lu SP", (unsigned long)career_state->balance[0], (unsigned long)career_state->balance[1]);
        RECT tr = { card.right - 150, card.top + 10, card.right - 16, card.top + 34 };
        text(dc, font_small, tel, tr, RGB(120, 240, 160), DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    }

    int visible_tabs = 3 + UFC6_ENABLE_LOBBY + UFC6_ENABLE_PHOTO;
    int tx = card.left + 14, tw = (card.right - card.left - 34 - (visible_tabs - 1) * 4) / visible_tabs;
    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { tx + slot * (tw + 4), card.top + 42, tx + (slot + 1) * tw + slot * 4, card.top + 68 };
        int act = (t == state->topbar_tab);
        row_surface(dc, tb, style, 6, act ? theme->accent : RGB(18, 22, 31), act ? theme->focus_border : theme->border);
        text(dc, font_small, tabs[t], tb, act ? RGB(255, 255, 255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }

    if (state->topbar_tab == TOPBAR_CHEATS)
        draw_inline_cheats_body(dc, card, card.top + 76, state, bindings, theme, career_state, cheat_states, cheat_enabled, ko_state, style, 0);
    else if (state->topbar_tab == TOPBAR_SETTINGS)
        draw_inline_settings_body(dc, card, card.top + 76, state, bindings, theme, conflict, style, 0);
    else
        draw_modern_tab_rows_ex(dc, card, card.top + 78, 38, 6, 1, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    RECT foot = { card.left + 12, card.bottom - 38, card.right - 14, card.bottom - 8 };
    draw_modern_footer(dc, foot, state, theme, style, ps, message && message[0] ? message : (conflict ? L"Game Bar" : NULL), 1);
}

static void draw_top_bento_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const CareerSnapshot *career_state, int conflict, int owner_player, int has_owner, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state), style = bindings->box_style;
    const wchar_t *tabs[] = { L"Quick", L"Lobby", L"Cheats", L"Photo", L"Settings" };
    RECT shell = { 10, 6, r.right - 10, r.bottom - 8 };
    row_surface(dc, shell, style, style == 3 ? 18 : 12, theme->surface, theme->border);

    lobby_brand_mark_draw(dc, shell.left + 16, shell.top + 12);
    RECT bn = { shell.left + 48, shell.top + 10, shell.left + 210, shell.top + 36 };
    text(dc, font_stat_label, L"COMMAND DECK", bn, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    int visible_tabs = 3 + UFC6_ENABLE_LOBBY + UFC6_ENABLE_PHOTO;
    int tab_w = 96;
    int total_tw = visible_tabs * tab_w + (visible_tabs - 1) * 5;
    int tab_x = (shell.left + shell.right - total_tw) / 2;
    controller_artwork_draw(dc, tab_x - 32, shell.top + 12, 26, 22, PAD_LB, ps);
    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { tab_x + slot * (tab_w + 5), shell.top + 10, tab_x + (slot + 1) * tab_w + slot * 5, shell.top + 36 };
        int act = (t == state->topbar_tab);
        if (act) row_surface(dc, tb, style, style == 3 ? 12 : 6, theme->accent, theme->focus_border);
        text(dc, font_small, tabs[t], tb, act ? RGB(255, 255, 255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }
    controller_artwork_draw(dc, tab_x + total_tw + 4, shell.top + 12, 26, 22, PAD_RB, ps);

    if (state->topbar_tab == TOPBAR_CHEATS) {
        draw_inline_cheats_body(dc, shell, shell.top + 48, state, bindings, theme, career_state, cheat_states, cheat_enabled, ko_state, style, 0);
        RECT foot = { shell.left + 14, shell.bottom - 38, shell.right - 14, shell.bottom - 8 };
        draw_modern_footer(dc, foot, state, theme, style, ps, message && message[0] ? message : (conflict ? L"Game Bar active" : NULL), 0);
        return;
    }
    if (state->topbar_tab == TOPBAR_SETTINGS) {
        draw_inline_settings_body(dc, shell, shell.top + 48, state, bindings, theme, conflict, style, 0);
        RECT foot = { shell.left + 14, shell.bottom - 38, shell.right - 14, shell.bottom - 8 };
        draw_modern_footer(dc, foot, state, theme, style, ps, message && message[0] ? message : (conflict ? L"Game Bar active" : NULL), 0);
        return;
    }

    /* Left Bento Telemetry Card */
    RECT left = { shell.left + 14, shell.top + 48, shell.left + 244, shell.bottom - 48 };
    row_surface(dc, left, style, 8, RGB(14, 18, 25), theme->border);
    RECT lh = { left.left + 14, left.top + 10, left.right - 14, left.top + 30 };
    text(dc, font_stat_label, L"LIVE STATUS", lh, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    const wchar_t *st_lbls[4] = {
        cheat_enabled[LIVE_STAMINA] ? L"Stamina: Infinite" : L"Stamina: Normal",
        cheat_enabled[LIVE_HEALTH] ? L"Damage: Blocked" : L"Damage: Normal",
        (career_state && career_state->longevity_enabled) ? L"Longevity: Protected" : L"Longevity: Normal",
        owner_player > 0 ? L"Controller: P1 Ready" : (has_owner ? L"Controller: Ready" : L"Controller: Waiting")
    };
    for (int k = 0; k < 4; ++k) {
        RECT sr = { left.left + 12, left.top + 38 + k * 38, left.right - 12, left.top + 68 + k * 38 };
        int on = (k == 0 && cheat_enabled[LIVE_STAMINA]) || (k == 1 && cheat_enabled[LIVE_HEALTH]) || (k == 2 && career_state && career_state->longevity_enabled);
        row_surface(dc, sr, style, 6, on ? RGB(18, 42, 28) : RGB(20, 24, 34), on ? RGB(46, 130, 78) : theme->border);
        text(dc, font_small, st_lbls[k], sr, on ? RGB(120, 240, 160) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    if (career_state && career_state->ready) {
        wchar_t funds[64]; swprintf(funds, 64, L"$%lu · %lu SP", (unsigned long)career_state->balance[0], (unsigned long)career_state->balance[1]);
        RECT fr = { left.left + 12, left.bottom - 42, left.right - 12, left.bottom - 12 };
        row_surface(dc, fr, style, 6, RGB(22, 28, 40), theme->accent);
        text(dc, font_small, funds, fr, RGB(255, 255, 255), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    RECT right = { left.right + 12, shell.top + 48, shell.right - 14, shell.bottom - 48 };
    draw_modern_tab_rows_ex(dc, right, right.top + 4, 38, 6, 1, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    RECT foot = { shell.left + 14, shell.bottom - 40, shell.right - 14, shell.bottom - 8 };
    draw_modern_footer(dc, foot, state, theme, style, ps, message && message[0] ? message : (conflict ? L"Game Bar active" : NULL), 0);
}

static void draw_dynamic_pill_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const CareerSnapshot *career_state, int conflict, int owner_player, int has_owner, const wchar_t *message, const int *cheat_states, const int *cheat_enabled, int ko_state) {
    int ps = menu_display_icons(state);
    const wchar_t *tabs[] = { L"Quick", L"Lobby", L"Cheats", L"Photo", L"Settings" };
    const wchar_t *headers[] = { L"QUICK ACTIONS & FAVORITES", L"PARSECTAGON LOBBY", L"CHEATS & CAREER LAB", L"PHOTO & CAMERA", L"OVERLAY SETTINGS" };

    /* Top-Center Dynamic Island Pill */
    int pill_w = r.right - 40;
    if (pill_w > 900) pill_w = 900;
    int pill_left = (r.right - pill_w) / 2;
    RECT pill = { pill_left, 4, pill_left + pill_w, 50 };
    row_surface(dc, pill, 3, 23, theme->surface, theme->border);

    /* Crimson live dot + Brand */
    HBRUSH dotb = CreateSolidBrush(theme->accent);
    HPEN dotp = CreatePen(PS_SOLID, 1, theme->accent);
    HGDIOBJ ob = SelectObject(dc, dotb), op = SelectObject(dc, dotp);
    Ellipse(dc, pill.left + 16, pill.top + 18, pill.left + 26, pill.top + 28);
    SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(dotb); DeleteObject(dotp);
    RECT bn = { pill.left + 32, pill.top, pill.left + 160, pill.bottom };
    text(dc, font_stat_label, L"PARSECTAGON", bn, RGB(255, 255, 255), DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    int visible_tabs = 3 + UFC6_ENABLE_LOBBY + UFC6_ENABLE_PHOTO;
    int tab_w = 94, tab_gap = 6;
    int total_tw = visible_tabs * tab_w + (visible_tabs - 1) * tab_gap;
    int tab_x = (pill.left + pill.right - total_tw) / 2;
    controller_artwork_draw(dc, tab_x - 32, pill.top + 12, 26, 22, PAD_LB, ps);
    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tb = { tab_x + slot * (tab_w + tab_gap), pill.top + 9, tab_x + (slot + 1) * tab_w + slot * tab_gap, pill.bottom - 9 };
        int act = (t == state->topbar_tab);
        if (act) row_surface(dc, tb, 3, 14, theme->accent, theme->focus_border);
        text(dc, font_small, tabs[t], tb, act ? RGB(255, 255, 255) : theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ++slot;
    }
    controller_artwork_draw(dc, tab_x + total_tw + 6, pill.top + 12, 26, 22, PAD_RB, ps);

    /* Right status chip inside pill */
    wchar_t chip[32];
    if (cheat_enabled[LIVE_STAMINA]) wcscpy(chip, L"STAM ∞");
    else if (career_state && career_state->ready) swprintf(chip, 32, L"%lu SP", (unsigned long)career_state->balance[1]);
    else if (owner_player > 0) swprintf(chip, 32, L"P%d", owner_player);
    else wcscpy(chip, has_owner ? L"P1" : L"LIVE");
    RECT cr = { pill.right - 92, pill.top + 10, pill.right - 14, pill.bottom - 10 };
    row_surface(dc, cr, 3, 12, RGB(18, 42, 28), RGB(46, 130, 78));
    text(dc, font_small, chip, cr, RGB(120, 240, 160), DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    /* Expanded Rounded Glass Drawer below Pill */
    RECT drawer = { 16, 58, r.right - 16, r.bottom - 8 };
    row_surface(dc, drawer, 3, 18, theme->surface, theme->border);
    if (state->topbar_tab == TOPBAR_CHEATS) {
        draw_inline_cheats_body(dc, drawer, drawer.top + 10, state, bindings, theme, career_state, cheat_states, cheat_enabled, ko_state, 3, 1);
    } else if (state->topbar_tab == TOPBAR_SETTINGS) {
        draw_inline_settings_body(dc, drawer, drawer.top + 10, state, bindings, theme, conflict, 3, 1);
    } else if (state->topbar_tab == TOPBAR_PHOTO) {
        draw_modern_tab_rows_ex(dc, drawer, drawer.top + 10, 40, 7, 2, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    } else {
        RECT dh = { drawer.left + 18, drawer.top + 10, drawer.right - 180, drawer.top + 34 };
        text(dc, font_stat_label, headers[state->topbar_tab], dh, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        if (career_state && career_state->ready) {
            wchar_t funds[64]; swprintf(funds, 64, L"Career: $%lu · %lu SP", (unsigned long)career_state->balance[0], (unsigned long)career_state->balance[1]);
            RECT fr = { drawer.right - 260, drawer.top + 10, drawer.right - 18, drawer.top + 34 };
            text(dc, font_small, funds, fr, RGB(120, 240, 160), DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        }
        draw_modern_tab_rows_ex(dc, drawer, drawer.top + 38, 40, 7, 2, state, bindings, theme, cheat_states, cheat_enabled, ko_state);
    }
    RECT foot = { drawer.left + 14, drawer.bottom - 36, drawer.right - 14, drawer.bottom - 8 };
    draw_modern_footer(dc, foot, state, theme, 3, ps, message && message[0] ? message : (conflict ? L"Game Bar active" : NULL), 0);
}

static void draw_topbar_menu(HDC dc, RECT r, const MenuState *state, const OverlayPreferences *bindings, const OverlayTheme *theme, const CareerSnapshot *career_state, const LobbySnapshot *lobby, const int *cheat_states, const int *cheat_enabled, int ko_state, int conflict, int owner_player, int has_owner, const wchar_t *message){
    (void)lobby;(void)cheat_states;
    if (state->layout_style == LAYOUT_APEX_DROP) { draw_apex_drop_menu(dc, r, state, bindings, theme, career_state, conflict, owner_player, has_owner, message, cheat_states, cheat_enabled, ko_state); return; }
    if (state->layout_style == LAYOUT_CORNER_FLYOUT) { draw_corner_flyout_menu(dc, r, state, bindings, theme, career_state, conflict, message, cheat_states, cheat_enabled, ko_state); return; }
    if (state->layout_style == LAYOUT_TOP_BENTO) { draw_top_bento_menu(dc, r, state, bindings, theme, career_state, conflict, owner_player, has_owner, message, cheat_states, cheat_enabled, ko_state); return; }
    if (state->layout_style == LAYOUT_DYNAMIC_PILL) { draw_dynamic_pill_menu(dc, r, state, bindings, theme, career_state, conflict, owner_player, has_owner, message, cheat_states, cheat_enabled, ko_state); return; }
    if (state->layout_style == LAYOUT_SIDEBLADE) { draw_sideblade_menu(dc, r, state, bindings, theme, conflict, owner_player, has_owner, message, cheat_states, cheat_enabled, ko_state); return; }
    if (state->layout_style == LAYOUT_BOTTOMDOCK) { draw_bottomdock_menu(dc, r, state, bindings, theme, conflict, owner_player, has_owner, message, cheat_states, cheat_enabled, ko_state); return; }
    if (state->layout_style == LAYOUT_BENTO) { draw_bento_menu(dc, r, state, bindings, theme, conflict, owner_player, has_owner, message, cheat_states, cheat_enabled, ko_state); return; }
    if (state->layout_style == LAYOUT_BROADCAST) { draw_broadcast_menu(dc, r, state, bindings, theme, conflict, message, cheat_states, cheat_enabled, ko_state); return; }
    if (state->layout_style == LAYOUT_OCTAGON) { draw_octagon_menu(dc, r, state, bindings, theme, conflict, message, cheat_states, cheat_enabled, ko_state); return; }
    int is_island = state->layout_style == LAYOUT_ISLAND;
    int ps = menu_display_icons(state);
    int style = bindings->box_style;
    COLORREF bg_color = bindings->backdrop_style == BACKDROP_OPAQUE ? theme->background : RGB(8, 10, 14);
    HBRUSH bg = CreateSolidBrush(bg_color);
    FillRect(dc, &r, bg);
    DeleteObject(bg);

    int bar_width = is_island ? 740 : 960;
    int bar_left = (r.right - bar_width) / 2;
    int bar_right = bar_left + bar_width;
    RECT bar = { bar_left, 12, bar_right, 62 };
    row_surface(dc, bar, style, style == 3 ? 25 : 8, theme->surface, theme->border);

    lobby_brand_mark_draw(dc, bar.left + 14, bar.top + 13);
    RECT brand_name = { bar.left + 44, bar.top + 7, bar.left + 190, bar.bottom - 7 };
    text(dc, font_stat_label, L"PARSECTAGON", brand_name, theme->accent, DT_LEFT | DT_TOP | DT_SINGLELINE);
    RECT brand_sub = { bar.left + 44, bar.top + 20, bar.left + 190, bar.bottom - 6 };
    text(dc, font_small, OVERLAY_BRAND_SUB, brand_sub, theme->text, DT_LEFT | DT_TOP | DT_SINGLELINE);

    int visible_tabs = 3 + UFC6_ENABLE_LOBBY + UFC6_ENABLE_PHOTO;
    const wchar_t *tab_names[] = { L"Quick ▾", L"Lobby ▾", L"Cheats ▾", L"Photo ▾", L"Settings ▾" };
    int tab_start_x = bar.left + (is_island ? 202 : 210);
    int tab_w = is_island ? 80 : 98;
    controller_artwork_draw(dc, tab_start_x - 36, bar.top + 13, 30, 24, PAD_LB, ps);

    for (int t = 0, slot = 0; t < TOPBAR_COUNT; ++t) {
        if ((!UFC6_ENABLE_LOBBY && t == TOPBAR_LOBBY) || (!UFC6_ENABLE_PHOTO && t == TOPBAR_PHOTO)) continue;
        RECT tab_box = { tab_start_x + slot * (tab_w + 4), bar.top + 11, tab_start_x + (slot + 1) * tab_w + slot * 4, bar.bottom - 11 };
        int active = (t == state->topbar_tab);
        if (active) {
            row_surface(dc, tab_box, style, style == 3 ? 14 : 5, theme->accent, theme->focus_border);
            text(dc, font_small, tab_names[t], tab_box, RGB(255, 255, 255), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        } else {
            text(dc, font_small, tab_names[t], tab_box, theme->muted, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        ++slot;
    }

    int rb_x = tab_start_x + visible_tabs * (tab_w + 4) + 6;
    controller_artwork_draw(dc, rb_x, bar.top + 13, 30, 24, PAD_RB, ps);

    wchar_t owner_label[64];
    if (owner_player > 0) swprintf(owner_label, 64, L"P%d 🎮", owner_player);
    else wcscpy(owner_label, has_owner ? L"P1 🎮" : L"Waiting 🎮");
    if (!is_island) {
        RECT owner_box = { bar.right - 180, bar.top + 12, bar.right - 90, bar.bottom - 12 };
        row_surface(dc, owner_box, style, style == 3 ? 12 : 5, RGB(18, 42, 28), RGB(40, 110, 60));
        text(dc, font_small, owner_label, owner_box, RGB(120, 240, 160), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    int flyout_w = is_island ? 600 : 680;
    int flyout_left = (r.right - flyout_w) / 2;
    int flyout_right = flyout_left + flyout_w;
    int item_count = topbar_tab_rows_for(state);
    int item_h = item_count > 8 ? 28 : (item_count > 6 ? 34 : 42);
    int row_gap = item_count > 8 ? 4 : (item_count > 6 ? 5 : 8);
    if(state->topbar_tab==TOPBAR_PHOTO&&item_h<40)item_h=40;
    int header_h = 40;
    int flyout_h = header_h + item_count * (item_h + row_gap) + 14 + (state->topbar_tab==TOPBAR_PHOTO?40:0);
    RECT flyout = { flyout_left, 74, flyout_right, 74 + flyout_h };
    row_surface(dc, flyout, style, style == 3 ? 20 : 10, theme->surface, theme->border);

    const wchar_t *flyout_headers[] = {
        L"QUICK ACTIONS & FAVORITES",
        L"PARSECTAGON ONLINE MATCHMAKING",
        L"LIVE CHEATS & SPARRING LAB",
        L"PHOTO MODE & CAMERA CONTROLS",
        L"OVERLAY APPEARANCE & SYSTEM"
    };
    RECT header_text = { flyout.left + 24, flyout.top + 10, flyout.right - 24, flyout.top + 34 };
    text(dc, font_stat_label, flyout_headers[state->topbar_tab], header_text, theme->accent, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    RECT header_hint = { flyout.left + 24, flyout.top + 10, flyout.right - 24, flyout.top + 34 };
    text(dc, font_small, conflict ? L"Game Bar active" : L"D-Pad / Stick Navigate", header_hint, conflict ? RGB(255, 196, 94) : theme->muted, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    int start_y = flyout.top + header_h;
    if(state->topbar_tab==TOPBAR_PHOTO){
        static const wchar_t *const tabs[]={L"Photo Mode",L"FPV Camera"};
        RECT subbar={flyout.left+14,start_y,flyout.right-14,start_y+30};
        draw_inline_subtabs(dc,subbar,tabs,2,state->photo_subtab==1,style,style==3,theme,ps);
        start_y+=40;
    }
    for (int i = 0; i < item_count; ++i) {
        int y = start_y + i * (item_h + row_gap);
        RECT row_rect = { flyout.left + 16, y, flyout.right - 16, y + item_h };
        int focused = (i == state->selection);
        COLORREF fill = focused ? theme->focus : RGB(14, 18, 25);
        COLORREF stroke = focused ? theme->focus_border : theme->border;
        row_surface(dc, row_rect, style, style == 3 ? 14 : 6, fill, stroke);

        RECT label_rect = { row_rect.left + 18, row_rect.top, row_rect.right - 180, row_rect.bottom };
        RECT control_rect = { row_rect.right - 170, row_rect.top + 6, row_rect.right - 14, row_rect.bottom - 6 };

        if (state->topbar_tab == TOPBAR_QUICK) {
            if (i < 5) {
                const wchar_t *act_items[] = { L"Resume game", L"Take screenshot", L"Restart game...", L"Quit game...", L"Post-fight report..." };
                text(dc, font_main, act_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                if (i == 0) value_chip(dc, control_rect, L"Back to Octagon", focused, 0);
                else if (i == 1) value_chip(dc, control_rect, L"Save PNG", focused, 0);
                else if (i == 2) value_chip(dc, control_rect, L"Confirm", focused, 0);
                else if (i == 3) value_chip(dc, control_rect, L"Confirm", focused, 0);
                else if (i == 4) value_chip(dc, control_rect, L"View", focused, 0);
            } else {
                draw_favorite_tab_row(dc, label_rect, control_rect, i - 5, focused, state, theme, cheat_states, cheat_enabled, ko_state);
            }
        } else if (state->topbar_tab == TOPBAR_LOBBY) {
            const wchar_t *lob_items[] = { L"Parsectagon Lobby Home", L"Browse fight rooms", L"Parsec Stream Quality Presets", L"Host a fight room" };
            text(dc, font_main, lob_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            if (i == 0) value_chip(dc, control_rect, L"Lobby Home", focused, 0);
            else if (i == 1) value_chip(dc, control_rect, L"Browse Rooms", focused, 0);
            else if (i == 2) value_chip(dc, control_rect, L"Presets", focused, 0);
            else if (i == 3) value_chip(dc, control_rect, L"Host Fight", focused, 0);
        } else if (state->topbar_tab == TOPBAR_CHEATS) {
            const wchar_t *cht_items[] = { L"Player 1 Infinite Stamina", L"Player 1 No Damage", L"Next Hit KO (25s)", L"Career & Fighter Cheats...", L"Savegame backups..." };
            text(dc, font_main, cht_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            if (i == 0 || i == 1) {
                int which = i == 0 ? LIVE_STAMINA : LIVE_HEALTH;
                if (cheat_states[which] == LIVE_LAUNCHER) value_chip(dc, control_rect, L"PORTHEON", focused, 0);
                else if (cheat_states[which] == LIVE_GAME) value_chip(dc, control_rect, L"Game setting", focused, 0);
                else if (cheat_states[which] == LIVE_WAIT && cheat_enabled[which]) value_chip(dc, control_rect, L"Pending", focused, 0);
                else toggle_switch(dc, control_rect, cheat_enabled[which], focused);
            }
            else if (i == 2) toggle_switch(dc, control_rect, ko_state == 1, focused);
            else if (i == 3 || i == 4) value_chip(dc, control_rect, L"Open", focused, 0);
        } else if (state->topbar_tab == TOPBAR_PHOTO) {
            int photo_item=topbar_photo_item(state,i);
            const wchar_t *pht_items[] = { L"📷  Enter Freecam Photo Mode", L"❄  Freeze Fight Action", L"🎨  Visual Effects & Filters...", L"🏷  Custom Watermark & Brand...", L"👁  FPV / POV Camera (Beta)", L"⚡  FPV Auto-Trigger", L"👤  FPV Hide Player Head", L"↕  FPV Pitch Angle", L"📏  FPV Eye Height", L"↔  FPV Forward / Back", L"🔭  FPV Field of View", L"🤼  FPV Grapple Auto-Exit", L"🖼  Photo HUD Style", L"🖥  FPV HUD Position", L"💎  HUD Glass Opacity", L"🎥  FPV Head Feel", L"🏟  FPV Show Cage" };
            static const wchar_t *fpv_names[] = { L"Off", L"Fighter 1", L"Fighter 2", L"Ref-Cam", L"Ringside" };
            static const wchar_t *auto_names[] = { L"Off (Manual)", L"Replays Only", L"Live Fight", L"Fight + Replays" };
            static const wchar_t *photo_hud_names[] = { L"Glass Right", L"Glass Bottom-R", L"Glass Left", L"Bottom Pill", L"Classic" };
            static const wchar_t *fpv_hud_names[] = { L"Right", L"Bottom Right", L"Left", L"Bottom Left" };
            static const wchar_t *feel_names[] = { L"Gimbal", L"Natural", L"Helmet Cam" };
            wchar_t tune_buf[32];
            int fov_v = (state->fpv_fov_deg >= 60 && state->fpv_fov_deg <= 110) ? state->fpv_fov_deg : 90;
            int grp_v = (state->fpv_grapple_cm < 0) ? 0 : (state->fpv_grapple_cm == 0 ? 65 : state->fpv_grapple_cm);
            text(dc, font_main, pht_items[photo_item], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            if (photo_item == 0) toggle_switch(dc, control_rect, state->photo_active, focused);
            else if (photo_item == 1) toggle_switch(dc, control_rect, state->photo_frozen, focused);
            else if (photo_item == 2) value_chip(dc, control_rect, L"10 FX Sliders", focused, 0);
            else if (photo_item == 3) value_chip(dc, control_rect, L"PORTHEON ID", focused, 0);
            else if (photo_item == 4) value_chip(dc, control_rect, fpv_names[(state->fpv_mode >= 0 && state->fpv_mode < 5) ? state->fpv_mode : 0], focused, 1);
            else if (photo_item == 5) value_chip(dc, control_rect, auto_names[state->fpv_auto_trigger & 3], focused, 1);
            else if (photo_item == 6) toggle_switch(dc, control_rect, state->fpv_hide_head != 0, focused);
            else if (photo_item == 7) { swprintf(tune_buf, 32, L"%+d\x00B0", state->fpv_pitch_deg); value_chip(dc, control_rect, tune_buf, focused, 1); }
            else if (photo_item == 8) { swprintf(tune_buf, 32, L"%+.2f m", state->fpv_height_offset_cm * 0.01f); value_chip(dc, control_rect, tune_buf, focused, 1); }
            else if (photo_item == 9) { swprintf(tune_buf, 32, L"%+.2f m", 0.24f + state->fpv_fwd_offset_cm * 0.01f); value_chip(dc, control_rect, tune_buf, focused, 1); }
            else if (photo_item == 10) { swprintf(tune_buf, 32, L"%d\x00B0", fov_v); value_chip(dc, control_rect, tune_buf, focused, 1); }
            else if (photo_item == 11) { if (grp_v == 0) value_chip(dc, control_rect, L"Off", focused, 1); else { swprintf(tune_buf, 32, L"%.2f m", grp_v * 0.01f); value_chip(dc, control_rect, tune_buf, focused, 1); } }
            else if (photo_item == 12) value_chip(dc, control_rect, photo_hud_names[(state->photo_hud_style >= 0 && state->photo_hud_style < 5) ? state->photo_hud_style : 0], focused, 1);
            else if (photo_item == 13) value_chip(dc, control_rect, fpv_hud_names[(state->fpv_hud_style >= 0 && state->fpv_hud_style < 4) ? state->fpv_hud_style : 0], focused, 1);
            else if (photo_item == 15) value_chip(dc, control_rect, feel_names[(state->fpv_head_feel >= 0 && state->fpv_head_feel < 3) ? state->fpv_head_feel : 0], focused, 1);
            else if (photo_item == 16) toggle_switch(dc, control_rect, state->fpv_show_cage != 0, focused);
            else if (photo_item == 14) { swprintf(tune_buf, 32, L"%d%%", menu_hud_opacity(state)); value_chip(dc, control_rect, tune_buf, focused, 1); }
        } else if (state->topbar_tab == TOPBAR_SETTINGS) {
            const wchar_t *sett_items[] = { L"Layout", L"Appearance & theme...", L"Controls & keybinds...", L"All settings..." };
            text(dc, font_main, sett_items[i], label_rect, focused ? RGB(255, 255, 255) : theme->text, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            if (i == 0) value_chip(dc, control_rect, layout_style_names[state->layout_style], focused, 1);
            else if (i == 1) value_chip(dc, control_rect, theme_choices[bindings->theme_choice], focused, 0);
            else if (i == 2) value_chip(dc, control_rect, L"Keybinds", focused, 0);
            else if (i == 3) value_chip(dc, control_rect, L"Open", focused, 0);
        }
    }

    int foot_y = flyout.bottom + 10;
    RECT footer = { flyout_left, foot_y, flyout_right, foot_y + 36 };
    row_surface(dc, footer, style, style == 3 ? 18 : 6, theme->surface, theme->border);

    controller_artwork_draw(dc, footer.left + 16, footer.top + 7, 22, 22, 0, ps);
    RECT nav_r = { footer.left + 44, footer.top, footer.left + 114, footer.bottom };
    text(dc, font_small, L"Navigate", nav_r, theme->muted, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    controller_artwork_draw(dc, footer.left + 124, footer.top + 7, 22, 22, PAD_A, ps);
    RECT a_r = { footer.left + 151, footer.top, footer.left + 214, footer.bottom };
    text(dc, font_small, L"Confirm", a_r, theme->muted, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    controller_artwork_draw(dc, footer.left + 224, footer.top + 7, 22, 22, PAD_B, ps);
    RECT b_r = { footer.left + 251, footer.top, footer.left + 306, footer.bottom };
    text(dc, font_small, L"Close", b_r, theme->muted, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    controller_artwork_draw(dc, footer.left + 318, footer.top + 9, 22, 18, PAD_LB, ps);
    controller_artwork_draw(dc, footer.left + 345, footer.top + 9, 22, 18, PAD_RB, ps);
    RECT tab_hint_r = { footer.left + 373, footer.top, footer.left + 418, footer.bottom };
    text(dc, font_small, L"Tabs", tab_hint_r, theme->muted, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    if (!is_island || (message && message[0])) {
        RECT preset_hint = { footer.left + 450, footer.top, footer.right - 16, footer.bottom };
        wchar_t status_buf[128];
        if (message && message[0]) lstrcpynW(status_buf, message, 128);
        else swprintf(status_buf, 128, L"Preset: %ls", master_preset_names[state->master_preset]);
        text(dc, font_small, status_buf, preset_hint, theme->accent, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
}

