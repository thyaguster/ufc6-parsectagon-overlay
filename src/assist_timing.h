#ifndef ASSIST_TIMING_H
#define ASSIST_TIMING_H
#include <math.h>
#include <wchar.h>

/* Duration is the native assist event's maximum duration, not a measured
 * denial acceptance window. Keep these experimental controls independent. */
typedef struct { int mode, speed_percent, duration_percent; } AssistTiming;
enum { ASSIST_PRESET_COUNT=8, ASSIST_PRESET_CUSTOM=7 };
static inline AssistTiming assist_timing_normalize(int mode,int speed,int duration){
    AssistTiming c={mode>=0&&mode<=4?mode:0,
        speed>=25&&speed<=100&&speed%5==0?speed:100,
        duration>=50&&duration<=200&&duration%5==0?duration:100};
    return c;
}
static inline unsigned assist_timing_pack(AssistTiming c){
    c=assist_timing_normalize(c.mode,c.speed_percent,c.duration_percent);
    return (unsigned)c.mode|((unsigned)c.speed_percent<<3)|((unsigned)c.duration_percent<<10);
}
static inline AssistTiming assist_timing_unpack(unsigned bits){
    return assist_timing_normalize(bits&7,(bits>>3)&127,(bits>>10)&255);
}
static inline const wchar_t *assist_timing_speed_label(int mode){
    static const wchar_t *names[]={L"Default",L"50%",L"75%",L"100% Real-Time",L"Custom"};
    return names[mode>=0&&mode<=4?mode:0];
}
static inline int assist_timing_preset(AssistTiming c){
    c=assist_timing_normalize(c.mode,c.speed_percent,c.duration_percent);
    if(c.duration_percent==100&&c.mode<=3)return c.mode;
    if(c.mode==3){if(c.duration_percent==125)return 4;if(c.duration_percent==150)return 5;if(c.duration_percent==200)return 6;}
    return ASSIST_PRESET_CUSTOM;
}
static inline const wchar_t *assist_timing_preset_label(int preset){
    static const wchar_t *names[]={L"Stock",L"50% / 100%",L"75% / 100%",L"100% / 100%",L"100% / 125%",L"100% / 150%",L"100% / 200%",L"Custom"};
    return names[preset>=0&&preset<ASSIST_PRESET_COUNT?preset:0];
}
static inline AssistTiming assist_timing_select_preset(int preset,AssistTiming current){
    AssistTiming c=assist_timing_normalize(current.mode,current.speed_percent,current.duration_percent);
    if(preset>=0&&preset<=3){c.mode=preset;c.duration_percent=100;}
    else if(preset>=4&&preset<=6){static const int durations[]={125,150,200};c.mode=3;c.duration_percent=durations[preset-4];}
    else if(preset==ASSIST_PRESET_CUSTOM){
        if(c.mode!=4)c.speed_percent=c.mode==1?50:c.mode==2?75:100;
        c.mode=4;
    }
    return c;
}
static inline int assist_timing_step(int value,int lo,int hi,int direction){
    value+=direction*5;return value<lo?hi:value>hi?lo:value;
}
static inline void assist_timing_override(AssistTiming c,unsigned group,float *amount,float *max_sec){
    if(!group)return;
    c=assist_timing_normalize(c.mode,c.speed_percent,c.duration_percent);
    if(c.mode>0&&isfinite(*amount)&&*amount>0.f&&*amount<=1.f){
        static const float speeds[]={0.f,.5f,.75f,1.f};
        *amount=c.mode==4?(float)c.speed_percent/100.f:speeds[c.mode];
    }
    if(c.duration_percent!=100&&isfinite(*max_sec)&&*max_sec>0.f){
        float adjusted=*max_sec*((float)c.duration_percent/100.f);
        if(isfinite(adjusted)&&adjusted>0.f)*max_sec=adjusted;
    }
}
#endif
