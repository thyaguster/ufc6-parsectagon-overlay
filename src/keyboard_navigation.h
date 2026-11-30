#ifndef UFC6_KEYBOARD_NAVIGATION_H
#define UFC6_KEYBOARD_NAVIGATION_H
#include <stdint.h>
/* Uses the same PAD_* actions as controller navigation. Caller polls while
 * closed too, so a held key cannot become a fresh action on opening. */
typedef struct {uint32_t previous,repeat;uint64_t next;} KeyboardNavigation;
static uint32_t keyboard_navigation_step(KeyboardNavigation *s,uint32_t held,uint64_t now,int enabled){
    uint32_t pressed=held&~s->previous;s->previous=held;
    if(!enabled){s->repeat=0;s->next=0;return 0;}
    const uint32_t order[]={PAD_B,PAD_LB,PAD_RB,PAD_LT,PAD_RT,PAD_UP,PAD_DOWN,PAD_LEFT,PAD_RIGHT,PAD_A};
    for(unsigned i=0;i<sizeof(order)/sizeof(order[0]);++i)if(pressed&order[i]){
        s->repeat=order[i]&(PAD_UP|PAD_DOWN|PAD_LEFT|PAD_RIGHT);s->next=now+350;return order[i];
    }
    if(s->repeat&&(held&s->repeat)&&now>=s->next){s->next=now+85;return s->repeat;}
    if(!(held&s->repeat))s->repeat=0;
    return 0;
}
#endif
