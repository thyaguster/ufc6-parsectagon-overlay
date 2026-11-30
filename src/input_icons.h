#ifndef UFC_INPUT_ICONS_H
#define UFC_INPUT_ICONS_H
#include <stdint.h>
/* Observe separate, shared, read-only HID handles. Never register Raw Input:
 * a process-wide registration would replace SDL's input destination. */
void input_icons_start(void);
uint32_t input_icons_sony_serial(void);
int input_icons_sony_recent(uint32_t now);
#endif
