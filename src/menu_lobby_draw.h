/* Part of quit_menu.c, which includes this file once and owns the shared state.
   Lobby pages: hit areas, artwork, room and fighter cards. */
static RECT lobby_item_rect(const MenuState *s,int index,int first){
    int top,height,columns=lobby_grid_columns(s);row_geometry(PAGE_LOBBY,index,first,s->lobby_room_count,columns,lobby_visible_rooms(s),s->online_takeover,&top,&height);
    int right=(int)menu_canvas_width(s)-36,span=right-36;
    if(index==0)return (RECT){right-194,top,right,top+height};
    if(index>=1&&index<=3){int left=36+(index-1)*(span+12)/3;return (RECT){left,top,index==3?right:left+(span-24)/3,top+height};}
    if(index>=s->lobby_room_count+4){int n=index-s->lobby_room_count-4,left=36+n*(span+10)/4;return (RECT){left,top,n==3?right:left+(span-30)/4,top+height};}
    int column=(index-first)%columns,gap=14,card_width=(span-gap*(columns-1))/columns,left=36+column*(card_width+gap);
    return (RECT){left,top,left+card_width,top+height};
}
static RECT lobby_home_item_rect(const MenuState *s,int index){
    int right=(int)menu_canvas_width(s)-36,span=right-36;
    if(index<4){
        int n=index/2;
        int top=n?488:214;
        int card_pad=28;
        int inner_left=36+card_pad;
        int inner_right=right-card_pad;
        int inner_span=inner_right-inner_left;
        int gap=20;
        int half=(inner_span-gap)/2;
        int left=inner_left+(index&1)*(half+gap);
        return (RECT){left,top+138,left+half,top+138+54};
    }
    int btn_gap=14,btn_w=(span-3*btn_gap)/4,col=index-4;
    int left=36+col*(btn_w+btn_gap);
    int width=(col==3)?(right-left):btn_w;
    return (RECT){left,822,left+width,872};
}
static RECT stream_presets_item_rect(const MenuState *s,int index){
    int right=(int)menu_canvas_width(s)-36;
    if(index<4){
        int top=210+index*122;
        return (RECT){36,top,right,top+104};
    }
    return (RECT){36,718,right,718+48};
}
static RECT host_fight_item_rect(const MenuState *s,int index){
    int right=(int)menu_canvas_width(s)-36;
    if(index<5){
        int top=200+index*82;
        return (RECT){36,top,right,top+70};
    }
    if(index==5)return (RECT){36,628,right,628+56};
    return (RECT){36,698,right,698+48};
}
static int lobby_item_visible(const MenuState *s,int index,int first){return index<=3||index>=s->lobby_room_count+4||(index>=first&&index<first+lobby_visible_rooms(s));}
/* The production menu is painted into the Vulkan frame, not the hidden HWND. */
static int lobby_hit_logical(int x,int y){
    if(!menu.visible||(menu.page!=PAGE_LOBBY&&menu.page!=PAGE_LOBBY_HOME&&menu.page!=PAGE_STREAM_PRESETS&&menu.page!=PAGE_HOST_FIGHT))return -1;
    if(menu.page==PAGE_LOBBY_HOME){for(int i=0;i<8;++i){RECT box=lobby_home_item_rect(&menu,i);if(x>=box.left&&x<box.right&&y>=box.top&&y<box.bottom)return i;}return -1;}
    if(menu.page==PAGE_STREAM_PRESETS){for(int i=0;i<5;++i){RECT box=stream_presets_item_rect(&menu,i);if(x>=box.left&&x<box.right&&y>=box.top&&y<box.bottom)return i;}return -1;}
    if(menu.page==PAGE_HOST_FIGHT){for(int i=0;i<7;++i){RECT box=host_fight_item_rect(&menu,i);if(x>=box.left&&x<box.right&&y>=box.top&&y<box.bottom)return i;}return -1;}
    int first=menu_first_row(&menu);
    for(int i=0;i<menu_rows(&menu);++i){
        if(!lobby_item_visible(&menu,i,first))continue;
        RECT box=lobby_item_rect(&menu,i,first);
        if(x>=box.left&&x<box.right&&y>=box.top&&y<box.bottom)return i;
    }
    return -1;
}
static int lobby_click_logical(int x,int y){int hit=lobby_hit_logical(x,y);if(hit<0||!menu.armed)return 0;menu.selection=hit;action(menu_button(&menu,PAD_A,1));return 1;}
static void lobby_pointer_screen(POINT cursor,int clicked){
    if(!game_window||!menu.visible||(menu.page!=PAGE_LOBBY&&menu.page!=PAGE_LOBBY_HOME&&menu.page!=PAGE_STREAM_PRESETS&&menu.page!=PAGE_HOST_FIGHT))return;
    RECT viewport;if(!GetClientRect(game_window,&viewport))return;
    POINT origin={0,0};if(!ClientToScreen(game_window,&origin))return;
    uint32_t vw=(uint32_t)viewport.right,vh=(uint32_t)viewport.bottom,width,height;
    overlay_extent_for_canvas(menu_scale(&menu),menu_canvas_width(&menu),menu_canvas_height(&menu),vw,vh,&width,&height);
    if(menu.online_takeover&&vw>160&&vh>160){
        uint32_t header=vh*115/1440;if(header<72)header=72;
        width=vw*96/100;if(width>vw-32)width=vw-32;
        height=(uint32_t)((uint64_t)width*menu_canvas_height(&menu)/menu_canvas_width(&menu));
        if(height>vh-header-24){width=(uint32_t)((uint64_t)width*(vh-header-24)/height);height=vh-header-24;}
    }
    if(!width||!height)return;
    int left=origin.x+(int)(vw-width)/2,top=origin.y+(int)(vh-height)/2;
    if(menu.online_takeover){uint32_t header=vh*115/1440;if(header<72)header=72;top=origin.y+(int)header+12;}
    if(cursor.x<left||cursor.y<top||cursor.x>=left+(int)width||cursor.y>=top+(int)height)return;
    int x=(int)((int64_t)(cursor.x-left)*menu_canvas_width(&menu)/width);
    int y=(int)((int64_t)(cursor.y-top)*menu_canvas_height(&menu)/height);
    if(clicked)lobby_click_logical(x,y);
    else{int hovered=lobby_hit_logical(x,y);if(hovered>=0)menu.selection=hovered;}
}
static HBITMAP lobby_brand_bitmap(HDC dc){
    static HBITMAP cached;
    if(cached)return cached;
    BITMAPINFO info={0};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=LOBBY_BRAND_WIDTH;info.bmiHeader.biHeight=-LOBBY_BRAND_HEIGHT;
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    void *pixels=NULL;HBITMAP bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,NULL,0);
    if(!bitmap||!pixels){if(bitmap)DeleteObject(bitmap);return NULL;}
    uint32_t *target=(uint32_t *)pixels;size_t at=0,limit=(size_t)LOBBY_BRAND_WIDTH*LOBBY_BRAND_HEIGHT;
    for(size_t i=0;i<sizeof(lobby_brand_runs)/sizeof(lobby_brand_runs[0]);++i){
        const LobbyBrandRun *run=&lobby_brand_runs[i];
        if(run->length>limit-at){DeleteObject(bitmap);return NULL;}
        for(unsigned int j=0;j<run->length;++j)target[at++]=run->rgb;
    }
    if(at!=limit){DeleteObject(bitmap);return NULL;}
    cached=bitmap;return bitmap;
}
static void lobby_brand_draw(HDC dc){
    HBITMAP bitmap=lobby_brand_bitmap(dc);
    if(!bitmap){RECT fallback={36,12,410,62};text(dc,font_main,L"PARSECTAGON",fallback,RGB(244,244,246),DT_LEFT|DT_VCENTER|DT_SINGLELINE);return;}
    HDC source=CreateCompatibleDC(dc);if(!source)return;
    HGDIOBJ original=SelectObject(source,bitmap);int mode=SetStretchBltMode(dc,HALFTONE);
    StretchBlt(dc,36,4,328,68,source,0,0,LOBBY_BRAND_WIDTH,LOBBY_BRAND_HEIGHT,SRCCOPY);
    SetStretchBltMode(dc,mode);SelectObject(source,original);DeleteDC(source);
}
static void lobby_brand_mark_draw(HDC dc,int x,int y){
    HBITMAP bitmap=lobby_brand_bitmap(dc);if(!bitmap)return;
    HDC source=CreateCompatibleDC(dc);if(!source)return;
    HGDIOBJ original=SelectObject(source,bitmap);
    int mode=SetStretchBltMode(dc,HALFTONE);
    StretchBlt(dc,x,y,23,23,source,0,0,195,204,SRCCOPY);
    SetStretchBltMode(dc,mode);SelectObject(source,original);DeleteDC(source);
}
static HBITMAP lobby_poster_bitmap(HDC dc,int kind){
    static HBITMAP cached[7];
    if(kind<0||kind>=7)return NULL;
    if(cached[kind])return cached[kind];
    static const unsigned short *const pixels[]={
        lobby_arena_rgb565,lobby_portrait_striker_rgb565,lobby_portrait_grappler_rgb565,
        lobby_portrait_southpaw_rgb565,lobby_portrait_champion_rgb565,
        lobby_portrait_counter_rgb565,lobby_portrait_rookie_rgb565
    };
    int width=kind?LOBBY_PORTRAIT_WIDTH:LOBBY_POSTER_WIDTH;
    int height=kind?LOBBY_PORTRAIT_HEIGHT:LOBBY_POSTER_HEIGHT;
    BITMAPINFO info={0};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=width;info.bmiHeader.biHeight=-height;
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    void *target=NULL;HBITMAP bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&target,NULL,0);
    if(!bitmap||!target){if(bitmap)DeleteObject(bitmap);return NULL;}
    uint32_t *rgb=(uint32_t *)target;
    for(int i=0;i<width*height;++i){unsigned short value=pixels[kind][i];
        unsigned int red=(value>>11)&31u,green=(value>>5)&63u,blue=value&31u;
        rgb[i]=((red*255u/31u)<<16)|((green*255u/63u)<<8)|(blue*255u/31u);
    }
    cached[kind]=bitmap;return bitmap;
}
static void lobby_poster_image(HDC dc,int kind,RECT target){
    HBITMAP bitmap=lobby_poster_bitmap(dc,kind);if(!bitmap)return;
    HDC source=CreateCompatibleDC(dc);if(!source)return;
    HGDIOBJ old=SelectObject(source,bitmap);int mode=SetStretchBltMode(dc,HALFTONE);
    int width=kind?LOBBY_PORTRAIT_WIDTH:LOBBY_POSTER_WIDTH;
    int height=kind?LOBBY_PORTRAIT_HEIGHT:LOBBY_POSTER_HEIGHT;
    StretchBlt(dc,target.left,target.top,target.right-target.left,target.bottom-target.top,source,0,0,width,height,SRCCOPY);
    SetStretchBltMode(dc,mode);SelectObject(source,old);DeleteDC(source);
}
static int lobby_avatar_kind(const wchar_t *avatar){
    const wchar_t *const names[]={L"striker",L"grappler",L"southpaw",L"champion",L"counter",L"rookie"};
    for(int i=0;i<6;++i)if(!_wcsicmp(avatar,names[i]))return i+1;
    return 1;
}
static COLORREF lobby_title_color(const LobbyRoom *room){
    wchar_t title[96];lstrcpynW(title,room->title,96);
    for(wchar_t *p=title;*p;++p)*p=(wchar_t)towlower(*p);
    if(wcsstr(title,L"stand")||wcsstr(title,L"strik")||wcsstr(title,L"kickbox")||wcsstr(title,L"boxing"))return RGB(247,162,97);
    if(wcsstr(title,L"practice")||wcsstr(title,L"spar")||wcsstr(title,L"beginner")||wcsstr(title,L"training"))return RGB(118,205,176);
    if(wcsstr(title,L"title")||wcsstr(title,L"championship"))return RGB(234,196,123);
    if(wcsstr(title,L"grappl"))return RGB(169,154,233);
    return !_wcsicmp(room->mode,L"casual")?RGB(118,205,176):RGB(250,119,122);
}
static void lobby_record_badge(HDC dc,RECT card,const LobbyRoom *room){
    RECT badge={card.right-112,card.top+156,card.right-13,card.top+178};
    const wchar_t *labels[]={L"W",L"L",L"D"};
    COLORREF colors[]={RGB(124,220,160),RGB(245,122,128),RGB(238,193,114)};
    int counts[]={room->wins,room->losses,room->draws};
    for(int i=0;i<3;++i){int left=badge.left+i*33;RECT box={left,badge.top,left+33,badge.bottom};
        wchar_t value[20];if(i==2&&!room->draws_known)swprintf(value,20,L"–%ls",labels[i]);else swprintf(value,20,L"%d%ls",counts[i],labels[i]);
        COLORREF color=i==2&&!room->draws_known?RGB(155,158,164):colors[i];
        text(dc,font_stat_label,value,box,color,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    }
}
static void lobby_poster_fill(HDC dc,RECT area,COLORREF color){
    HBRUSH brush=CreateSolidBrush(color);FillRect(dc,&area,brush);DeleteObject(brush);
}
static void lobby_draw_room_card(HDC dc,RECT card,const LobbyRoom *room,int focused,COLORREF muted,COLORREF text_color){
    COLORREF rank_color=lobby_rank_color(room),title_color=lobby_title_color(room);
    rounded_box(dc,card,6,RGB(16,17,20),focused?RGB(245,109,116):RGB(52,56,66));
    if(focused){RECT line={card.left,card.top+7,card.left+3,card.bottom-7};lobby_poster_fill(dc,line,rank_color);}
    RECT arena={card.left+2,card.top+2,card.right-2,card.top+183};lobby_poster_image(dc,0,arena);
    RECT masthead={card.left+2,card.top+2,card.right-2,card.top+28};lobby_poster_fill(dc,masthead,RGB(10,11,13));
    RECT brand={card.left+13,card.top+4,card.left+163,card.top+26};
    text(dc,font_stat_label,L"PARSECTAGON",brand,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    wchar_t league[48];swprintf(league,48,OVERLAY_GAME_NAME L" / %ls",room->mode[0]?room->mode:L"ranked");
    RECT league_box={card.right-138,card.top+4,card.right-11,card.top+26};
    text(dc,font_stat_label,league,league_box,muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    RECT event={card.left+13,card.top+29,card.left+153,card.top+56};
    wchar_t fight_card[72];swprintf(fight_card,72,L"FIGHT CARD · %ls",room->region);
    for(wchar_t *p=fight_card;*p;++p)*p=(wchar_t)towupper(*p);
    text(dc,font_stat_label,fight_card,event,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    RECT title_badge={card.left+155,card.top+33,card.right-12,card.top+53};
    lobby_poster_fill(dc,title_badge,RGB(31,26,27));
    RECT title_rule={title_badge.left,title_badge.top,title_badge.left+3,title_badge.bottom};lobby_poster_fill(dc,title_rule,title_color);
    RECT title_text={title_badge.left+8,title_badge.top,title_badge.right-4,title_badge.bottom};
    wchar_t title[96];lstrcpynW(title,room->title,96);
    for(wchar_t *p=title;*p;++p)*p=(wchar_t)towupper(*p);
    text(dc,font_stat_label,title,title_text,title_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    int mid=(card.left+card.right)/2;
    RECT host_image={card.left+2,card.top+58,mid-22,card.top+154};
    lobby_poster_image(dc,lobby_avatar_kind(room->host_avatar),host_image);
    RECT guest_image={mid+22,card.top+58,card.right-2,card.top+154};
    if(room->guest_present)lobby_poster_image(dc,lobby_avatar_kind(room->guest_avatar),guest_image);
    else{
        lobby_poster_fill(dc,guest_image,RGB(18,22,28));
        RECT open_border={guest_image.left,guest_image.top,guest_image.right,guest_image.bottom};
        rounded_box(dc,open_border,0,RGB(18,22,28),RGB(42,48,58));
        RECT guest_role={guest_image.left+6,card.top+64,guest_image.right-6,card.top+84};
        text(dc,font_stat_label,L"CHALLENGER WANTED",guest_role,RGB(165,170,185),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        lobby_octagon(dc,(guest_image.left+guest_image.right)/2,card.top+102,15,RGB(38,44,56));
        RECT question={guest_image.left,card.top+86,guest_image.right,card.top+118};
        text(dc,font_main,L"?",question,RGB(180,185,198),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        RECT open_band={guest_image.left+14,card.top+124,guest_image.right-14,card.top+146};
        rounded_box(dc,open_band,4,RGB(20,32,26),RGB(38,92,62));
        text(dc,font_stat_label,L"● OPEN SPOT",open_band,RGB(130,225,165),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    }
    RECT versus={mid-22,card.top+58,mid+22,card.top+154};
    lobby_poster_fill(dc,versus,RGB(28,24,32));
    RECT vs_text={versus.left,versus.top+31,versus.right,versus.bottom-27};
    text(dc,font_main,L"VS",vs_text,text_color,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    lobby_rank_icon(dc,card.left+24,card.top+76,room,RGB(20,22,26));
    wchar_t rank_label[64];swprintf(rank_label,64,L"%ls · %d RP",room->qualified?room->rank:L"Provisional",room->rating);
    RECT rank_box={card.left+46,card.top+62,mid-24,card.top+91};
    text(dc,font_stat_label,rank_label,rank_box,rank_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    RECT host_role={card.left+12,card.top+101,mid-24,card.top+119};
    text(dc,font_stat_label,L"HOST",host_role,rank_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    wchar_t host_name[64];lstrcpynW(host_name,room->host,64);
    for(wchar_t *p=host_name;*p;++p)*p=(wchar_t)towupper(*p);
    RECT host_label={card.left+11,card.top+117,mid-25,card.top+146};
    text(dc,font_main,host_name,host_label,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    if(room->guest_present){
        RECT guest_role={mid+26,card.top+101,card.right-11,card.top+119};
        text(dc,font_stat_label,L"CHALLENGER",guest_role,RGB(201,194,198),DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        wchar_t guest_name[64];lstrcpynW(guest_name,room->guest_name,64);
        for(wchar_t *p=guest_name;*p;++p)*p=(wchar_t)towupper(*p);
        RECT guest_label={mid+26,card.top+117,card.right-11,card.top+146};
        text(dc,font_main,guest_name,guest_label,text_color,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    }
    RECT rule={card.left+2,card.top+154,card.right-2,card.top+183};lobby_poster_fill(dc,rule,RGB(17,18,21));
    wchar_t bout[48];swprintf(bout,48,L"%ls BOUT",room->mode[0]?room->mode:L"ranked");
    RECT bout_box={card.left+11,card.top+157,card.left+101,card.top+180};
    text(dc,font_stat_label,bout,bout_box,rank_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    RECT note={card.left+103,card.top+157,card.right-112,card.top+180};
    text(dc,font_stat_label,room->notes[0]?room->notes:L"Rules agreed with host",note,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    lobby_record_badge(dc,card,room);
    RECT controls={card.left+2,card.top+184,card.right-2,card.bottom-2};
    lobby_poster_fill(dc,controls,RGB(17,18,21));
    const wchar_t *status=room->preview?(room->players>=2?L"PREVIEW · FULL":L"PREVIEW · OPEN"):L"OPEN TO JOIN";
    RECT status_box={card.left+12,card.top+184,card.left+147,card.bottom-2};
    text(dc,font_stat_label,status,status_box,room->preview?RGB(238,193,114):RGB(131,219,164),DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    wchar_t fighters[36];swprintf(fighters,36,L"%d/2 FIGHTERS",room->players);
    RECT fighters_box={card.left+149,card.top+184,card.right-108,card.bottom-2};
    text(dc,font_stat_label,fighters,fighters_box,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    RECT view={card.right-104,card.top+188,card.right-10,card.bottom-7};
    rounded_box(dc,view,3,focused?RGB(140,52,57):RGB(44,46,51),focused?RGB(209,90,96):RGB(86,89,96));
    RECT view_label={view.left+3,view.top,view.right-3,view.bottom};
    text(dc,font_stat_label,room->preview?L"DETAILS":L"VIEW ROOM",view_label,text_color,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
}
static void lobby_age_label(const LobbySnapshot *lobby,unsigned long long now,wchar_t *out,size_t capacity){
    if(!capacity)return;
    if(!lobby->updated_at){lstrcpynW(out,L"Waiting for refresh",(int)capacity);return;}
    unsigned long long elapsed=now>=lobby->updated_at?(now-lobby->updated_at)/1000:0;
    const wchar_t *action=lobby->connected?L"Rooms updated":L"Last checked";
    if(elapsed<60)swprintf(out,capacity,L"%ls %llus ago",action,elapsed);
    else if(elapsed<3600)swprintf(out,capacity,L"%ls %llum ago",action,elapsed/60);
    else swprintf(out,capacity,L"%ls %lluh ago",action,elapsed/3600);
}
static COLORREF account_rank_color(const wchar_t *rank){
    if(!rank||!rank[0])return RGB(251,191,36);
    if(wcsstr(rank,L"Champ"))return RGB(255,215,0);
    if(wcsstr(rank,L"Diam"))return RGB(56,189,248);
    if(wcsstr(rank,L"Plat"))return RGB(45,212,191);
    if(wcsstr(rank,L"Gold"))return RGB(250,204,21);
    if(wcsstr(rank,L"Silv"))return RGB(226,232,240);
    if(wcsstr(rank,L"Bronz"))return RGB(217,119,6);
    return RGB(251,191,36);
}
static void draw_fighter_card(HDC dc,RECT card,const LobbySnapshot *lobby,int compact){
    const COLORREF surface=RGB(16,18,24),white=RGB(245,246,248),muted=RGB(160,165,176);
    const COLORREF dark_border=RGB(38,42,54);

    int is_linked=lobby->account_status==2;
    int is_pending=lobby->account_status==1;
    int is_error=lobby->account_status<0;

    rounded_box(dc,card,8,surface,dark_border);

    RECT avatar={card.left+8,card.top+8,card.left+52,card.bottom-8};
    COLORREF av_bg=is_linked?RGB(24,30,42):RGB(20,22,28);
    COLORREF av_bd=RGB(52,58,72);
    rounded_box(dc,avatar,6,av_bg,av_bd);

    wchar_t initial[4]={0};
    if(is_linked&&lobby->account_name[0]){
        initial[0]=lobby->account_name[0];
        if(initial[0]>='a'&&initial[0]<='z')initial[0]-=32;
    }else{
        lstrcpyW(initial,is_pending?L"?":is_error?L"!":L"U");
    }
    RECT av_txt={avatar.left,avatar.top+7,avatar.right,avatar.bottom-7};
    text(dc,font_main,initial,av_txt,is_linked?white:muted,DT_CENTER|DT_VCENTER|DT_SINGLELINE);

    COLORREF dot_color=is_linked?RGB(74,222,128):is_pending?RGB(250,204,21):is_error?RGB(228,69,75):RGB(100,105,115);
    HBRUSH dot_br=CreateSolidBrush(dot_color);
    RECT dot={avatar.right-7,avatar.bottom-7,avatar.right-1,avatar.bottom-1};
    FillRect(dc,&dot,dot_br);
    DeleteObject(dot_br);

    COLORREF rank_col=is_linked?account_rank_color(lobby->account_rank):muted;

    if(!compact){
        int text_left=avatar.right+12;
        int text_right=card.right-120;

        RECT tag_r={text_left,card.top+8,text_right,card.top+26};
        const wchar_t *tag_str=is_linked?(lobby->account_rating>=1500?L"CHAMPIONSHIP FIGHTER":L"SANCTIONED FIGHTER"):is_pending?L"APPROVAL PENDING":is_error?L"ACCOUNT ERROR":L"UNLINKED FIGHTER";
        text(dc,font_stat_label,tag_str,tag_r,rank_col,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

        RECT name_r={text_left,card.top+25,text_right,card.top+48};
        wchar_t name_str[80];
        if(is_linked)lstrcpynW(name_str,lobby->account_name[0]?lobby->account_name:L"Fighter",80);
        else if(is_pending)swprintf(name_str,80,L"Code: %ls",lobby->account_code[0]?lobby->account_code:L"...");
        else if(is_error)lstrcpyW(name_str,L"Connection Issue");
        else lstrcpyW(name_str,L"Guest Octagon");
        text(dc,font_small,name_str,name_r,white,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);

        RECT meta_r={text_left,card.top+47,text_right,card.top+64};
        wchar_t meta_str[80];
        if(is_linked){
            const wchar_t *rname=lobby->account_rank[0]?lobby->account_rank:L"Provisional";
            swprintf(meta_str,80,L"%ls · %d RP · Parsectagon Ladder",rname,lobby->account_rating);
        }else if(is_pending){
            lstrcpyW(meta_str,L"Approve link in your browser");
        }else if(is_error){
            lstrcpynW(meta_str,lobby->account_error[0]?lobby->account_error:L"Check network connection",80);
        }else{
            lstrcpyW(meta_str,L"Open Settings to link Parsectagon account");
        }
        text(dc,font_stat_label,meta_str,meta_r,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);

        RECT pill={card.right-116,card.top+14,card.right-10,card.bottom-14};
        COLORREF pill_bg=RGB(22,25,34);
        COLORREF pill_bd=is_linked?rank_col:RGB(55,60,75);
        rounded_box(dc,pill,6,pill_bg,pill_bd);

        wchar_t rank_display[32];
        if(is_linked){
            lstrcpynW(rank_display,lobby->account_rank[0]?lobby->account_rank:L"PROVISIONAL",32);
            for(int c=0;rank_display[c];++c){
                if(rank_display[c]>='a'&&rank_display[c]<='z')rank_display[c]-=32;
            }
        }else{
            lstrcpyW(rank_display,is_pending?L"WAITING":is_error?L"RETRY":L"UNLINKED");
        }
        RECT pill_txt={pill.left+4,pill.top+7,pill.right-4,pill.bottom-7};
        text(dc,font_stat_label,rank_display,pill_txt,is_linked?rank_col:RGB(180,185,195),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    }else{
        int text_left=avatar.right+10;
        int text_right=card.right-8;

        RECT name_r={text_left,card.top+9,text_right,card.top+36};
        const wchar_t *name_str=is_linked?(lobby->account_name[0]?lobby->account_name:L"Fighter"):is_pending?L"Approval pending":L"Guest Octagon";
        text(dc,font_small,name_str,name_r,white,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);

        RECT meta_r={text_left,card.top+37,text_right,card.top+57};
        wchar_t meta_str[80];
        if(is_linked){
            const wchar_t *rname=lobby->account_rank[0]?lobby->account_rank:L"Provisional";
            const wchar_t *icon=wcsstr(rname,L"Champ")?L"🏆 ":wcsstr(rname,L"Diam")?L"💎 ":wcsstr(rname,L"Plat")?L"⚡ ":wcsstr(rname,L"Gold")?L"🎖 ":wcsstr(rname,L"Silv")?L"🛡 ":wcsstr(rname,L"Bronz")?L"🥉 ":L"⚡ ";
            swprintf(meta_str,80,L"%ls%ls · %d RP",icon,rname,lobby->account_rating);
        }else if(is_pending){
            lstrcpyW(meta_str,L"Browser code ready");
        }else{
            lstrcpyW(meta_str,L"Not linked · Settings");
        }
        text(dc,font_stat_label,meta_str,meta_r,is_linked?rank_col:muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    }
}
static void draw_lobby_home(HDC dc,RECT canvas,const MenuState *state,const LobbySnapshot *lobby){
    const COLORREF white=RGB(245,246,248),muted=RGB(160,165,176),red=RGB(228,69,75),border=RGB(52,56,66),surface=RGB(14,16,21);
    const COLORREF gold=RGB(234,196,123),gold_border=RGB(180,140,55);
    HBRUSH black=CreateSolidBrush(RGB(7,8,11));FillRect(dc,&canvas,black);DeleteObject(black);
    lobby_brand_draw(dc);
    RECT line={36,75,canvas.right-36,76};HBRUSH rule=CreateSolidBrush(RGB(50,54,64));FillRect(dc,&line,rule);DeleteObject(rule);

    RECT account={canvas.right-480,8,canvas.right-36,70};
    draw_fighter_card(dc,account,lobby,0);

    RECT kicker={36,88,canvas.right-450,112},title={36,112,canvas.right-450,158},hint={36,158,canvas.right-36,188};
    text(dc,font_small,L"PARSECTAGON  ·  ONLINE MATCHMAKING",kicker,red,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    text(dc,font_title,L"Step into the octagon.",title,white,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    text(dc,font_small,L"Peer-to-peer fights powered by Parsec. Select a division or tune stream latency presets.",hint,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

    const wchar_t *tags[]={L"CASUAL DIVISION  ·  QUICK PLAY",L"COMPETITIVE DIVISION  ·  RANKED RP"};
    const wchar_t *names[]={L"CASUAL OCTAGON",L"CHAMPIONSHIP RANKED"};
    const wchar_t *descriptions[]={
        L"Exhibition bouts and open sparring. No rank points at risk — pure fight fun.",
        L"Official sanctioned bouts with linked Parsectagon fighters. Earn or risk RP on the ladder."
    };
    for(int n=0;n<2;++n){
        int top=n?488:214;
        RECT card={36,top,canvas.right-36,top+254};
        COLORREF card_border=n?gold_border:border;
        rounded_box(dc,card,10,surface,card_border);

        RECT tag_rect={card.left+28,top+12,card.right-28,top+32};
        text(dc,font_stat_label,tags[n],tag_rect,n?gold:red,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

        RECT label={card.left+28,top+32,card.right-28,top+80},description={card.left+28,top+80,card.right-28,top+112};
        text(dc,font_title,names[n],label,n?RGB(255,225,160):white,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_small,descriptions[n],description,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

        for(int action_index=0;action_index<2;++action_index){
            int index=n*2+action_index;
            RECT button=lobby_home_item_rect(state,index);
            int selected=state->selection==index;
            COLORREF btn_bg=selected?(n?RGB(140,105,32):RGB(150,34,40)):RGB(24,27,34);
            COLORREF btn_bd=selected?(n?gold:red):RGB(56,60,72);
            rounded_box(dc,button,8,btn_bg,btn_bd);
            RECT caption={button.left+16,button.top+8,button.right-16,button.bottom-8};
            const wchar_t *btn_text=n ? (action_index?L"⚡  BROWSE RANKED ROOMS":L"🏆  HOST RANKED MATCH")
                                      : (action_index?L"⚡  BROWSE CASUAL ROOMS":L"⚔  HOST CASUAL FIGHT");
            text(dc,font_main,btn_text,caption,white,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }
    }

    const wchar_t *last[]={L"🌐  BROWSE ALL ROOMS",L"⚡  STREAM PRESETS",L"⚙  SETTINGS",L"✕  RETURN TO GAME"};
    for(int i=4;i<8;++i){
        RECT button=lobby_home_item_rect(state,i);
        int selected=state->selection==i;
        COLORREF btn_bg=selected?RGB(120,30,36):surface;
        COLORREF btn_bd=selected?red:border;
        rounded_box(dc,button,7,btn_bg,btn_bd);
        RECT caption={button.left+8,button.top+6,button.right-8,button.bottom-6};
        text(dc,font_small,last[i-4],caption,selected?white:RGB(210,214,222),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    }

    int ps=menu_display_icons(state),fy=884;
    dpad_icon(dc,44,fy,ps);
    RECT select_r={80,fy+4,180,fy+28};text(dc,font_small,L"Navigate",select_r,RGB(187,196,209),DT_LEFT|DT_SINGLELINE);
    button_icon(dc,190,fy,0,ps);
    RECT confirm_r={226,fy+4,340,fy+28};text(dc,font_small,L"Select / Open",confirm_r,RGB(187,196,209),DT_LEFT|DT_SINGLELINE);
    button_icon(dc,350,fy,1,ps);
    RECT back_r={386,fy+4,510,fy+28};text(dc,font_small,L"Return to Game",back_r,RGB(187,196,209),DT_LEFT|DT_SINGLELINE);
    RECT kb_r={canvas.right-280,fy+4,canvas.right-36,fy+28};text(dc,font_stat_label,L"KEYBOARD: ARROWS / ENTER / ESC",kb_r,RGB(140,145,158),DT_RIGHT|DT_SINGLELINE);
}

static void draw_stream_presets(HDC dc,RECT canvas,const MenuState *state){
    const COLORREF white=RGB(245,246,248),muted=RGB(160,165,176),red=RGB(228,69,75),border=RGB(52,56,66),surface=RGB(14,16,21);
    const COLORREF gold=RGB(234,196,123);
    HBRUSH black=CreateSolidBrush(RGB(7,8,11));FillRect(dc,&canvas,black);DeleteObject(black);
    lobby_brand_draw(dc);
    RECT line={36,75,canvas.right-36,76};HBRUSH rule=CreateSolidBrush(RGB(50,54,64));FillRect(dc,&line,rule);DeleteObject(rule);

    RECT kicker={36,88,canvas.right-36,112},title={36,112,canvas.right-36,158},hint={36,158,canvas.right-36,198};
    text(dc,font_small,L"PARSEC HOST OPTIMIZATION  ·  STREAM PROFILES",kicker,red,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    text(dc,font_title,L"Tune Parsec for Lowest Input Lag.",title,white,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    text(dc,font_small,L"Applies optimal bitrate, resolution, and V-Sync overrides directly to %APPDATA%\\Parsec\\config.txt.",hint,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

    struct { const wchar_t *name,*spec,*desc; } presets[] = {
        { L"ESPORTS 1080p60 (Ultra-Low Latency)", L"1080p @ 60 FPS  ·  20 Mbps  ·  HEVC (H.265)  ·  V-Sync OFF", L"Recommended for competitive fights. Minimizes frame encoding and network transit lag." },
        { L"BALANCED 1440p60 (High Quality)", L"1440p @ 60 FPS  ·  28 Mbps  ·  HEVC (H.265)  ·  V-Sync OFF", L"Pristine visuals on high-speed cable and fiber connections with strong hardware encoders." },
        { L"LAN / FIBER 4K60 (Maximum Bitrate)", L"4K UHD @ 60 FPS  ·  48 Mbps  ·  HEVC (H.265)  ·  V-Sync OFF", L"Maximum fidelity for local gigabit network or ultra-fast gigabit fiber connections." },
        { L"RESTORE PREVIOUS SETTINGS", L"Revert to backup (config.txt.bak)", L"Restores the original Parsec configuration that was backed up prior to applying presets." },
        { L"RETURN TO PARSECTAGON HOME", L"Back to Online Menu", L"Return to the division selection screen." }
    };

    for(int i=0;i<5;++i){
        RECT box=stream_presets_item_rect(state,i);
        int selected=state->selection==i;
        COLORREF bg=selected?RGB(130,30,36):surface;
        COLORREF bd=selected?red:border;
        rounded_box(dc,box,9,bg,bd);

        if(i<4){
            RECT title_r={box.left+22,box.top+10,box.right-22,box.top+38};
            RECT spec_r={box.left+22,box.top+38,box.right-22,box.top+66};
            RECT desc_r={box.left+22,box.top+66,box.right-22,box.top+96};
            text(dc,font_main,presets[i].name,title_r,selected?RGB(255,230,230):white,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
            text(dc,font_small,presets[i].spec,spec_r,selected?gold:RGB(220,185,110),DT_LEFT|DT_VCENTER|DT_SINGLELINE);
            text(dc,font_stat_label,presets[i].desc,desc_r,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        } else {
            RECT cap_r={box.left+20,box.top+8,box.right-20,box.bottom-8};
            text(dc,font_small,presets[i].name,cap_r,selected?white:muted,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }
    }

    int ps=menu_display_icons(state),fy=884;
    button_icon(dc,44,fy,0,ps);
    RECT apply_r={80,fy+4,260,fy+28};text(dc,font_small,L"Apply Preset to Parsec",apply_r,RGB(187,196,209),DT_LEFT|DT_SINGLELINE);
    button_icon(dc,270,fy,1,ps);
    RECT back_r={306,fy+4,430,fy+28};text(dc,font_small,L"Return to Home",back_r,RGB(187,196,209),DT_LEFT|DT_SINGLELINE);
    RECT kb_r={canvas.right-280,fy+4,canvas.right-36,fy+28};text(dc,font_stat_label,L"KEYBOARD: ARROWS / ENTER / ESC",kb_r,RGB(140,145,158),DT_RIGHT|DT_SINGLELINE);
}

static void draw_host_fight(HDC dc,RECT canvas,const MenuState *state,const LobbySnapshot *lobby){
    (void)lobby;
    const COLORREF white=RGB(245,246,248),muted=RGB(160,165,176),red=RGB(228,69,75),border=RGB(52,56,66),surface=RGB(14,16,21);
    const COLORREF gold=RGB(234,196,123);
    HBRUSH black=CreateSolidBrush(RGB(7,8,11));FillRect(dc,&canvas,black);DeleteObject(black);
    lobby_brand_draw(dc);
    RECT line={36,75,canvas.right-36,76};HBRUSH rule=CreateSolidBrush(RGB(50,54,64));FillRect(dc,&line,rule);DeleteObject(rule);

    RECT kicker={36,88,canvas.right-36,112},title={36,112,canvas.right-36,156},hint={36,156,canvas.right-36,188};
    text(dc,font_small,state->host_mode?L"COMPETITIVE DIVISION  ·  RANKED HOST":L"CASUAL DIVISION  ·  OPEN SPARRING",kicker,state->host_mode?gold:red,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    text(dc,font_title,state->host_mode?L"Host Ranked Championship Match":L"Host Casual Exhibition Match",title,white,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    text(dc,font_small,L"Configure your match and publish directly to Parsectagon without opening a browser.",hint,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

    const wchar_t *regions[]={L"South America (BR)",L"North America (US/CA)",L"Europe (EU)"};
    const wchar_t *presets[]={L"Esports 1080p60 (Ultra-Low Latency)",L"Balanced 1440p60 (High Quality)",L"LAN / Fiber 4K60 (Maximum Bitrate)"};
    const wchar_t *rounds[]={L"3 Rounds (Exhibition)",L"5 Rounds (Championship Title)"};
    const wchar_t *notes[]={
        L"Open sparring session  ·  Good connection only",
        L"Title fight  ·  Best of 3 matches",
        L"Sanctioned competitive ranked fight"
    };

    const wchar_t *setting_names[]={L"MATCH DIVISION",L"SERVER / REGION",L"STREAMING PRESET",L"FIGHT DURATION",L"ROOM NOTES"};
    const wchar_t *setting_values[]={
        state->host_mode?L"Ranked Championship":L"Casual Exhibition",
        regions[state->host_region%3],
        presets[state->host_preset%3],
        rounds[state->host_rounds%2],
        notes[state->host_note_index%3]
    };
    const wchar_t *setting_hints[]={
        state->host_mode?L"Ranked RP is contested on the global ladder":L"Casual play  ·  No RP at stake",
        L"Shown on the room card so players can check ping",
        L"Overwrites %APPDATA%\\Parsec\\config.txt for optimal input lag",
        state->host_rounds?L"5 championship rounds":L"3 standard rounds",
        L"Visible to players before requesting to join"
    };

    for(int i=0;i<5;++i){
        RECT box=host_fight_item_rect(state,i);
        int selected=state->selection==i;
        COLORREF bg=selected?RGB(28,32,42):surface;
        COLORREF bd=selected?(state->host_mode?gold:red):border;
        rounded_box(dc,box,8,bg,bd);

        RECT tag_r={box.left+20,box.top+8,box.right-20,box.top+26};
        text(dc,font_stat_label,setting_names[i],tag_r,selected?(state->host_mode?gold:red):muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

        RECT val_r={box.left+20,box.top+26,box.right-60,box.top+50};
        text(dc,font_main,setting_values[i],val_r,selected?white:RGB(225,228,235),DT_LEFT|DT_VCENTER|DT_SINGLELINE);

        RECT hint_r={box.left+20,box.top+50,box.right-20,box.top+68};
        text(dc,font_stat_label,setting_hints[i],hint_r,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

        if(selected){
            arrow_mark(dc,box.right-30,(box.top+box.bottom)/2-2,1,state->host_mode?gold:red);
            arrow_mark(dc,box.right-50,(box.top+box.bottom)/2-2,3,state->host_mode?gold:red);
        }
    }

    RECT pub_box=host_fight_item_rect(state,5);
    int pub_sel=state->selection==5;
    COLORREF pub_bg=pub_sel?(state->host_mode?RGB(160,120,35):RGB(165,36,42)):(state->host_mode?RGB(110,80,22):RGB(120,28,32));
    COLORREF pub_bd=pub_sel?(state->host_mode?RGB(255,225,140):RGB(255,100,105)):(state->host_mode?gold:red);
    rounded_box(dc,pub_box,8,pub_bg,pub_bd);
    RECT pub_caption={pub_box.left+20,pub_box.top+12,pub_box.right-20,pub_box.bottom-12};
    text(dc,font_main,state->host_mode?L"🏆  PUBLISH RANKED ROOM & OPEN FIGHT":L"⚔  PUBLISH CASUAL ROOM & OPEN FIGHT",pub_caption,white,DT_CENTER|DT_VCENTER|DT_SINGLELINE);

    RECT can_box=host_fight_item_rect(state,6);
    int can_sel=state->selection==6;
    rounded_box(dc,can_box,7,can_sel?RGB(50,54,66):surface,can_sel?RGB(140,146,160):border);
    RECT can_caption={can_box.left+20,can_box.top+8,can_box.right-20,can_box.bottom-8};
    text(dc,font_small,L"✕  CANCEL / RETURN TO OCTAGON",can_caption,can_sel?white:muted,DT_CENTER|DT_VCENTER|DT_SINGLELINE);

    int ps=menu_display_icons(state),fy=884;
    dpad_icon(dc,44,fy,ps);
    RECT nav_r={80,fy+4,200,fy+28};text(dc,font_small,L"Adjust Option",nav_r,RGB(187,196,209),DT_LEFT|DT_SINGLELINE);
    button_icon(dc,210,fy,0,ps);
    RECT act_r={246,fy+4,360,fy+28};text(dc,font_small,L"Select / Publish",act_r,RGB(187,196,209),DT_LEFT|DT_SINGLELINE);
    button_icon(dc,370,fy,1,ps);
    RECT bck_r={406,fy+4,520,fy+28};text(dc,font_small,L"Cancel / Back",bck_r,RGB(187,196,209),DT_LEFT|DT_SINGLELINE);
    RECT kb_r={canvas.right-280,fy+4,canvas.right-36,fy+28};text(dc,font_stat_label,L"KEYBOARD: ARROWS / ENTER / ESC",kb_r,RGB(140,145,158),DT_RIGHT|DT_SINGLELINE);
}
static void draw_lobby_dashboard(HDC dc,RECT canvas,const MenuState *state,const LobbySnapshot *lobby,int total_rooms,const wchar_t *message,int conflict){
    const COLORREF background=RGB(0,0,0),surface=RGB(18,19,23),border=RGB(48,51,58);
    const COLORREF accent=RGB(228,69,75),accent_border=RGB(245,87,93),text_color=RGB(241,242,245),muted=RGB(167,169,177),green=RGB(97,197,139);
    int right=canvas.right-36,wide=state->online_takeover,span=right-36;
    HBRUSH page_brush=CreateSolidBrush(background);FillRect(dc,&canvas,page_brush);DeleteObject(page_brush);
    lobby_brand_draw(dc);
    RECT fighter_card={right-432,8,right-206,70};
    draw_fighter_card(dc,fighter_card,lobby,1);
    RECT top_line={36,75,right,76};HBRUSH divider=CreateSolidBrush(border);FillRect(dc,&top_line,divider);DeleteObject(divider);
    int first=menu_first_row(state),shown=lobby->room_count-(first-4);if(shown<0)shown=0;if(shown>lobby_visible_rooms(state))shown=lobby_visible_rooms(state);
    RECT website=lobby_item_rect(state,0,first);
    rounded_box(dc,website,9,state->selection==0?RGB(241,82,88):accent,accent_border);
    RECT web_label={website.left+14,website.top+6,website.right-23,website.bottom-5};
    text(dc,font_small,total_rooms?L"OPEN LOBBY SITE":L"HOST A FIGHT",web_label,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    arrow_mark(dc,website.right-17,(website.top+website.bottom)/2,1,text_color);
    RECT eyebrow={36,84,right-300,112},hero={36,107,right-110,154},intro={37,150,right-100,181};
    text(dc,font_small,L"FIND YOUR NEXT FIGHT",eyebrow,RGB(239,85,90),DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    text(dc,font_title,L"Step into the octagon.",hero,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    text(dc,font_small,lobby->preview_room_count?L"Live hosts accept join requests. Preview rooms show sample details only.":L"Browse live rooms here. Sign in and request to join in your browser.",intro,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    lobby_octagon(dc,right-56,126,34,RGB(98,41,46));lobby_octagon(dc,right-56,126,26,RGB(125,49,54));
    const wchar_t *metric_labels[]={L"ONLINE FIGHTERS",L"LOOKING FOR FIGHT",L"OPEN ROOMS"};int values[]={lobby->online,lobby->looking,lobby->open_rooms};
    COLORREF metric_surfaces[]={surface,surface,surface};
    COLORREF metric_borders[]={border,border,border};
    COLORREF metric_accents[]={text_color,text_color,text_color};
    COLORREF metric_text[]={muted,muted,muted};
    for(int n=0;n<3;++n){int left=36+n*(span+12)/3,box_right=n==2?right:left+(span-24)/3;RECT box={left,184,box_right,242};
        rounded_box(dc,box,10,metric_surfaces[n],metric_borders[n]);
        RECT value={left+14,188,left+99,223},label={left+14,216,box_right-15,239};wchar_t number[24];
        if(lobby->connected)swprintf(number,24,L"%d",values[n]);else wcscpy(number,L"—");
        text(dc,font_main,number,value,lobby->connected?metric_accents[n]:text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_small,metric_labels[n],label,metric_text[n],DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    }
    const wchar_t *regions[]={L"All regions",L"Europe",L"North America",L"South America"};
    const wchar_t *ranks[]={L"All ranks",L"Provisional",L"Bronze",L"Silver",L"Gold",L"Platinum",L"Diamond",L"Champion"};
    const wchar_t *modes[]={L"Ranked + casual",L"Ranked only",L"Casual only"};
    const wchar_t *filter_labels[]={L"REGION",L"HOST RANK",L"FIGHT TYPE"};
    int selections[]={state->lobby_region,state->lobby_rank,state->lobby_mode};
    const wchar_t *choices[]={regions[selections[0]>=0&&selections[0]<4?selections[0]:0],ranks[selections[1]>=0&&selections[1]<8?selections[1]:0],modes[selections[2]>=0&&selections[2]<3?selections[2]:0]};
    COLORREF filter_surfaces[]={surface,surface,surface};
    COLORREF filter_borders[]={border,border,border};
    COLORREF filter_accents[]={muted,muted,muted};
    for(int n=0;n<3;++n){RECT filter=lobby_item_rect(state,n+1,first);int focused=state->selection==n+1;
        rounded_box(dc,filter,8,focused?RGB(53,32,35):filter_surfaces[n],focused?accent_border:filter_borders[n]);
        RECT label={filter.left+12,filter.top+1,filter.right-12,filter.top+26},value={filter.left+12,filter.top+25,filter.right-26,filter.bottom};
        text(dc,font_small,filter_labels[n],label,focused?accent:filter_accents[n],DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_small,choices[n],value,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        arrow_mark(dc,filter.right-14,filter.top+36,1,focused?accent:filter_accents[n]);
    }
    RECT heading={36,301,360,328};text(dc,font_small,L"FIGHT ROOMS",heading,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    if(lobby->connected){RECT live={right-311,301,right-149,328};COLORREF marker_color=lobby->preview_room_count?RGB(238,193,114):green;
        HBRUSH dot=CreateSolidBrush(marker_color);RECT mark={live.left,live.top+11,live.left+7,live.top+18};FillRect(dc,&mark,dot);DeleteObject(dot);
        wchar_t marker_text[48];if(lobby->preview_room_count)swprintf(marker_text,48,L"%d PREVIEW%ls",lobby->preview_room_count,lobby->preview_room_count==1?L"":L"S");else wcscpy(marker_text,L"LIVE");
        RECT word={live.left+14,live.top,live.right,live.bottom};text(dc,font_small,marker_text,word,marker_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    }
    if(lobby->room_count){wchar_t count[64];swprintf(count,64,L"%d–%d of %d",first-3,first+shown-4,lobby->room_count);
        RECT count_box={right-144,301,right,328};text(dc,font_small,count,count_box,muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
    if(!lobby->connected){RECT box={36,328,right,488};rounded_box(dc,box,12,surface,RGB(145,83,72));
        lobby_octagon(dc,104,407,37,RGB(181,106,75));
        RECT lead={165,346,right-31,383},detail={165,384,right-31,422},hint={165,423,right-31,457};
        text(dc,font_main,L"Lobby connection unavailable",lead,RGB(245,190,88),DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_small,lobby->error[0]?lobby->error:L"Connecting to the lobby server...",detail,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        text(dc,font_small,L"The menu stays usable. Refresh when the server is ready.",hint,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    }else if(!lobby->room_count){
        int filtered=total_rooms>0;RECT empty={36,328,right,488},guide={wide?right-346:509,341,right-15,475};
        rounded_box(dc,empty,12,surface,border);rounded_box(dc,guide,10,RGB(35,33,38),RGB(52,49,57));
        lobby_octagon(dc,112,408,46,RGB(94,43,47));lobby_octagon(dc,112,408,36,accent);
        RECT six_mark={99,385,125,431};text(dc,font_title,L"6",six_mark,text_color,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        RECT label={185,343,guide.left-24,371},lead={185,372,guide.left-24,410},detail={185,412,guide.left-24,449};
        text(dc,font_small,filtered?L"ADJUST YOUR SEARCH":L"THE BOARD IS CLEAR",label,RGB(239,85,90),DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_main,filtered?L"No matching rooms":L"No open rooms yet",lead,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_small,filtered?L"Try another region, rank or type.":L"Be the first to host a match.",detail,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        RECT host_title={guide.left+18,350,guide.right-16,384},step1={guide.left+18,388,guide.right-16,421},step2={guide.left+18,426,guide.right-16,459};
        text(dc,font_main,filtered?L"Rooms are live":L"Host a fight",host_title,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_small,filtered?L"Change a filter above":L"1  Open the lobby website",step1,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        text(dc,font_small,filtered?L"to see more opponents.":L"2  Sign in and create a room",step2,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    }else{
        for(int i=first;i<first+shown;++i){const LobbyRoom *room=&lobby->rooms[i-4];RECT card=lobby_item_rect(state,i,first);int focused=state->selection==i;
            lobby_draw_room_card(dc,card,room,focused,muted,text_color);
        }
        if(lobby_grid_columns(state)==2&&(shown&1)){RECT side=lobby_item_rect(state,first+shown-1,first);int card_width=side.right-side.left;side.left=side.right+14;side.right=side.left+card_width;rounded_box(dc,side,12,RGB(35,33,38),RGB(52,49,57));
            lobby_octagon(dc,side.right-42,side.top+43,19,RGB(125,49,54));
            RECT lead={side.left+18,side.top+13,side.right-75,side.top+43},step={side.left+18,side.top+48,side.right-18,side.top+78},hint={side.left+18,side.top+78,side.right-18,side.top+108};
            text(dc,font_main,L"Find your next fight",lead,text_color,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
            text(dc,font_small,L"Select a room to open its page.",step,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
            text(dc,font_small,L"Sign in there to request to join.",hint,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        }
    }
    int actions_top=lobby_cards_bottom(state)+16;
    for(int i=lobby->room_count+4;i<=lobby->room_count+7;++i){RECT button=lobby_item_rect(state,i,first);int focused=state->selection==i;
        rounded_box(dc,button,9,focused?RGB(52,35,38):surface,focused?RGB(124,56,61):border);
        RECT label={button.left+13,button.top+6,button.right-14,button.bottom-5};
        text(dc,font_small,i==lobby->room_count+4?L"Refresh rooms":i==lobby->room_count+5?L"Export fight report":i==lobby->room_count+6?L"Account":L"Back",label,focused?text_color:muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    }
    int hint_y=actions_top+50;
    controller_artwork_draw(dc,36,hint_y,26,26,2,menu_display_icons(state));
    RECT stick_r={68,hint_y-1,160,hint_y+28};
    text(dc,font_small,L"Stick: focus",stick_r,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    controller_artwork_draw(dc,168,hint_y,26,26,0,menu_display_icons(state));
    RECT dpad_r={200,hint_y-1,300,hint_y+28};
    text(dc,font_small,L"D-pad: filter",dpad_r,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    controller_artwork_draw(dc,312,hint_y,26,26,PAD_A,menu_display_icons(state));
    RECT confirm={345,hint_y-1,460,hint_y+28};
    text(dc,font_small,L"Select / open",confirm,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    controller_artwork_draw(dc,472,hint_y,26,26,PAD_B,menu_display_icons(state));
    RECT back={505,hint_y-1,580,hint_y+28};
    text(dc,font_small,L"Back",back,muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    RECT footer_line={36,canvas.bottom-55,right,canvas.bottom-54};HBRUSH line_brush=CreateSolidBrush(border);FillRect(dc,&footer_line,line_brush);DeleteObject(line_brush);
    RECT source={36,canvas.bottom-44,right-206,canvas.bottom-10},age_rect={right-202,canvas.bottom-44,right,canvas.bottom-10};wchar_t server[320],age[64];
    if(message[0])lstrcpynW(server,message,320);
    else if(conflict)wcscpy(server,L"Game Bar is using the controller. F10 and mouse remain available.");
    else if(lobby->connected&&lobby->preview_room_count)swprintf(server,320,L"Connected to %ls  ·  %d staged previews",lobby->url[0]?lobby->url:L"https://parsectagon.cc",lobby->preview_room_count);
    else swprintf(server,320,lobby->connected?L"Connected to %ls":L"Server: %ls",lobby->url[0]?lobby->url:L"https://parsectagon.cc");
    text(dc,font_small,server,source,message[0]?accent:muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    lobby_age_label(lobby,GetTickCount64(),age,64);
    text(dc,font_small,age,age_rect,lobby->connected?green:muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
}
