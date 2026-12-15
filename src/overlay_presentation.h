/* Part of quit_menu.c, which includes this file once and owns the shared state.
   What is on screen now: visibility, size, position, blending and the pixel renderer. */
static uint32_t photo_help_top(uint32_t height){uint32_t top=height*18/100;if(top<24)top=24;if(height>32&&top>height-32)top=height-32;return top;}
static int photo_help_visible(void){return !menu.visible&&menu.photo_active&&!menu.photo_help_hidden&&(test_mode||photo_mode_blocks_input());}
static int fpv_hud_visible(void){return !menu.visible&&!photo_help_visible()&&menu.fpv_hud_pin&&photo_mode_fpv_active();}
static int hud_preview_photo(void){return menu.visible&&menu.hud_preview_mode==1;}
static int hud_preview_fpv(void){return menu.visible&&menu.hud_preview_mode==2;}
static int photo_replay_bar_mode(void){
#ifdef UFC4_OVERLAY
    return menu.photo_panel_page==3;
#else
    return 0;
#endif
}
static int notification_visible(void){return !menu.visible&&!screenshot_capturing()&&GetTickCount64()<toast_until&&status_text[0];}
#ifdef QUIT_MENU_TEST
__declspec(dllexport) void MenuTestEffects(const PhotoEffects *p,int active){EnterCriticalSection(&lock);if(p)menu.effects=*p;menu.photo_active=active;menu.photo_help_hidden=active==2?0:1;menu.visible=0;menu.draining=0;toast_until=0;test_photo_help_override=active;LeaveCriticalSection(&lock);}
#endif
#ifdef QUIT_MENU_TEST
__declspec(dllexport) int MenuTestPhotoPanel(uint32_t pad,unsigned keys){EnterCriticalSection(&lock);int save=photo_panel_controls(&menu,&pad,keys);int result=menu.photo_panel_page;if(save==PHOTO_PANEL_EFFECTS_CHANGED)action(MENU_PHOTO_EFFECTS_CHANGED);else if(save==PHOTO_PANEL_REPLAY_STEP_CHANGED)save_settings();LeaveCriticalSection(&lock);return result;}
#endif
__declspec(dllexport) BOOL Ufc6PhotoEffects(PhotoEffects *out){if(!out)return FALSE;EnterCriticalSection(&lock);*out=menu.effects;int active=menu.photo_active&&(test_mode||foreground());LeaveCriticalSection(&lock);return active;}
#include "photo_watermark_raster.h"
__declspec(dllexport) uint32_t Ufc6PhotoWatermark(void *out,uint32_t capacity){EnterCriticalSection(&lock);uint32_t result=photo_watermark_raster(&menu.effects,out,capacity);LeaveCriticalSection(&lock);return result;}
static BOOL compute_blend(void){
    EnterCriticalSection(&lock);
    int help=photo_help_visible()||hud_preview_photo(),fpv_hud=fpv_hud_visible()||hud_preview_fpv(),toast=notification_visible()&&!help&&!fpv_hud;
    int blend=0;
    if(menu.visible&&!help&&!fpv_hud&&!toast&&!menu.online_takeover)blend=2;
    else if(help||fpv_hud||(menu.visible&&(menu.online_takeover||preferences.backdrop_style==BACKDROP_GLASS)))blend=1;
    LeaveCriticalSection(&lock);
    return blend;
}
static BOOL compute_scrim(int *mode,float *rgba){
    EnterCriticalSection(&lock);
    int preview=menu.visible&&menu.hud_preview_mode>0;
    int m=preferences.scrim_mode,op=preferences.scrim_opacity,pr=preferences.scrim_preset;
    LeaveCriticalSection(&lock);
    if(preview)return 0;
    if(m<0||m>2)m=1;
    if(op<0||op>85)op=20;
    if(pr<0||pr>4)pr=0;
    if(mode)*mode=m;
    if(rgba){rgba[0]=(float)pr+(m==2?10.f:0.f);rgba[1]=0.f;rgba[2]=0.f;rgba[3]=(float)op/100.f;}
    return m>0&&op>0;
}
__declspec(dllexport) BOOL Ufc6OverlayTakeover(void){EnterCriticalSection(&lock);int is_lobby=menu.page==PAGE_LOBBY||menu.page==PAGE_LOBBY_HOME||menu.page==PAGE_LOBBY_ACCOUNT||menu.page==PAGE_STREAM_PRESETS||menu.page==PAGE_HOST_FIGHT;int active=menu.visible&&menu.online_takeover&&is_lobby;LeaveCriticalSection(&lock);return active;}
static void compute_position(uint32_t viewport_width,uint32_t viewport_height,uint32_t *x,uint32_t *y){
    EnterCriticalSection(&lock);int prev_p=hud_preview_photo(),prev_f=hud_preview_fpv(),help=photo_help_visible()||prev_p,fpv_hud=fpv_hud_visible()||prev_f,replay_bar=help&&!prev_p&&photo_replay_bar_mode(),toast=notification_visible()&&!help&&!fpv_hud,takeover=menu.visible&&menu.online_takeover;uint32_t width=render_width,height=render_height;
    uint32_t header=viewport_height*115/1440;if(header<72)header=72;
    uint32_t centered_x=viewport_width>width?(viewport_width-width)/2:0;
    uint32_t left_x=viewport_width>width+24?24:0;
    uint32_t right_x=viewport_width>width+24?viewport_width-width-24:0;
    uint32_t centered_y=viewport_height>height?(viewport_height-height)/2:0;
    uint32_t bottom_y=viewport_height>height+24?viewport_height-height-24:0;
    uint32_t bottom_guard=viewport_height*14/100;if(bottom_guard<110)bottom_guard=110;
    uint32_t bottom_safe_y=viewport_height>height+bottom_guard?viewport_height-height-bottom_guard:bottom_y;
    if(fpv_hud){
        int fpos=(menu.fpv_hud_style>=0&&menu.fpv_hud_style<4)?menu.fpv_hud_style:0;
        if(fpos==1){*x=right_x;*y=bottom_y;}
        else if(fpos==2){*x=left_x;*y=photo_help_top(viewport_height);}
        else if(fpos==3){*x=left_x;*y=bottom_y;}
        else{*x=right_x;*y=photo_help_top(viewport_height);}
        LeaveCriticalSection(&lock);
        return;
    }
    if(help&&!replay_bar){
        int pstyle=menu.photo_hud_style;
        if(!prev_p&&menu.photo_panel_page!=0&&pstyle!=3&&pstyle!=4){*x=right_x;*y=photo_help_top(viewport_height);}
        else if(pstyle==1){*x=right_x;*y=bottom_y;}
        else if(pstyle==2){*x=left_x;*y=photo_help_top(viewport_height);}
        else if(pstyle==3){*x=centered_x;*y=bottom_safe_y;}
        else if(pstyle==4){*x=left_x;*y=photo_help_top(viewport_height);}
        else{*x=right_x;*y=photo_help_top(viewport_height);}
        LeaveCriticalSection(&lock);
        return;
    }
    int top_sub = menu_modern_settings_page(&menu) && menu_is_top_edge_layout(&menu);
    int left_dock=((help&&!replay_bar)||(!help&&!toast&&menu.page==PAGE_MAIN&&(menu.layout_style==LAYOUT_SIDEBLADE||menu.layout_style==LAYOUT_BROADCAST)));
    int right_dock=(!help&&!toast&&(menu.page==PAGE_MAIN||top_sub)&&menu.layout_style==LAYOUT_CORNER_FLYOUT&&menu.page!=PAGE_FIGHTER_STATS);
    *x=left_dock?left_x:(right_dock||toast)?right_x:centered_x;
    uint32_t main_y=(menu.layout_style==LAYOUT_TOPBAR||menu.layout_style==LAYOUT_ISLAND||menu_is_top_edge_layout(&menu))?14:(menu.layout_style==LAYOUT_BOTTOMDOCK||menu.layout_style==LAYOUT_BROADCAST)?bottom_y:centered_y;
    *y=replay_bar?bottom_y:help?photo_help_top(viewport_height):toast?24:((menu.page==PAGE_MAIN&&menu.layout_style!=LAYOUT_CLASSIC)||top_sub?main_y:takeover&&viewport_height>header+height+12?header+12:centered_y);LeaveCriticalSection(&lock);
}
static void draw_notification(HDC dc,RECT r){
    wchar_t message[120];int box_style=0;
    EnterCriticalSection(&lock);paint_theme=current_theme;box_style=preferences.box_style;frame_font_index=(preferences.font_size-16)/2;lstrcpynW(message,status_text,120);LeaveCriticalSection(&lock);
    HBRUSH brush=CreateSolidBrush(paint_theme.background);FillRect(dc,&r,brush);DeleteObject(brush);SetBkMode(dc,TRANSPARENT);
    RECT card={2,2,r.right-2,r.bottom-2};
    row_surface(dc,card,box_style,box_style==3?14:8,paint_theme.surface,paint_theme.border);
    RECT edge={card.left+4,card.top+8,card.left+8,card.bottom-8};brush=CreateSolidBrush(paint_theme.accent);FillRect(dc,&edge,brush);DeleteObject(brush);
    RECT label={card.left+18,card.top+8,card.right-14,card.bottom-8};
    text(dc,wcslen(message)>48?font_small:font_main,message,label,paint_theme.text,DT_LEFT|DT_VCENTER|DT_WORDBREAK);
}
static void compute_extent(uint32_t viewport_width,uint32_t viewport_height,uint32_t *width,uint32_t *height) {
    EnterCriticalSection(&lock);
    if(menu.visible&&menu.online_takeover&&viewport_width>160)
        menu.lobby_columns=lobby_columns_for_viewport(viewport_width);
    overlay_extent_for_canvas(menu_scale(&menu),menu_canvas_width(&menu),menu_canvas_height(&menu),viewport_width,viewport_height,width,height);
    if(menu.visible&&menu.online_takeover&&viewport_width>160&&viewport_height>160){
        uint32_t header=viewport_height*115/1440;if(header<72)header=72;
        uint32_t target_width=viewport_width*96/100,max_height=viewport_height-header-24;
        if(target_width>viewport_width-32)target_width=viewport_width-32;
        uint32_t logical_width=menu_canvas_width(&menu),logical_height=menu_canvas_height(&menu);
        uint32_t target_height=(uint32_t)((uint64_t)target_width*logical_height/logical_width);
        if(target_height>max_height){target_width=(uint32_t)((uint64_t)target_width*max_height/target_height);target_height=max_height;}
        *width=target_width;*height=target_height;
    }
    int prev_p=hud_preview_photo(),prev_f=hud_preview_fpv(),help=photo_help_visible()||prev_p,fpv_hud=fpv_hud_visible()||prev_f;
    if((help||fpv_hud||notification_visible())&&viewport_width>32&&viewport_height>32){
        int replay_bar=help&&!prev_p&&photo_replay_bar_mode();
        uint32_t lw=460,lh=92;
        if(help){
            if(replay_bar){lw=REPLAY_BAR_WIDTH;lh=REPLAY_BAR_HEIGHT;}
            else hud_canvas_size_for_style(0,menu.photo_hud_style,0,prev_p?0:menu.photo_panel_page,prev_p,&lw,&lh);
        }else if(fpv_hud){
            hud_canvas_size_for_style(1,menu.fpv_hud_style,prev_f?0:menu.fpv_hud_ghost,0,prev_f,&lw,&lh);
        }
        uint32_t w=lw*(uint32_t)menu_scale(&menu)/100,h=lh*(uint32_t)menu_scale(&menu)/100;
        if(w>viewport_width-32){h=(uint32_t)((uint64_t)h*(viewport_width-32)/w);w=viewport_width-32;}
        int side_docked=(help&&!replay_bar&&(menu.photo_hud_style>=3||(!prev_p&&menu.photo_panel_page!=0)))||(fpv_hud&&(prev_f||!menu.fpv_hud_ghost)&&menu.fpv_hud_style==4);
        uint32_t max_height=side_docked?(viewport_height-photo_help_top(viewport_height)-16):(viewport_height-32);
        if(h>max_height){w=(uint32_t)((uint64_t)w*max_height/h);h=max_height;}
        *width=w;*height=h;
    }
    render_width=*width;render_height=*height;
    LeaveCriticalSection(&lock);
}
static uint64_t raster_hash(uint64_t hash,const void *data,size_t length){
    const unsigned char *bytes=data;for(size_t i=0;i<length;++i){hash^=bytes[i];hash*=1099511628211ULL;}return hash;
}
static uint64_t menu_raster_signature(void){
    uint64_t hash=14695981039346656037ULL;
    EnterCriticalSection(&lock);
    hash=raster_hash(hash,&menu,sizeof(menu));hash=raster_hash(hash,&preferences,sizeof(preferences));hash=raster_hash(hash,&current_theme,sizeof(current_theme));hash=raster_hash(hash,&career,sizeof(career));
    if(menu.page==PAGE_LOBBY||menu.page==PAGE_LOBBY_HOME||menu.page==PAGE_LOBBY_ACCOUNT||menu.page==PAGE_STREAM_PRESETS||menu.page==PAGE_HOST_FIGHT){hash=raster_hash(hash,&lobby_view,sizeof(lobby_view));unsigned long long age_second=GetTickCount64()/1000;hash=raster_hash(hash,&age_second,sizeof(age_second));}
    LONG tuned[BLOOD_GROUP_COUNT];for(int g=0;g<BLOOD_GROUP_COUNT;++g)tuned[g]=InterlockedCompareExchange(&blood_gore_applied[g],0,0);hash=raster_hash(hash,tuned,sizeof(tuned));
    hash=raster_hash(hash,live_status,sizeof(live_status));hash=raster_hash(hash,live_enabled,sizeof(live_enabled));
    hash=raster_hash(hash,&latest_report,sizeof(latest_report));hash=raster_hash(hash,&ko_status,sizeof(ko_status));hash=raster_hash(hash,fight_report_last_status,(wcslen(fight_report_last_status)+1)*sizeof(wchar_t));
    int fpv_live=fpv_hud_visible(),capturing=screenshot_capturing();
    int owner[]={raw_navigation,raw_owner,menu_device,gamebar_conflict,settings_save_failed,!capturing&&GetTickCount64()<status_until,!capturing&&GetTickCount64()<toast_until,
        menu_device>=0&&devices[menu_device].used?native_player(&devices[menu_device]):0,fpv_live,capturing};
    hash=raster_hash(hash,owner,sizeof(owner));hash=raster_hash(hash,status_text,(wcslen(status_text)+1)*sizeof(wchar_t));
    hash=raster_hash(hash,last_screenshot_name,(wcslen(last_screenshot_name)+1)*sizeof(wchar_t));
    LeaveCriticalSection(&lock);
    if(fpv_live){
        float fp=0.f,fh=0.f,ff=0.f,fg=0.f;int ffov=90,fhh=1,fauto=0;
        photo_mode_fpv_get_tune(&fp,&fh,&ff,&ffov,&fg);
        photo_mode_fpv_get_extras(&fhh,&fauto);
        int fpv_ints[]={photo_mode_fpv_get(),photo_mode_fpv_eye_locked(),photo_mode_fpv_get_feel(),ffov,fhh,fauto};
        float fpv_flts[]={fp,fh,ff,fg};
        hash=raster_hash(hash,fpv_ints,sizeof(fpv_ints));
        hash=raster_hash(hash,fpv_flts,sizeof(fpv_flts));
    }
    wchar_t message[512];int state;
#ifdef QUIT_MENU_TEST
    if(test_mode){state=test_game_icons;message[0]=0;}else
#endif
    state=game_icons_status(message,512);
    hash=raster_hash(hash,&state,sizeof(state));hash=raster_hash(hash,message,(wcslen(message)+1)*sizeof(wchar_t));
    if(!test_mode){state=startup_assets_status(message,512);hash=raster_hash(hash,&state,sizeof(state));hash=raster_hash(hash,message,(wcslen(message)+1)*sizeof(wchar_t));}
    state=save_backups_state(message,512);
    hash=raster_hash(hash,&state,sizeof(state));hash=raster_hash(hash,message,(wcslen(message)+1)*sizeof(wchar_t));
    return hash;
}
static BOOL render_overlay_now(void *destination,uint32_t size) {
    EnterCriticalSection(&lock);
    int prev_p=hud_preview_photo(),prev_f=hud_preview_fpv();
    int help=photo_help_visible()||prev_p,fpv_hud=fpv_hud_visible()||prev_f,toast=notification_visible()&&!help&&!fpv_hud;
    int takeover=menu.visible&&menu.online_takeover&&game_window&&IsWindowVisible(game_window)&&!IsIconic(game_window);
    int visible=(menu.visible||toast||help||fpv_hud)&&(test_mode||foreground()||takeover)&&font_body!=NULL;
    uint32_t width=render_width,height=render_height;
    uint32_t canvas_width=menu_canvas_width(&menu),canvas_height=menu_canvas_height(&menu);
    int floating_alpha = menu.visible && !help && !fpv_hud && !toast && !takeover && menu.layout_style != LAYOUT_CLASSIC;
    int hud_style = fpv_hud ? menu.fpv_hud_style : menu.photo_hud_style;
    int hud_ghost = prev_f ? 0 : menu.fpv_hud_ghost;
    int hud_photo_page = prev_p ? 0 : menu.photo_panel_page;
    int hud_op = menu_hud_opacity(&menu);
    int glass_hud = fpv_hud || (help && (prev_p || !photo_replay_bar_mode()) && menu.photo_hud_style != 4 && (hud_photo_page == 0 || menu.photo_hud_style == 3));
    LeaveCriticalSection(&lock);
    if(!visible||!width||!height)return FALSE;
    if(!destination)return TRUE;
    size_t bytes=(size_t)width*height*4;
    if(size<bytes)return FALSE;
    /* Render vector geometry and TrueType glyphs at 2x the FINAL pixel size.
       Downsampling smooths outlines without magnifying a fixed bitmap. */
    static HDC dc,target;
    static HBITMAP bitmap,output;
    static HGDIOBJ original_bitmap,original_output;
    static void *pixels,*output_pixels;
    static uint32_t bitmap_width,bitmap_height;
    static uint64_t cached_signature;static int have_frame;
    uint64_t signature=menu_raster_signature();
    if(!dc||!target||bitmap_width!=width||bitmap_height!=height){
        have_frame=0;
        if(bitmap){SelectObject(dc,original_bitmap);DeleteObject(bitmap);bitmap=NULL;}
        if(output){SelectObject(target,original_output);DeleteObject(output);output=NULL;}
        if(!dc)dc=CreateCompatibleDC(NULL);
        if(!target)target=CreateCompatibleDC(NULL);
        BITMAPINFO info={0};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth=(LONG)(width*2);info.bmiHeader.biHeight=-(LONG)(height*2);
        info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
        if(dc)bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,NULL,0);
        info.bmiHeader.biWidth=(LONG)width;info.bmiHeader.biHeight=-(LONG)height;
        if(target)output=CreateDIBSection(target,&info,DIB_RGB_COLORS,&output_pixels,NULL,0);
        if(!dc||!target||!bitmap||!output){
            if(bitmap)DeleteObject(bitmap);if(output)DeleteObject(output);
            if(dc)DeleteDC(dc);if(target)DeleteDC(target);
            dc=NULL;target=NULL;bitmap=NULL;output=NULL;return FALSE;
        }
        original_bitmap=SelectObject(dc,bitmap);original_output=SelectObject(target,output);
        bitmap_width=width;bitmap_height=height;
    }
    if(have_frame&&cached_signature==signature){memcpy(destination,output_pixels,bytes);return TRUE;}
    uint32_t lw=canvas_width,lh=canvas_height;
    if(help){
        if(!prev_p&&photo_replay_bar_mode()){lw=REPLAY_BAR_WIDTH;lh=REPLAY_BAR_HEIGHT;}
        else hud_canvas_size_for_style(0,hud_style,0,hud_photo_page,prev_p,&lw,&lh);
    }else if(fpv_hud){
        hud_canvas_size_for_style(1,hud_style,hud_ghost,0,prev_f,&lw,&lh);
    }else if(toast){
        lw=420;lh=80;
    }
    SetMapMode(dc,MM_ANISOTROPIC);SetWindowExtEx(dc,(int)lw,(int)lh,NULL);
    SetViewportExtEx(dc,(int)width*2,(int)height*2,NULL);
    SetViewportOrgEx(dc, 0, 0, NULL);
    RECT r={0,0,(LONG)lw,(LONG)lh};
    if(help)draw_photo_help(dc,r);else if(fpv_hud)draw_fpv_hud(dc,r);else if(toast)draw_notification(dc,r);else draw_menu(dc,r);
    GdiFlush();
    SetMapMode(dc,MM_TEXT);SetMapMode(target,MM_TEXT);
    SetStretchBltMode(target,HALFTONE);SetBrushOrgEx(target,0,0,NULL);
    if(!StretchBlt(target,0,0,(int)width,(int)height,dc,0,0,(int)width*2,(int)height*2,SRCCOPY))return FALSE;
    GdiFlush();
    unsigned char *p=output_pixels;
    int bg_b=(int)GetBValue(paint_theme.background),bg_g=(int)GetGValue(paint_theme.background),bg_r=(int)GetRValue(paint_theme.background);
    int glass_a=hud_op*255/100;if(glass_a<50)glass_a=50;if(glass_a>240)glass_a=240;
    for(size_t i=0;i<bytes;i+=4){
        int delta=abs((int)p[i]-bg_b);int v=abs((int)p[i+1]-bg_g);if(v>delta)delta=v;v=abs((int)p[i+2]-bg_r);if(v>delta)delta=v;if(delta>80)delta=80;
        if(takeover)p[i+3]=255;
        else if(glass_hud){
            if(delta<=4)p[i+3]=0;
            else if(delta<=28)p[i+3]=(unsigned char)glass_a;
            else p[i+3]=(unsigned char)(glass_a+(255-glass_a)*(delta-28)/52);
        }
        else if(floating_alpha)p[i+3]=(delta<=4)?0:(unsigned char)(235+20*delta/80);
        else p[i+3]=(unsigned char)(help?184+71*delta/80:255);
    }
    memcpy(destination,output_pixels,bytes);cached_signature=signature;have_frame=1;
    return TRUE;
}
