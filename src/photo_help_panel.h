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
static COLORREF hud_glass_fill(void){
 COLORREF b=paint_theme.background;
 int r=GetRValue(b)+12,g=GetGValue(b)+14,bl=GetBValue(b)+22;
 if(r>42)r=16;if(g>46)g=20;if(bl>56)bl=30;
 return RGB(r,g,bl);
}
static COLORREF hud_chip_fill(void){
 COLORREF f=hud_glass_fill();
 return RGB(GetRValue(f)+12,GetGValue(f)+14,GetBValue(f)+20);
}
static void hud_canvas_size_for_style(int is_fpv,int style,int ghost,int photo_page,int preview,uint32_t *w,uint32_t *h){
 (void)ghost;
 if(is_fpv){
  if(preview){*w=344;*h=316;return;}
  *w=310;*h=286;return;
 }
 if(!preview&&photo_page!=0&&style!=3&&style!=4){*w=PHOTO_HELP_WIDTH;*h=PHOTO_HELP_HEIGHT;return;}
 if(style==3){*w=940;*h=118;}
 else if(style==4){*w=PHOTO_HELP_WIDTH;*h=PHOTO_HELP_HEIGHT;}
 else{*w=320;*h=(!preview&&photo_page)?PHOTO_HELP_HEIGHT:430;}
 if(preview)*h+=42;
}
static int hud_draw_keycap(HDC dc,int x,int y,int h,const wchar_t *lbl){
 int n=(int)wcslen(lbl),w=n*8+14;if(w<24)w=24;
 RECT rc={x,y,x+w,y+h};
 rounded_box(dc,rc,5,RGB(34,42,58),RGB(110,126,156));
 RECT tr={x,y-3,x+w,y+h+3};text(dc,font_small,lbl,tr,RGB(255,255,255),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
 return w;
}
static int hud_draw_prompt(HDC dc,int x,int y,int h,uint32_t pad_bit,const wchar_t *kb_lbl,int ps){
 if(ps!=OVERLAY_ICONS_KEYBOARD&&pad_bit){
  int sz=h-2;if(sz<16)sz=16;if(sz>22)sz=22;
  controller_artwork_draw(dc,x,y+(h-sz)/2,sz,sz,pad_bit,ps);
  return sz;
 }
 return hud_draw_keycap(dc,x,y,h,kb_lbl);
}
static void hud_draw_preview_bar(HDC dc,RECT bar,int is_fpv,int style,int opacity,int ps){
 static const wchar_t *p_names[]={L"Glass Right",L"Glass Bottom-R",L"Glass Left",L"Bottom Pill",L"Classic"};
 static const wchar_t *f_names[]={L"Right",L"Bottom Right",L"Left",L"Bottom Left"};
 const wchar_t *name=is_fpv?f_names[(style>=0&&style<4)?style:0]:p_names[(style>=0&&style<5)?style:0];
 rounded_box(dc,bar,12,RGB(36,16,24),paint_theme.accent);
 int wide=(bar.right-bar.left)>=500,y=bar.top+(bar.bottom-bar.top-20)/2,x=bar.left+12;
 if(ps!=OVERLAY_ICONS_KEYBOARD){
  controller_artwork_draw(dc,x,y,20,20,0,ps);x+=26;
 }else{
  x+=hud_draw_keycap(dc,x,y,20,L"\x25C0\x25B6")+6;
 }
 wchar_t mid[96];
 if(wide)swprintf(mid,96,L"%ls: %ls   \x00B7   Glass %d%%",is_fpv?L"FPV HUD":L"Photo HUD",name,opacity);
 else swprintf(mid,96,L"%ls \x00B7 %d%%",name,opacity);
 int right_w=wide?128:78;
 RECT mr={x,bar.top,bar.right-right_w,bar.bottom};
 text(dc,font_small,mid,mr,RGB(255,255,255),DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
 int bx=bar.right-right_w+4;
 bx+=hud_draw_prompt(dc,bx,y,20,PAD_B,L"Esc",ps)+6;
 RECT br={bx,bar.top,bar.right-10,bar.bottom};
 text(dc,font_small,wide?L"Back to Menu":L"Back",br,RGB(235,235,245),DT_LEFT|DT_VCENTER|DT_SINGLELINE);
}
/* "Shift+F4 Style · F4 Glass 45%", leaving out unassigned keys. */
static void hud_key_footer(wchar_t *out,size_t count,const wchar_t *style_word,int opacity,int photo){
 wchar_t style[40],glass[40];binding_hint(BIND_HUD_STYLE,style,40);binding_hint(BIND_HUD_GLASS,glass,38);
 swprintf(out,count,L"%ls%ls%ls%ls%lsGlass %d%%%ls",style,style[0]?L" ":L"",style[0]?style_word:L"",style[0]?L" \x00B7 ":L"",glass[0]?wcscat(glass,L" "):L"",opacity,photo?L" \x00B7 Tab Hide":L"");
}
static void hud_draw_chip_ex(HDC dc,RECT rc,const wchar_t *k,const wchar_t *v,uint32_t pad_bit,const wchar_t *kb_lbl,int ps,int accent,int green){
 rounded_box(dc,rc,9,accent?RGB(48,20,28):hud_chip_fill(),accent?paint_theme.accent:paint_theme.border);
 int pad_r=10;
 if(pad_bit||(kb_lbl&&kb_lbl[0])){
  int bw=(ps!=OVERLAY_ICONS_KEYBOARD&&pad_bit)?18:((int)wcslen(kb_lbl)*8+14);
  if(bw<22)bw=22;
  hud_draw_prompt(dc,rc.right-bw-6,rc.top+5,18,pad_bit,kb_lbl,ps);
  pad_r=bw+10;
 }
 RECT kr={rc.left+10,rc.top+1,rc.right-pad_r,rc.top+25};
 RECT vr={rc.left+10,rc.top+24,rc.right-10,rc.bottom-4};
 text(dc,font_small,k,kr,paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
 text(dc,font_main,v,vr,green?RGB(120,240,175):RGB(255,255,255),DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
}
static void hud_draw_slider_row(HDC dc,RECT rc,const wchar_t *lbl,const wchar_t *val,const wchar_t *key,float frac){
 if(frac<0.f)frac=0.f;if(frac>1.f)frac=1.f;
 RECT lr={rc.left,rc.top-2,rc.right-96,rc.top+22};
 RECT vr={rc.right-96,rc.top-2,rc.right,rc.top+22};
 text(dc,font_small,lbl,lr,paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
 text(dc,font_small,val,vr,RGB(255,255,255),DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
 int tl=rc.left,tr=rc.right-(key?64:0),ty=rc.top+26;
 RECT track={tl,ty,tr,ty+5};
 rounded_box(dc,track,3,RGB(34,42,58),RGB(50,60,82));
 int fw=(int)((tr-tl)*frac);if(fw>3){RECT fl={tl,ty,tl+fw,ty+5};rounded_box(dc,fl,3,paint_theme.accent,paint_theme.accent);}
 if(key){RECT kr={tr+6,rc.top+15,rc.right,rc.top+39};text(dc,font_small,key,kr,paint_theme.muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
}
static void hud_draw_fpv_tabs(HDC dc,RECT tr,int tab,int ps){
 static const wchar_t *tn[3]={L"CAMERA",L"FIGHTER",L"HUD"};
 int y=tr.top+(tr.bottom-tr.top-16)/2,lx=tr.left+4,rx=tr.right-24;
 if(ps!=OVERLAY_ICONS_KEYBOARD){
  controller_artwork_draw(dc,lx,y,20,16,PAD_LB,ps);
  controller_artwork_draw(dc,rx,y,20,16,PAD_RB,ps);
  lx+=26;rx-=6;
 }else{
  lx+=hud_draw_keycap(dc,lx,y-2,20,L"Q")+6;
  rx-=10;hud_draw_keycap(dc,rx,y-2,20,L"E");rx-=6;
 }
 int gap=6,tw=(rx-lx-2*gap)/3;
 for(int i=0;i<3;++i){
  RECT p={lx+i*(tw+gap),tr.top+2,lx+i*(tw+gap)+tw,tr.bottom-2};
  int act=(i==tab);
  rounded_box(dc,p,8,act?RGB(64,22,34):hud_chip_fill(),act?paint_theme.accent:paint_theme.border);
  text(dc,font_small,tn[i],p,act?RGB(255,255,255):paint_theme.muted,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
 }
}
static void hud_draw_fpv_footer(HDC dc,RECT ftr,int ps,int wide){
 int y=ftr.top+(ftr.bottom-ftr.top-20)/2,x=ftr.left+8;
 if(ps!=OVERLAY_ICONS_KEYBOARD){
  controller_artwork_draw(dc,x,y,20,20,0,ps);x+=24;
  RECT t1={x,ftr.top,x+(wide?120:84),ftr.bottom};text(dc,font_small,wide?L"\x25B2\x25BC Row  \x25C0\x25B6 Tune":L"\x25B2\x25BC / \x25C0\x25B6",t1,RGB(230,234,242),DT_LEFT|DT_VCENTER|DT_SINGLELINE);x+=(wide?126:86);
  if(wide){
   controller_artwork_draw(dc,x,y,20,20,PAD_Y,ps);x+=24;
   RECT t3={x,ftr.top,x+56,ftr.bottom};text(dc,font_small,L"Reset",t3,RGB(230,234,242),DT_LEFT|DT_VCENTER|DT_SINGLELINE);x+=60;
  }
  int bx=ftr.right-(wide?154:128);
  controller_artwork_draw(dc,bx,y,20,20,PAD_X,ps);
  RECT tx={bx+23,ftr.top,bx+66,ftr.bottom};text(dc,font_small,L"Menu",tx,RGB(220,225,235),DT_LEFT|DT_VCENTER|DT_SINGLELINE);
  bx+=wide?74:64;
  controller_artwork_draw(dc,bx,y,20,20,PAD_B,ps);
  RECT tb={bx+23,ftr.top,ftr.right-6,ftr.bottom};text(dc,font_small,L"Fight",tb,RGB(255,255,255),DT_LEFT|DT_VCENTER|DT_SINGLELINE);
 }else{
  x+=hud_draw_keycap(dc,x,y,20,L"Arrows")+6;
  RECT t1={x,ftr.top,x+78,ftr.bottom};text(dc,font_small,L"Tune",t1,RGB(230,234,242),DT_LEFT|DT_VCENTER|DT_SINGLELINE);x+=60;
  int bx=ftr.right-84;
  bx+=hud_draw_keycap(dc,bx,y,20,L"Esc")+6;
  RECT tb={bx,ftr.top,ftr.right-6,ftr.bottom};text(dc,font_small,L"Fight",tb,RGB(255,255,255),DT_LEFT|DT_VCENTER|DT_SINGLELINE);
 }
}
static void draw_fpv_hud(HDC dc,RECT r){
 EnterCriticalSection(&lock);MenuState s=menu;paint_theme=current_theme;frame_font_index=(preferences.font_size-16)/2;LeaveCriticalSection(&lock);
 float pitch=0.f,height_m=0.f,fwd_m=0.f,grapple_m=0.65f;int fov=90,hide_head=1,auto_tr=0;
 photo_mode_fpv_get_tune(&pitch,&height_m,&fwd_m,&fov,&grapple_m);
 photo_mode_fpv_get_extras(&hide_head,&auto_tr);
 int target=photo_mode_fpv_get(),eye_ok=photo_mode_fpv_eye_locked(),feel=photo_mode_fpv_get_feel();
 int ps=menu_display_icons(&s),preview=(s.visible&&s.hud_preview_mode==2);
 int style=(!preview&&s.fpv_hud_ghost)?5:s.fpv_hud_style;
 if(preview){
  target=s.fpv_mode;feel=s.fpv_head_feel;hide_head=s.fpv_hide_head;
  pitch=(float)s.fpv_pitch_deg;height_m=s.fpv_height_offset_cm*0.01f;fwd_m=s.fpv_fwd_offset_cm*0.01f;
  fov=(s.fpv_fov_deg>=60&&s.fpv_fov_deg<=110)?s.fpv_fov_deg:90;
  grapple_m=(s.fpv_grapple_cm<0)?0.f:(s.fpv_grapple_cm==0?0.65f:s.fpv_grapple_cm*0.01f);
 }
 static const wchar_t *feel_names[]={L"Gimbal",L"Natural",L"Helmet"};
 static const wchar_t *hud_names[]={L"Right",L"Bottom Right",L"Left",L"Bottom Left"};
 const wchar_t *feel_lbl=feel_names[(feel>=0&&feel<3)?feel:0];
 const wchar_t *hud_lbl=hud_names[(style>=0&&style<4)?style:0];
 HBRUSH bg=CreateSolidBrush(paint_theme.background);FillRect(dc,&r,bg);DeleteObject(bg);SetBkMode(dc,TRANSPARENT);
 COLORREF glass=hud_glass_fill();
 wchar_t f_lbl[24],h_lbl[24],fov_lbl[24],fwd_lbl[24],ht_lbl[24],pt_lbl[24],op_lbl[16],grp_lbl[24];
 swprintf(f_lbl,24,target==4?L"Ringside":target==3?L"Ref-Cam":target==2?L"Fighter 2":target==1?L"Fighter 1":L"Off");
 lstrcpyW(h_lbl,hide_head?L"Hidden":L"Visible");
 swprintf(fov_lbl,24,L"%d\x00B0",fov);
 swprintf(fwd_lbl,24,L"%+.2fm",0.24f+fwd_m);
 swprintf(ht_lbl,24,L"%+.2fm",height_m);
 swprintf(pt_lbl,24,L"%+.0f\x00B0",pitch);
 swprintf(op_lbl,16,L"%d%%",menu_hud_opacity(&s));
 if(grapple_m<0.05f)lstrcpyW(grp_lbl,L"Off");else swprintf(grp_lbl,24,L"%.2fm",grapple_m);
 const wchar_t *tab_k[4]={0};
 const wchar_t *tab_v[4]={0};
 float tab_frac[4]={-1.f,-1.f,-1.f,-1.f};
 int tab=(s.fpv_hud_tab>=0&&s.fpv_hud_tab<3)?s.fpv_hud_tab:0;
 int count=4;
 int sel=(s.fpv_hud_sel>=0&&s.fpv_hud_sel<count)?s.fpv_hud_sel:0;
 if(tab==0){
  tab_k[0]=L"Forward / Back";tab_v[0]=fwd_lbl;tab_frac[0]=(fwd_m+1.5f)/2.3f;
  tab_k[1]=L"Eye Height";tab_v[1]=ht_lbl;tab_frac[1]=(height_m+0.4f)/0.8f;
  tab_k[2]=L"Field of View";tab_v[2]=fov_lbl;tab_frac[2]=(fov-60.f)/50.f;
  tab_k[3]=L"Pitch Angle";tab_v[3]=pt_lbl;tab_frac[3]=(pitch+45.f)/90.f;
 }else if(tab==1){
  tab_k[0]=L"Active Fighter";tab_v[0]=f_lbl;
  tab_k[1]=L"Head Feel";tab_v[1]=feel_lbl;
  tab_k[2]=L"Hide Head";tab_v[2]=h_lbl;
  tab_k[3]=L"Grapple Exit";tab_v[3]=grp_lbl;
 }else{
  tab_k[0]=L"HUD Position";tab_v[0]=hud_lbl;
  tab_k[1]=L"Glass Opacity";tab_v[1]=op_lbl;tab_frac[1]=(menu_hud_opacity(&s)-20.f)/65.f;
  tab_k[2]=L"Show Cage";tab_v[2]=s.fpv_show_cage?L"Visible":L"Native";
  tab_k[3]=L"Keep in Fight";tab_v[3]=s.fpv_hud_pin?L"On":L"Off";
 }

 if(preview){
  RECT card={4,4,r.right-4,r.bottom-4};
  rounded_box(dc,card,16,glass,paint_theme.border);
  RECT acc={card.left+14,card.top+2,card.right-14,card.top+5};HBRUSH ab=CreateSolidBrush(paint_theme.accent);FillRect(dc,&acc,ab);DeleteObject(ab);
  RECT hdr={card.left+16,card.top+8,card.right-100,card.top+34};
  text(dc,font_main,L"FPV TUNER",hdr,RGB(255,255,255),DT_LEFT|DT_VCENTER|DT_SINGLELINE);
  RECT tag={card.right-104,card.top+8,card.right-14,card.top+34};
  text(dc,font_small,eye_ok?L"Eye-Lock":f_lbl,tag,eye_ok?RGB(120,240,175):paint_theme.accent,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
  RECT tabs_rc={card.left+10,card.top+36,card.right-10,card.top+64};
  hud_draw_fpv_tabs(dc,tabs_rc,tab,ps);
  int y=card.top+72;
  for(int i=0;i<count;++i){
   int foc=(i==sel),has_bar=(tab_frac[i]>=0.f);
   int rh=has_bar?44:40;
   RECT rr={card.left+10,y,card.right-10,y+rh};
   if(foc)rounded_box(dc,rr,8,RGB(48,20,28),paint_theme.accent);
   RECT lr={rr.left+10,rr.top+(has_bar?2:0),rr.right-134,rr.top+(has_bar?26:rh)};
   RECT vr={rr.right-134,rr.top+(has_bar?2:0),rr.right-10,rr.top+(has_bar?26:rh)};
   wchar_t vbuf[40];if(foc)swprintf(vbuf,40,L"\x25C0 %ls \x25B6",tab_v[i]);else lstrcpynW(vbuf,tab_v[i],40);
   text(dc,font_small,tab_k[i],lr,foc?RGB(255,255,255):paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
   text(dc,font_small,vbuf,vr,(tab==1&&i==2&&hide_head&&!foc)?RGB(120,240,175):RGB(255,255,255),DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
   if(has_bar){
    float f=tab_frac[i];if(f<0.f)f=0.f;if(f>1.f)f=1.f;
    int tl=rr.left+10,tr=rr.right-10,ty=rr.bottom-11;
    RECT track={tl,ty,tr,ty+5};rounded_box(dc,track,3,RGB(34,42,58),RGB(50,60,82));
    int fw=(int)((tr-tl)*f);if(fw>3){RECT fl={tl,ty,tl+fw,ty+5};rounded_box(dc,fl,3,paint_theme.accent,paint_theme.accent);}
   }
   y+=rh+4;
  }
  RECT ftr={card.left+8,card.bottom-34,card.right-8,card.bottom-8};
  hud_draw_fpv_footer(dc,ftr,ps,0);
  return;
 }

 /* Pinned compact passive HUD when Keep in Fight is On */
 RECT card={4,4,r.right-4,r.bottom-4};
 rounded_box(dc,card,16,glass,paint_theme.border);
 RECT acc={card.left+14,card.top+2,card.right-14,card.top+5};
 HBRUSH ab=CreateSolidBrush(paint_theme.accent);FillRect(dc,&acc,ab);DeleteObject(ab);
 RECT hdr={card.left+16,card.top+10,card.right-100,card.top+36};
 text(dc,font_main,L"FPV CAMERA",hdr,RGB(255,255,255),DT_LEFT|DT_VCENTER|DT_SINGLELINE);
 RECT tag={card.right-104,card.top+10,card.right-14,card.top+36};
 text(dc,font_small,eye_ok?L"Eye-Lock":f_lbl,tag,eye_ok?RGB(120,240,175):paint_theme.accent,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
 RECT row_h={card.left+16,card.top+40,card.right-16,card.top+64};
 wchar_t head_key[40],feel_key[40],keys_label[110];binding_hint(BIND_FPV_HEAD,head_key,40);binding_hint(BIND_FPV_FEEL,feel_key,40);
 swprintf(keys_label,110,L"Head%ls%ls%ls / Feel%ls%ls%ls",head_key[0]?L" (":L"",head_key,head_key[0]?L")":L"",feel_key[0]?L" (":L"",feel_key,feel_key[0]?L")":L"");
 RECT keys_row=row_h;keys_row.right-=110;text(dc,font_small,keys_label,keys_row,paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
 wchar_t hf[40];swprintf(hf,40,L"%ls \x00B7 %ls",hide_head?L"Off":L"On",feel_lbl);
 text(dc,font_small,hf,row_h,hide_head?RGB(120,240,175):RGB(255,255,255),DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
 int y=card.top+70;
 RECT s1={card.left+16,y,card.right-16,y+38};hud_draw_slider_row(dc,s1,L"Forward / Back",fwd_lbl,L"[ / ]",(fwd_m+1.5f)/2.3f);y+=44;
 RECT s2={card.left+16,y,card.right-16,y+38};hud_draw_slider_row(dc,s2,L"Eye Height",ht_lbl,L"Ins/Del",(height_m+0.4f)/0.8f);y+=44;
 RECT s3={card.left+16,y,card.right-16,y+38};hud_draw_slider_row(dc,s3,L"Field of View",fov_lbl,L"+ / -",(fov-60.f)/50.f);y+=44;
 RECT s4={card.left+16,y,card.right-16,y+38};hud_draw_slider_row(dc,s4,L"Pitch Angle",pt_lbl,L"PgU/D",(pitch+45.f)/90.f);
 RECT ftr={card.left+16,card.bottom-29,card.right-16,card.bottom-5};
 wchar_t ftr_t[96];hud_key_footer(ftr_t,96,L"Pos",menu_hud_opacity(&s),0);
 text(dc,font_small,ftr_t,ftr,paint_theme.muted,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
}
static void draw_photo_help(HDC dc,RECT r){
 EnterCriticalSection(&lock);MenuState s=menu;OverlayPreferences prefs=preferences;paint_theme=current_theme;frame_font_index=(prefs.font_size-16)/2;wchar_t message[120];message[0]=0;if(!screenshot_capturing()&&GetTickCount64()<toast_until)lstrcpynW(message,status_text,120);LeaveCriticalSection(&lock);
 int ps_hud=menu_display_icons(&s),preview=(s.visible&&s.hud_preview_mode==1);
 int pstyle=s.photo_hud_style;
 wchar_t page_hint[40],shot_hint[40];binding_key_hint(prefs.actions[BIND_PHOTO_PAGE].key,page_hint,40);binding_key_hint(prefs.actions[BIND_SCREENSHOT].key,shot_hint,40);
 const wchar_t *page_cap=page_hint[0]?page_hint:L"-",*shot_cap=shot_hint[0]?shot_hint:L"-";
 RECT preview_bar={4,r.bottom-38,r.right-4,r.bottom-4};
 if(preview){
  HBRUSH pbg=CreateSolidBrush(paint_theme.background);FillRect(dc,&r,pbg);DeleteObject(pbg);SetBkMode(dc,TRANSPARENT);
  r.bottom-=42;
 }
 if(pstyle>=0&&pstyle<=3&&(preview||s.photo_panel_page==0)){
  HBRUSH bg=CreateSolidBrush(paint_theme.background);FillRect(dc,&r,bg);DeleteObject(bg);SetBkMode(dc,TRANSPARENT);
  COLORREF glass=hud_glass_fill();
  wchar_t fov_s[20];swprintf(fov_s,20,L"%d\x00B0",s.photo_fov);
  const wchar_t *act_s=s.photo_frozen?L"Frozen":L"Live";
  const wchar_t *hud_s=s.photo_hud?L"Hidden":L"Visible";
  const wchar_t *cag_s=s.photo_cage?L"Visible":L"Native";
  if(pstyle==3){
   RECT card={4,4,r.right-4,r.bottom-4};
   rounded_box(dc,card,16,glass,paint_theme.border);
   RECT dot={card.left+16,card.top+13,card.left+24,card.top+21};
   HBRUSH ab=CreateSolidBrush(paint_theme.accent);FillRect(dc,&dot,ab);DeleteObject(ab);
   RECT hdr={card.left+32,card.top+5,card.left+360,card.top+29};
   text(dc,font_small,message[0]?message:L"PHOTO MODE  \x00B7  CAMERA",hdr,message[0]?paint_theme.accent:RGB(255,255,255),DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
   wchar_t phint[96];hud_key_footer(phint,96,L"Style",menu_hud_opacity(&s),1);
   RECT keys={card.left+360,card.top+5,card.right-16,card.top+29};
   text(dc,font_small,phint,keys,paint_theme.muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
   int gap=8,cw=(card.right-card.left-28-4*gap)/5,y0=card.top+36,y1=card.bottom-12;
   const wchar_t *ks[5]={L"ACTION",L"LENS FOV",L"FIGHT HUD",L"CAGE MESH",L"FX / MARK"};
   const uint32_t pbits[5]={PAD_A,PAD_LT,PAD_UP,PAD_RIGHT,PAD_MENU};
   const wchar_t *kbs[5]={L"P",L"PgUp",L"H",L"C",page_cap};
   const wchar_t *vs[5]={act_s,fov_s,hud_s,cag_s,L"Next Page"};
   for(int i=0;i<5;++i){
    int cx=card.left+14+i*(cw+gap);
    RECT cr={cx,y0,cx+cw,y1};
    hud_draw_chip_ex(dc,cr,ks[i],vs[i],pbits[i],kbs[i],ps_hud,i==1,i==0&&!s.photo_frozen);
   }
   if(preview)hud_draw_preview_bar(dc,preview_bar,0,pstyle,menu_hud_opacity(&s),ps_hud);
   return;
  }
  /* Glass Card (pstyle==0 Right, 1 Bottom-R, 2 Left) */
  RECT card={4,4,r.right-4,r.bottom-4};
  rounded_box(dc,card,16,glass,paint_theme.border);
  RECT acc={card.left+14,card.top+2,card.right-14,card.top+5};
  HBRUSH ab=CreateSolidBrush(paint_theme.accent);FillRect(dc,&acc,ab);DeleteObject(ab);
  RECT hdr={card.left+16,card.top+10,card.right-80,card.top+36};
  text(dc,font_main,L"PHOTO MODE",hdr,RGB(255,255,255),DT_LEFT|DT_VCENTER|DT_SINGLELINE);
  RECT tag={card.right-84,card.top+10,card.right-14,card.top+36};
  text(dc,font_small,L"1 / 4",tag,paint_theme.accent,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
  int y=card.top+44;
  struct { const wchar_t *l,*v,*kb; uint32_t bit; } rows[]={
   {L"Action",act_s,L"P",PAD_A},
   {L"Fight HUD",hud_s,L"H",PAD_UP},
   {L"Cage Mesh",cag_s,L"C",PAD_RIGHT},
   {L"Screenshot",L"Snap",shot_cap,0x8000},
   {L"Up / Down",L"Elev",L"U/O",PAD_LB},
   {L"FX & Mark",L"Page",page_cap,PAD_MENU},
   {L"Exit Photo",L"Back",L"Esc",PAD_B}
  };
  for(int i=0;i<7;++i){
   int bw=hud_draw_prompt(dc,card.left+14,y+4,20,rows[i].bit,rows[i].kb,ps_hud);
   RECT lr={card.left+20+bw,y,card.right-96,y+28};
   RECT vr={card.right-96,y,card.right-16,y+28};
   text(dc,font_small,rows[i].l,lr,paint_theme.muted,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
   text(dc,font_small,rows[i].v,vr,i==0&&s.photo_frozen?RGB(255,215,120):RGB(255,255,255),DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
   y+=34;
  }
  RECT fr={card.left+16,y+4,card.right-16,y+42};
  hud_draw_slider_row(dc,fr,L"Lens FOV",fov_s,ps_hud==OVERLAY_ICONS_KEYBOARD?L"PgUp":(ps_hud==OVERLAY_ICONS_PLAYSTATION?L"L2/R2":L"LT/RT"),(s.photo_fov-20.f)/100.f);
  RECT ftr={card.left+16,card.bottom-30,card.right-16,card.bottom-6};
  wchar_t pftr[96];hud_key_footer(pftr,96,L"Style",menu_hud_opacity(&s),1);
  text(dc,font_small,message[0]?message:pftr,ftr,message[0]?paint_theme.accent:paint_theme.muted,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
  if(preview)hud_draw_preview_bar(dc,preview_bar,0,pstyle,menu_hud_opacity(&s),ps_hud);
  return;
 }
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
 int ps=menu_display_icons(&s);
 const wchar_t *page_key=page_hint[0]?page_hint:L"Use controller Menu";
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
 if(preview)hud_draw_preview_bar(dc,preview_bar,0,pstyle,menu_hud_opacity(&s),ps_hud);
}
#endif
