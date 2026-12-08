#define NATIVE_CAMERA_TEST
#include "../src/photo_mode.c"
#undef NDEBUG
#include <assert.h>
#include <float.h>
static float seen_amount,seen_cap;
static unsigned seen_context,seen_group,calls;
static void __attribute__((sysv_abi)) capture(uintptr_t self,uintptr_t target,uintptr_t opp,uintptr_t asset,unsigned context,unsigned group,float amount,float cap){
 assert(self==1&&target==2&&opp==3&&asset==4);calls++;seen_context=context;seen_group=group;seen_amount=amount;seen_cap=cap;
}
static void invoke(unsigned group,float amount,float cap){
 unsigned before=calls;hooked_td_begin(1,2,3,4,123,group,amount,cap);
 assert(calls==before+1&&seen_context==123&&seen_group==group);
}
int main(void){
 (void)update;orig_td_begin=capture;
 photo_mode_set_assist_timing(0,100,100);invoke(7,.2f,3.25f);assert(seen_amount==.2f&&seen_cap==3.25f);
 for(int mode=1;mode<=3;mode++){
  photo_mode_set_assist_timing(mode,100,100);invoke(7,.2f,3.25f);
  assert(seen_amount==(mode==1?.5f:mode==2?.75f:1.f)&&seen_cap==3.25f);
 }
 photo_mode_set_assist_timing(4,85,125);invoke(7,.2f,4.f);assert(fabsf(seen_amount-.85f)<1e-6f&&seen_cap==5.f);
 invoke(0,.2f,4.f);assert(seen_amount==.2f&&seen_cap==4.f);
 photo_mode_set_assist_timing(0,100,150);invoke(7,.2f,4.f);assert(seen_amount==.2f&&seen_cap==6.f);
 invoke(7,.2f,0.f);assert(seen_cap==0.f);invoke(7,.2f,-1.f);assert(seen_cap==-1.f);
 invoke(7,.2f,INFINITY);assert(isinf(seen_cap));invoke(7,.2f,NAN);assert(isnan(seen_cap));
 photo_mode_set_assist_timing(3,100,200);invoke(7,.2f,FLT_MAX);assert(seen_cap==FLT_MAX);
 invoke(7,0.f,4.f);assert(seen_amount==0.f);invoke(7,NAN,4.f);assert(isnan(seen_amount));
 photo_mode_set_assist_timing(-1,500,-4);invoke(7,.2f,4.f);assert(seen_amount==.2f&&seen_cap==4.f);
 for(int preset=0;preset<ASSIST_PRESET_CUSTOM;preset++){
  AssistTiming c=assist_timing_select_preset(preset,(AssistTiming){4,85,115});
  assert(assist_timing_preset(c)==preset);
  AssistTiming decoded=assist_timing_unpack(assist_timing_pack(c));
  assert(decoded.mode==c.mode&&decoded.speed_percent==c.speed_percent&&decoded.duration_percent==c.duration_percent);
 }
 photo_mode_set_no_slowmo_assists(2);invoke(7,.2f,4.f);assert(seen_amount==.75f&&seen_cap==4.f);
 puts("PASS: native assist hook forwards every identity/context argument and preserves Stock/group-zero/sentinel durations; speed, independent cap, custom values, overflow and atomic preset configurations verified.");return 0;
}
