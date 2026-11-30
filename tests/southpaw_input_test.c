#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "southpaw_input.h"
#include "menu_state.h"
#include "keyboard_navigation.h"

static unsigned char reference[240];
static int state_result,read_result;
static int __attribute__((sysv_abi)) state_original(int handle,void *data){assert(handle==7);if(data)memcpy(data,reference,120);return state_result;}
static int __attribute__((sysv_abi)) read_original(int handle,void *data,int count){assert(handle==7);assert(count==2);if(data)memcpy(data,reference,240);return read_result;}
static void assert_neutral(const unsigned char *data,const unsigned char *before){
    unsigned buttons;memcpy(&buttons,data,4);assert(!buttons);
    for(int i=4;i<8;++i)assert(data[i]==128);
    assert(!data[8]&&!data[9]&&!data[52]);
    float quaternion_w;memcpy(&quaternion_w,data+24,4);assert(quaternion_w==1.f);
    assert(!memcmp(data+53,before+53,67)); /* connection/time/extension untouched */
    assert(!memcmp(data+10,before+10,2));
}
int main(void){
    for(unsigned i=0;i<sizeof(reference);++i)reference[i]=(unsigned char)(i*7+3);
    unsigned char data[240];southpaw_input_test_originals(state_original,read_original);
    southpaw_input_block(0);state_result=0;
    assert(southpaw_input_test_state(7,data)==0);assert(!memcmp(data,reference,120));
    southpaw_input_block(1);assert(southpaw_input_test_state(7,data)==0);assert_neutral(data,reference);
    state_result=-13;assert(southpaw_input_test_state(7,data)==-13);assert(!memcmp(data,reference,120));
    read_result=2;assert(southpaw_input_test_read(7,data,2)==2);assert_neutral(data,reference);assert_neutral(data+120,reference+120);
    read_result=1;assert(southpaw_input_test_read(7,data,2)==1);assert_neutral(data,reference);assert(!memcmp(data+120,reference+120,120));
    read_result=-9;assert(southpaw_input_test_read(7,data,2)==-9);assert(!memcmp(data,reference,240));
    southpaw_input_block(0);read_result=2;assert(southpaw_input_test_read(7,data,2)==2);assert(!memcmp(data,reference,240));
    KeyboardNavigation nav={0};
    assert(!keyboard_navigation_step(&nav,PAD_A,100,0));
    assert(!keyboard_navigation_step(&nav,PAD_A,120,1)); /* held during opening */
    assert(!keyboard_navigation_step(&nav,0,140,1));
    assert(keyboard_navigation_step(&nav,PAD_DOWN,160,1)==PAD_DOWN);
    assert(!keyboard_navigation_step(&nav,PAD_DOWN,509,1));
    assert(keyboard_navigation_step(&nav,PAD_DOWN,510,1)==PAD_DOWN);
    assert(!keyboard_navigation_step(&nav,PAD_DOWN,520,1));
    assert(!keyboard_navigation_step(&nav,0,530,1));
    assert(keyboard_navigation_step(&nav,PAD_RB,540,1)==PAD_RB);
    assert(!keyboard_navigation_step(&nav,PAD_RB,1000,1)); /* no repeated Tab */
    assert(keyboard_navigation_step(&nav,PAD_B,1010,1)==PAD_B);
    MenuState menu={0};menu_show(&menu);menu.armed=1;
    menu_close(&menu,MENU_RESUME);assert(menu.draining);
    menu_tick(&menu,PAD_A,1100,1);assert(menu.draining);
    menu_tick(&menu,0,1200,1);assert(!menu.draining);
    puts("PASS: SysV pad capture, returned packet bounds, error/pass-through preservation, keyboard repeat and close-key draining.");
    return 0;
}
