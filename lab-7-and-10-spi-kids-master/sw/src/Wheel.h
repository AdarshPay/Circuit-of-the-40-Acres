#ifndef __WHEEL_H__
#define __WHEEL_H__

#include <stdint.h>

void Wheel_Init(void);
int32_t Wheel_GetCount(void);
int32_t Wheel_GetAngle(void);
uint8_t Wheel_ButtonPressed(void);
uint8_t Wheel_ButtonReleased(void);

#endif

