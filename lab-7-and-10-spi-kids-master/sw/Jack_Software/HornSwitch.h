#ifndef __HORNSWITCH_H__
#define __HORNSWITCH_H__

#include <stdint.h>

void HornSwitch_Init(void);
uint8_t HornSwitch_Pressed(void);
uint8_t HornSwitch_WasPressed(void);

#endif
