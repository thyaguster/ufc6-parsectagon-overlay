#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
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
/* A pad registration: mov rax,"NID" ... lea r8,[callback]. */
static void fixture(unsigned char *text,int build){
    memset(text,0xcc,0x1000);
    const char *nids[]={"YndgXqQV","q1cHNfGy"};
    for(int i=0;i<2;++i){
        unsigned char *at=text+0x200+i*0x180;at[0]=0x48;at[1]=0xb8;memcpy(at+2,nids[i],8);
        at+=0x80;at[0]=0x4c;at[1]=0x8d;at[2]=0x05;int rel=(int)((text+0x800+i*0x100)-(at+7));memcpy(at+3,&rel,4);
    }
    static const unsigned char state[2][33]={
        {0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x53,0x48,0x81,0xec,0x88,0,0,0,0x48,0x8d,0xac,0x24,0x80,0,0,0,0x48,0xc7,0x45,0,0xfe,0xff,0xff,0xff},
        {0x55,0x41,0x57,0x41,0x56,0x53,0x48,0x81,0xec,0x88,0,0,0,0x48,0x8b,0x05,0x2c,0x57,0x17,0x03,0x48,0x85,0xc0,0x0f,0x85,0x23,1,0,0,0xe8,0x2e,0x70,0xc5}};
    static const unsigned char read[2][42]={
        {0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x53,0xb8,0x48,0x16,0,0,0xe8,0x4c,0x64,0x1e,1,0x48,0x29,0xc4,0x48,0x8d,0xac,0x24,0x80,0,0,0,0x48,0xc7,0x85,0xc0,0x15,0,0,0xfe,0xff,0xff,0xff},
        {0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x53,0xb8,0x38,0x16,0,0,0xe8,0xcc,0x68,0xa6,0,0x48,0x29,0xc4,0x41,0x89,0xd6,0x48,0x8b,0x05,0x7f,0x46,0x17,3}};
    memcpy(text+0x800,state[build],sizeof(state[0]));memcpy(text+0x900,read[build],sizeof(read[0]));
}
static void find_builds(void){
    static unsigned char text[0x1000];size_t state,read;
    for(int build=0;build<2;++build){
        fixture(text,build);
        assert(southpaw_input_test_find(text,sizeof(text),&state,&read)==(build?20:17));assert(state==0x800&&read==0x900);
        text[0x905]^=1;assert(!southpaw_input_test_find(text,sizeof(text),&state,&read)); /* unknown code stays untouched */
    }
}
/* Pass real southpaw.exe paths to check a new Southpaw release. */
static int scan_exe(const char *path){
    FILE *file=fopen(path,"rb");assert(file);fseek(file,0,SEEK_END);long size=ftell(file);rewind(file);
    unsigned char *data=malloc((size_t)size);assert(data&&fread(data,1,(size_t)size,file)==(size_t)size);fclose(file);
    const IMAGE_NT_HEADERS64 *nt=(const IMAGE_NT_HEADERS64*)(data+((const IMAGE_DOS_HEADER*)data)->e_lfanew);
    const IMAGE_SECTION_HEADER *s=IMAGE_FIRST_SECTION(nt);size_t state=0,read=0;int found=0;
    for(unsigned i=0;i<nt->FileHeader.NumberOfSections&&!found;++i)if(!memcmp(s[i].Name,".text",5))
        {found=southpaw_input_test_find(data+s[i].PointerToRawData,s[i].SizeOfRawData,&state,&read);state+=s[i].VirtualAddress;read+=s[i].VirtualAddress;}
    printf("%s: %s state=%zx read=%zx copied=%d\n",path,found?"supported":"UNKNOWN BUILD",state,read,found);free(data);return !found;
}
int main(int argc,char **argv){
    if(argc>1){int bad=0;for(int i=1;i<argc;++i)bad|=scan_exe(argv[i]);return bad;}
    find_builds();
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
    puts("PASS: both Southpaw pad layouts found, SysV pad capture, returned packet bounds, error/pass-through preservation, keyboard repeat and close-key draining.");
    return 0;
}
