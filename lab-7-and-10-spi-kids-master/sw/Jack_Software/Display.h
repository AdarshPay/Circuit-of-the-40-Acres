#ifndef __DISPLAY_H__
#define __DISPLAY_H__

#include <stdint.h>

void Display_Init(void);
void Display_DrawPointer(int32_t angle);
void Display_ShowHorn(uint8_t on);

#endif
