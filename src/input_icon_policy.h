#ifndef UFC_INPUT_ICON_POLICY_H
#define UFC_INPUT_ICON_POLICY_H
/* Styles match OVERLAY_ICONS_XBOX/PLAYSTATION/KEYBOARD. A Sony event may
 * duplicate through XInput, so keep Sony for that brief delivery window. */
static inline int input_icon_choice(int previous,int keyboard,int pad,int sony,int sony_recent){
    if(keyboard)return 2;
    if(sony||(pad&&sony_recent))return 1;
    return pad?0:previous;
}
#endif
