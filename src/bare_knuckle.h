#ifndef UFC6_BARE_KNUCKLE_H
#define UFC6_BARE_KNUCKLE_H
enum { BARE_OFF, BARE_WAITING, BARE_SCANNING, BARE_READY, BARE_CONFLICT, BARE_UNSUPPORTED };
#ifdef UFC4_OVERLAY
static inline void bare_knuckle_tick(int enabled,int fight_ready){(void)enabled;(void)fight_ready;}
static inline int bare_knuckle_state(void){return BARE_UNSUPPORTED;}
#else
/* Changes fighter assembly for the next fresh match, never a mesh already built. */
void bare_knuckle_tick(int enabled,int fight_ready);
int bare_knuckle_state(void);
#endif
#endif
