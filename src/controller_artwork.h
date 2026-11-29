#ifndef UFC6_CONTROLLER_ARTWORK_H
#define UFC6_CONTROLLER_ARTWORK_H
/* Exact authored vector geometry; embedded so installation needs no loose image files. */
typedef struct {unsigned char op;int xy[6];} ControllerArtCommand;
typedef struct {const ControllerArtCommand *commands;unsigned count;unsigned rgb;} ControllerArtPath;
typedef struct {const ControllerArtPath *paths;unsigned count;int left,top,right,bottom;} ControllerArtAsset;
#include "controller_artwork_data.h"
#include "klps_overlay_icons.h"
static int controller_klps_draw(HDC dc,int x,int y,int width,int height,uint32_t bit,int ps){
    const KlpsOverlayIcon *table=ps?klps_overlay_icons_ps:klps_overlay_icons_xbox;
    size_t count=ps?(sizeof(klps_overlay_icons_ps)/sizeof(klps_overlay_icons_ps[0])):(sizeof(klps_overlay_icons_xbox)/sizeof(klps_overlay_icons_xbox[0]));
    const KlpsOverlayIcon *icon=NULL;
    for(size_t i=0;i<count;++i){
        if(table[i].bit==bit){icon=&table[i];break;}
    }
    if(!icon)return 0;
    BITMAPINFO bmi={0};
    bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth=icon->width;
    bmi.bmiHeader.biHeight=-icon->height;
    bmi.bmiHeader.biPlanes=1;
    bmi.bmiHeader.biBitCount=32;
    bmi.bmiHeader.biCompression=BI_RGB;
    void *bits=NULL;
    HDC mem=CreateCompatibleDC(dc);
    if(!mem)return 0;
    HBITMAP dib=CreateDIBSection(mem,&bmi,DIB_RGB_COLORS,&bits,NULL,0);
    if(!dib||!bits){if(dib)DeleteObject(dib);DeleteDC(mem);return 0;}
    memcpy(bits,icon->bgra,(size_t)icon->width*icon->height*sizeof(uint32_t));
    HGDIOBJ old=SelectObject(mem,dib);
    int dw=width>4?width-2:width,dh=height>4?height-2:height;
    double sx=(double)dw/icon->width,sy=(double)dh/icon->height,sc=sx<sy?sx:sy;
    int rw=(int)(icon->width*sc+0.5),rh=(int)(icon->height*sc+0.5);
    if(rw<1)rw=1;
    if(rh<1)rh=1;
    int rx=x+(width-rw)/2,ry=y+(height-rh)/2;
    int old_mode=SetStretchBltMode(dc,HALFTONE);
    BLENDFUNCTION bf={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    BOOL ok=GdiAlphaBlend(dc,rx,ry,rw,rh,mem,0,0,icon->width,icon->height,bf);
    SetStretchBltMode(dc,old_mode);
    SelectObject(mem,old);DeleteObject(dib);DeleteDC(mem);
    return ok?1:0;
}
static int controller_keyboard_keycap(HDC dc,int x,int y,int width,int height,uint32_t bit){
    const wchar_t *label=bit==0?L"WASD":bit==0x400?L"Q":bit==0x800?L"E":bit==8?L"F10":
        bit==0x10?L"↑":bit==0x40?L"↓":bit==0x80?L"←":bit==0x20?L"→":
        bit==0x2000?L"Esc":bit==0x4000?L"Ent":bit==2?L"LS":bit==4?L"RS":
        bit==0x8000?L"X":bit==0x1000?L"Y":NULL;
    if(!label)return 0;
    int saved=SaveDC(dc);if(!saved)return 0;
    HPEN pen=CreatePen(PS_SOLID,1,RGB(157,174,195));
    HBRUSH brush=CreateSolidBrush(RGB(30,38,50));
    HFONT font=CreateFontW(-(bit==0?9:height<23?10:12),0,0,0,FW_SEMIBOLD,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    if(!pen||!brush||!font){if(pen)DeleteObject(pen);if(brush)DeleteObject(brush);if(font)DeleteObject(font);RestoreDC(dc,saved);return 0;}
    SelectObject(dc,pen);SelectObject(dc,brush);SelectObject(dc,font);
    RoundRect(dc,x+1,y+1,x+width-1,y+height-1,5,5);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(235,241,249));
    RECT box={x+2,y+1,x+width-2,y+height-1};DrawTextW(dc,label,-1,&box,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    RestoreDC(dc,saved);DeleteObject(font);DeleteObject(brush);DeleteObject(pen);return 1;
}
static int controller_trigger_badge(HDC dc,int x,int y,int width,int height,uint32_t bit,int ps){
    const wchar_t *label=NULL;
    if(bit==0x1000000u)label=ps==2?L"Z":ps==1?L"L2":L"LT";
    else if(bit==0x2000000u)label=ps==2?L"C":ps==1?L"R2":L"RT";
    if(!label)return 0;
    int saved=SaveDC(dc);if(!saved)return 0;
    HPEN pen=CreatePen(PS_SOLID,1,RGB(175,190,210));
    HBRUSH brush=CreateSolidBrush(RGB(36,44,58));
    HFONT font=CreateFontW(-(height<18?10:11),0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    if(!pen||!brush||!font){if(pen)DeleteObject(pen);if(brush)DeleteObject(brush);if(font)DeleteObject(font);RestoreDC(dc,saved);return 0;}
    SelectObject(dc,pen);SelectObject(dc,brush);SelectObject(dc,font);
    RoundRect(dc,x+1,y+1,x+width-1,y+height-1,6,6);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(242,246,252));
    RECT box={x+1,y,x+width-1,y+height};DrawTextW(dc,label,-1,&box,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    RestoreDC(dc,saved);DeleteObject(font);DeleteObject(brush);DeleteObject(pen);return 1;
}
static int controller_artwork_draw(HDC dc,int x,int y,int width,int height,uint32_t bit,int ps){
    if(bit==0x1000000u||bit==0x2000000u)return controller_trigger_badge(dc,x,y,width,height,bit,ps);
    if(ps==2)return controller_keyboard_keycap(dc,x,y,width,height,bit);
    if(controller_klps_draw(dc,x,y,width,height,bit,ps))return 1;
    static const uint32_t bits[]={2,4,0x400,0x800,8,0x10,0x40,0x80,0x20,0x1000,0x2000,0x4000,0x8000,0};
    unsigned index=0;for(;index<14&&bits[index]!=bit;++index){}if(index==14)return 0;
    const ControllerArtAsset *asset=controller_art_assets[ps!=0][index];
    FLOAT sx=(FLOAT)(width-2)/(asset->right-asset->left),sy=(FLOAT)(height-2)/(asset->bottom-asset->top),scale=sx<sy?sx:sy;
    XFORM xf={scale,0,0,scale,x+(width-(asset->right-asset->left)*scale)/2-asset->left*scale,y+(height-(asset->bottom-asset->top)*scale)/2-asset->top*scale};
    int saved=SaveDC(dc);if(!saved)return 0;
    if(!SetGraphicsMode(dc,GM_ADVANCED)||!SetWorldTransform(dc,&xf)){RestoreDC(dc,saved);return 0;}
    SetPolyFillMode(dc,WINDING);int ok=1;
    for(unsigned p=0;p<asset->count&&ok;++p){const ControllerArtPath *path=&asset->paths[p];ok=BeginPath(dc)!=0;
        for(unsigned i=0;i<path->count&&ok;++i){const ControllerArtCommand *c=&path->commands[i];
            if(c->op==0)ok=MoveToEx(dc,c->xy[0],c->xy[1],NULL)!=0;
            else if(c->op==1)ok=LineTo(dc,c->xy[0],c->xy[1])!=0;
            else if(c->op==2){POINT points[]={{c->xy[0],c->xy[1]},{c->xy[2],c->xy[3]},{c->xy[4],c->xy[5]}};ok=PolyBezierTo(dc,points,3)!=0;}
            else ok=CloseFigure(dc)!=0;
        }
        if(!ok){AbortPath(dc);break;}ok=EndPath(dc)!=0;
        COLORREF color=RGB((path->rgb>>16)&255,(path->rgb>>8)&255,path->rgb&255);
        if(path->rgb==0xffffffu){
            color=RGB(232,238,247);
            if(bit==0x4000)color=ps?RGB(134,192,255):RGB(139,218,100);
            else if(bit==0x2000)color=ps?RGB(244,135,148):RGB(242,105,103);
            else if(bit==0x8000)color=ps?RGB(225,155,227):RGB(111,180,255);
            else if(bit==0x1000)color=ps?RGB(137,221,180):RGB(242,214,104);
        }
        HBRUSH brush=CreateSolidBrush(color);if(!brush){AbortPath(dc);ok=0;break;}HGDIOBJ previous=SelectObject(dc,brush);if(ok)ok=FillPath(dc)!=0;SelectObject(dc,previous);DeleteObject(brush);
    }
    RestoreDC(dc,saved);return ok;
}
#endif
