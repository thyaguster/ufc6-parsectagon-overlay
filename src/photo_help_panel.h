#ifndef UFC6_PHOTO_HELP_PANEL_H
#define UFC6_PHOTO_HELP_PANEL_H
#define PHOTO_HELP_WIDTH 440
#define PHOTO_HELP_HEIGHT 552
#define REPLAY_BAR_WIDTH 980
#define REPLAY_BAR_HEIGHT 176
static void photo_duration_label(int ms,wchar_t *out,size_t count){int seconds=ms/1000;if(seconds>=3600)swprintf(out,count,L"%d:%02d:%02d",seconds/3600,seconds/60%60,seconds%60);else swprintf(out,count,L"%d:%02d",seconds/60,seconds%60);}
/* Uses the same font selection, theme and vector button artwork as the menu. */
static void photo_help_row(HDC dc,int y,const wchar_t *label,uint32_t a,uint32_t b,const wchar_t *keyboard,const wchar_t *pad_text,int ps){
 RECT name={18,y,168,y+28};text(dc,font_main,label,name,paint_theme.text,DT_LEFT|DT_VCENTER);
 if(ps==OVERLAY_ICONS_KEYBOARD){RECT key={170,y,PHOTO_HELP_WIDTH-16,y+28};text(dc,font_small,keyboard,key,paint_theme.text,DT_LEFT|DT_VCENTER|DT_END_ELLIPSIS);return;}
 if(a)controller_artwork_draw(dc,170,y+1,26,26,a,ps);
 if(b)controller_artwork_draw(dc,200,y+1,26,26,b,ps);
 if(pad_text){RECT pad={170,y,236,y+28};text(dc,font_small,pad_text,pad,paint_theme.text,DT_LEFT|DT_VCENTER);}
 RECT key={244,y,PHOTO_HELP_WIDTH-16,y+28};text(dc,font_small,keyboard,key,paint_theme.muted,DT_LEFT|DT_VCENTER|DT_END_ELLIPSIS);
}
#ifdef UFC4_OVERLAY
static void draw_replay_bar(HDC dc,RECT r,const MenuState *s,const wchar_t *message,int ps,const wchar_t *page_key){
 rounded_box(dc,r,10,paint_theme.surface,paint_theme.border);
 RECT bar={0,0,r.right,3};HBRUSH ab=CreateSolidBrush(paint_theme.accent);FillRect(dc,&bar,ab);DeleteObject(ab);
 RECT title_rc={18,10,420,36};
 const wchar_t *state_lbl=!s->replay_ready?L"INSTANT REPLAY  •  STANDBY":s->replay_paused?L"INSTANT REPLAY  •  PAUSED":L"INSTANT REPLAY  •  PLAYING";
 text(dc,font_main,state_lbl,title_rc,s->replay_ready?paint_theme.accent:paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
 wchar_t cam_info[120];
 if(message[0])lstrcpynW(cam_info,message,120);
 else swprintf(cam_info,120,L"Free Cam: %ls  |  FOV %d%lc  |  4 / 5",ps==OVERLAY_ICONS_KEYBOARD?L"IJKL / Arrows":L"Sticks / LT RT",s->photo_fov,0x00b0);
 RECT info_rc={420,10,r.right-18,36};text(dc,font_small,cam_info,info_rc,message[0]?paint_theme.accent:paint_theme.muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);

 wchar_t pos_lbl[32]=L"--:--.---",dur_lbl[48]=L"--:--.---";
 double frac=0.0;
 if(s->replay_ready&&s->replay_duration_ms>0){
  int pms=s->replay_position_ms<0?0:s->replay_position_ms>s->replay_duration_ms?s->replay_duration_ms:s->replay_position_ms;
  int dms=s->replay_duration_ms;
  swprintf(pos_lbl,32,L"%02d:%02d.%03d",pms/60000,(pms/1000)%60,pms%1000);
  if(s->replay_coverage_known){wchar_t cov[24];photo_duration_label(s->replay_coverage_ms,cov,24);swprintf(dur_lbl,48,L"%02d:%02d.%03d (Buf %ls)",dms/60000,(dms/1000)%60,dms%1000,cov);}
  else swprintf(dur_lbl,48,L"%02d:%02d.%03d",dms/60000,(dms/1000)%60,dms%1000);
  frac=(double)pms/(double)dms;
 }else if(s->replay_coverage_known){
  wchar_t cov[24];photo_duration_label(s->replay_coverage_ms,cov,24);
  swprintf(dur_lbl,48,L"Buf %ls",cov);
 }
 RECT pos_rc={18,44,116,74};text(dc,font_small,pos_lbl,pos_rc,paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
 RECT dur_rc={r.right-196,44,r.right-18,74};text(dc,font_small,dur_lbl,dur_rc,paint_theme.muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);

 int tr_l=122,tr_r=r.right-204,tr_t=53,tr_b=65,bar_focused=s->replay_ready&&s->photo_replay_row==1;
 RECT track={tr_l,tr_t,tr_r,tr_b};
 rounded_box(dc,track,6,RGB(16,20,28),bar_focused?paint_theme.focus_border:paint_theme.border);
 if(s->replay_ready&&tr_r>tr_l+8){
  int fill_w=(int)((tr_r-tr_l)*frac);if(fill_w<6)fill_w=6;if(fill_w>tr_r-tr_l)fill_w=tr_r-tr_l;
  RECT fill={tr_l,tr_t,tr_l+fill_w,tr_b};
  rounded_box(dc,fill,6,paint_theme.accent,paint_theme.accent);
  int tw=bar_focused?12:8,th=bar_focused?6:4;
  int tx=tr_l+fill_w-tw/2;if(tx<tr_l)tx=tr_l;if(tx>tr_r-tw)tx=tr_r-tw;
  RECT thumb={tx,tr_t-th,tx+tw,tr_b+th};
  rounded_box(dc,thumb,bar_focused?5:4,bar_focused?paint_theme.accent:paint_theme.text,bar_focused?paint_theme.text:paint_theme.focus_border);
 }

 static const wchar_t *rates[]={L"Native",L"0.1x",L"0.25x",L"0.5x",L"1x",L"2x"};
 int pill_w=(r.right-36-4*10)/5;
 for(int i=0;i<5;++i){
  int px=18+i*(pill_w+10),focused=s->photo_replay_row==i;
  RECT pill={px,84,px+pill_w,122};
  rounded_box(dc,pill,7,focused?paint_theme.focus:RGB(18,22,30),focused?paint_theme.focus_border:paint_theme.border);
  wchar_t txt[64];
  if(!s->replay_ready)swprintf(txt,64,i==0?L"Start Replay (A/P)":i==1?L"Scrub":i==2?L"Step: %dms":i==3?L"Range":L"Speed",menu_replay_step_ms(s));
  else if(i==0)lstrcpyW(txt,s->replay_paused?L"Paused  (Resume)":L"Playing  (Pause)");
  else if(i==1)lstrcpyW(txt,L"◀  Scrub  ▶");
  else if(i==2)swprintf(txt,64,L"Step: %d ms",menu_replay_step_ms(s));
  else if(i==3)lstrcpyW(txt,s->replay_extended?L"Range: Full buffer":L"Range: 15s clip");
  else swprintf(txt,64,L"Speed: %ls",rates[s->replay_speed_index]);
  text(dc,font_small,txt,pill,focused?paint_theme.text:paint_theme.muted,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
 }

 if(ps==OVERLAY_ICONS_KEYBOARD){
  wchar_t legend[160];
  swprintf(legend,160,L"P: Play/Pause   •   A / D: Step / Adjust   •   W / S: Select   •   Esc: Camera page   •   %ls: Next tab",page_key);
  RECT leg_rc={18,134,r.right-18,164};text(dc,font_small,legend,leg_rc,paint_theme.muted,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
 }else{
  struct { uint32_t a,b; const wchar_t *label; int w; } items[]={
   {PAD_A,0,L"Play/Pause",130},
   {PAD_LB,PAD_RB,L"Step",110},
   {PAD_UP,PAD_RIGHT,L"Select/Adjust",168},
   {PAD_B,0,L"Camera",108},
   {PAD_MENU,0,L"Next tab",115}
  };
  int x=18,y=136;
  for(int i=0;i<5;++i){
   int ix=x;
   controller_artwork_draw(dc,ix,y+1,24,24,items[i].a,ps);ix+=28;
   if(items[i].b){controller_artwork_draw(dc,ix,y+1,24,24,items[i].b,ps);ix+=28;}
   RECT lbl={ix+2,y,x+items[i].w,y+26};
   text(dc,font_small,items[i].label,lbl,paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
   x+=items[i].w+26;
  }
 }
}
#endif
static void draw_photo_help(HDC dc,RECT r){
 EnterCriticalSection(&lock);MenuState s=menu;OverlayPreferences prefs=preferences;paint_theme=current_theme;frame_font_index=(prefs.font_size-16)/2;wchar_t message[120];message[0]=0;if(GetTickCount64()<toast_until)lstrcpynW(message,status_text,120);LeaveCriticalSection(&lock);
 HBRUSH bg=CreateSolidBrush(paint_theme.background);FillRect(dc,&r,bg);DeleteObject(bg);SetBkMode(dc,TRANSPARENT);
 RECT bar={0,0,4,r.bottom};bg=CreateSolidBrush(paint_theme.accent);FillRect(dc,&bar,bg);DeleteObject(bg);
 RECT heading={18,12,r.right-70,42};text(dc,font_main,s.photo_panel_page==4?L"PHOTO MODE / PRESETS":s.photo_panel_page==3?L"PHOTO MODE / REPLAY":s.photo_panel_page==1?L"PHOTO MODE / EFFECTS":s.photo_panel_page==2?L"PHOTO MODE / WATERMARK":L"PHOTO MODE",heading,paint_theme.text,DT_LEFT|DT_VCENTER);
#ifdef UFC4_OVERLAY
 wchar_t page[20];swprintf(page,20,L"%d / 5",s.photo_panel_page+1);RECT pager={r.right-66,12,r.right-16,42};text(dc,font_small,page,pager,paint_theme.muted,DT_RIGHT|DT_VCENTER);
#else
 wchar_t page[20];swprintf(page,20,L"%d / %d",s.photo_panel_page==4&&!s.replay_ready?4:s.photo_panel_page+1,s.replay_ready?5:4);RECT pager={r.right-66,12,r.right-16,42};text(dc,font_small,page,pager,paint_theme.muted,DT_RIGHT|DT_VCENTER);
#endif
 wchar_t info[100];swprintf(info,100,L"%ls  |  FOV %d%lc  |  Cage %ls",s.photo_frozen?L"Frozen":L"Live",s.photo_fov,0x00b0,s.photo_cage?L"visible":L"native");
 RECT state_line={18,43,r.right-16,71};text(dc,font_small,info,state_line,paint_theme.accent,DT_LEFT|DT_VCENTER);
 RECT hud_line={18,71,r.right-16,99};text(dc,font_small,message[0]?message:s.screenshot_include_ui?(s.photo_hud?L"HUD hidden  |  Screenshots include overlay":L"HUD visible  |  Screenshots include overlay"):(s.photo_hud?L"HUD hidden  |  Clean screenshots":L"HUD visible  |  Clean screenshots"),hud_line,message[0]?paint_theme.accent:paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
 int ps=menu_display_icons(&s),page_key_f8=1,page_key_f4=1;
 for(int i=0;i<BIND_COUNT;++i){unsigned key=prefs.actions[i].key&255;if(key==VK_F8)page_key_f8=0;if(key==VK_F4)page_key_f4=0;}
 const wchar_t *page_key=page_key_f8?L"F8":page_key_f4?L"F4":L"Use controller Menu";
 if(s.photo_panel_page==3){
#ifdef UFC4_OVERLAY
  draw_replay_bar(dc,r,&s,message,ps,page_key);return;
#endif
  for(int i=0;i<5;++i){int y=110+i*38,focused=s.photo_replay_row==i;
   if(focused){RECT row={12,y,r.right-12,y+34};rounded_box(dc,row,7,paint_theme.focus,paint_theme.focus_border);}
   RECT label={18,y,178,y+34},control={174,y,r.right-4,y+34};text(dc,font_main,i==4?L"Speed":i==3?L"Range":i==2?L"Step size":i?L"Position":L"Pause replay",label,paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
#ifdef UFC4_OVERLAY
   if(!s.replay_ready){RECT waiting=control;text(dc,font_small,i?L"Standby":L"Press A / P",waiting,paint_theme.accent,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
#else
   if(!s.replay_ready){RECT waiting=control;text(dc,font_small,L"Unavailable",waiting,paint_theme.muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
#endif
   else if(!i)toggle_switch(dc,control,s.replay_paused,focused);
   else {wchar_t value[64];if(i==4){static const wchar_t *rates[]={L"Native",L"0.1x",L"0.25x",L"0.5x",L"1x",L"2x"};swprintf(value,64,L"%ls",rates[s.replay_speed_index]);}else if(i==3)swprintf(value,64,L"%ls",s.replay_extended?L"Available recording":L"Finish clip");else if(i==2)swprintf(value,64,L"%d ms",menu_replay_step_ms(&s));else swprintf(value,64,L"%.3f / %.3f s",s.replay_position_ms/1000.,s.replay_duration_ms/1000.);value_chip(dc,control,value,focused,1);}
  }
  wchar_t detail_text[160]=L"";
#ifdef UFC4_OVERLAY
  if(!s.replay_ready)lstrcpyW(detail_text,L"Press A or P to enter Instant Replay from the fight buffer.");
#else
  if(!s.replay_ready)lstrcpyW(detail_text,L"Waiting for replay. Controls resume when it returns.");
#endif
  else {wchar_t length[32];if(s.replay_coverage_known){photo_duration_label(s.replay_coverage_ms,length,32);swprintf(detail_text,160,L"Continuous footage: %ls (start may be trimmed).\n%ls",length,s.replay_range_failed?L"No larger range is available here.":L"Range changes pause; Finish clip restores.");}
   else lstrcpyW(detail_text,s.replay_coverage_pending?L"Checking continuous footage...":s.replay_range_failed?L"Continuous length unavailable. No larger range here.":L"Continuous length unavailable for this replay.");}
  RECT detail={18,300,r.right-18,347};text(dc,font_small,detail_text,detail,paint_theme.muted,DT_LEFT|DT_WORDBREAK);
  photo_help_row(dc,348,L"Select / adjust",PAD_UP,PAD_RIGHT,L"W S / A D",NULL,ps);
  photo_help_row(dc,378,L"Pause / resume",0x1000,0,L"P",NULL,ps);
  photo_help_row(dc,408,L"Step back / next",PAD_LB,PAD_RB,L"Position row",NULL,ps);
  photo_help_row(dc,438,L"Camera page",PAD_B,0,L"Esc exits",NULL,ps);
  wchar_t key[80];binding_key_label(prefs.actions[BIND_SCREENSHOT].key,key,80);photo_help_row(dc,468,L"Screenshot",0x8000,0,key,NULL,ps);
  photo_help_row(dc,498,L"Next page",PAD_MENU,0,page_key,NULL,ps);
  return;
 }
 if(s.photo_panel_page==4){
  const PhotoPreset *preset=&s.photo_presets[s.photo_preset_slot];
  for(int i=0;i<3;++i){int y=110+i*42,focused=s.photo_preset_row==i;wchar_t value[80];
   if(focused){RECT row={12,y,r.right-12,y+36};rounded_box(dc,row,7,paint_theme.focus,paint_theme.focus_border);}
   RECT label={18,y,214,y+36},control={210,y,r.right-4,y+36};text(dc,font_main,i==0?L"Preset slot":i==1?L"Apply preset":L"Save current look",label,paint_theme.text,DT_LEFT|DT_VCENTER);
   if(i==0){swprintf(value,80,L"%d / %d  %ls",s.photo_preset_slot+1,PHOTO_PRESET_COUNT,preset->filled?L"Saved":L"Empty");value_chip(dc,control,value,focused,1);}
   else value_chip(dc,control,i==1?(preset->filled?L"Apply":L"Empty"):L"Save",focused,0);
  }
  RECT detail={18,252,r.right-18,344};text(dc,font_small,L"Presets keep filters, watermark style, FOV, HUD and cage choices. The current player's name is used. Camera position stays in this fight.",detail,paint_theme.muted,DT_LEFT|DT_WORDBREAK);
  photo_help_row(dc,348,L"Select / adjust",PAD_UP,PAD_RIGHT,L"W S / A D",NULL,ps);
  photo_help_row(dc,378,L"Apply / save",PAD_A,0,L"A or Right",NULL,ps);
  photo_help_row(dc,408,L"Camera page",PAD_B,0,L"Esc exits",NULL,ps);
  wchar_t key[80];binding_key_label(prefs.actions[BIND_SCREENSHOT].key,key,80);photo_help_row(dc,438,L"Screenshot",0x8000,0,key,NULL,ps);
  photo_help_row(dc,468,L"Next page",PAD_MENU,0,page_key,NULL,ps);
  RECT tip={18,511,r.right-16,539};text(dc,font_small,message[0]?message:L"Save overwrites the selected slot.",tip,message[0]?paint_theme.accent:paint_theme.muted,DT_LEFT|DT_VCENTER|DT_END_ELLIPSIS);return;
 }
 if(s.photo_panel_page){
  int mark=s.photo_panel_page==2,count=mark?MARK_BACK:FX_BACK,selected=mark?s.photo_mark_row:s.photo_effect_row;
  for(int i=0;i<count;++i){int y=110+i*30,focused=selected==i;wchar_t value[64];
   if(focused){RECT row={12,y,r.right-12,y+28};rounded_box(dc,row,7,paint_theme.focus,paint_theme.focus_border);}
   RECT label={18,y,214,y+28};text(dc,font_main,mark?photo_mark_label(i):photo_effect_label(i),label,paint_theme.text,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
   RECT control={210,y,r.right-4,y+28};
   if(mark&&i==MARK_ENABLED)toggle_switch(dc,control,s.effects.watermark&&s.effects.name[0],focused);
   else if(mark)value_chip(dc,control,photo_mark_value(&s.effects,i,value,64),focused,i!=MARK_NAME);
   else if(i<FX_RESET){photo_effect_value(&s.effects,i,value,64);value_chip(dc,control,value,focused,1);}
  }
  if(mark){RECT help={18,365,r.right-18,412};text(dc,font_small,L"Automatic PORTHEON player name.\nStyle, font and color preview live.",help,paint_theme.muted,DT_LEFT|DT_WORDBREAK);}
  photo_help_row(dc,420,L"Camera page",PAD_B,0,L"Esc exits",NULL,ps);
  wchar_t key[80];binding_key_label(prefs.actions[BIND_SCREENSHOT].key,key,80);photo_help_row(dc,450,L"Screenshot",0x8000,0,key,NULL,ps);
  photo_help_row(dc,480,L"Next page",PAD_MENU,0,page_key,NULL,ps);
  RECT tip={18,511,r.right-16,539};text(dc,font_small,message[0]?message:L"D-pad: select / adjust. Keyboard: W S / A D.",tip,message[0]?paint_theme.accent:paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);return;
 }

 photo_help_row(dc,110,L"Move camera",2,0,L"I J K L",NULL,ps);
 photo_help_row(dc,140,L"Look around",4,0,L"Arrow keys",NULL,ps);
 photo_help_row(dc,170,L"Up / down",PAD_LB,PAD_RB,L"U / O",NULL,ps);
 photo_help_row(dc,200,L"Zoom",0,0,L"Page Up / Down",ps?L"L2 / R2":L"LT / RT",ps);
 photo_help_row(dc,230,L"Freeze action",PAD_A,0,L"P",NULL,ps);
 wchar_t screenshot[80];binding_key_label(prefs.actions[BIND_SCREENSHOT].key,screenshot,80);
 if(!prefs.actions[BIND_SCREENSHOT].key)lstrcpyW(screenshot,L"Set in Keybinds");
 photo_help_row(dc,260,L"Screenshot",0x8000,0,screenshot,NULL,ps);
 photo_help_row(dc,290,L"Reset camera",0x1000,0,L"Home",NULL,ps);
 photo_help_row(dc,320,L"Show / hide HUD",PAD_UP,0,L"H",NULL,ps);
 photo_help_row(dc,350,L"Cage visibility",PAD_RIGHT,0,L"C",NULL,ps);
 photo_help_row(dc,380,L"Controls panel",PAD_DOWN,0,L"Tab",NULL,ps);
 photo_help_row(dc,410,L"Exit Photo Mode",PAD_B,0,L"Esc",NULL,ps);
 photo_help_row(dc,440,L"Effects page",PAD_MENU,0,page_key,NULL,ps);
 RECT note={18,511,r.right-16,539};text(dc,font_small,message[0]?message:L"Hold Shift to move faster. F10 opens tools.",note,message[0]?paint_theme.accent:paint_theme.muted,DT_LEFT|DT_VCENTER|DT_END_ELLIPSIS);
}
#endif
