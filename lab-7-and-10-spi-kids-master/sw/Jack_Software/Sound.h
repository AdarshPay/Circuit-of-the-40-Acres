#ifndef __SOUND_H__
#define __SOUND_H__

#include <stdint.h>

void Sound_Init(void);
void Sound_HornOn(void);
void Sound_HornOff(void);
void Sound_SetHorn(uint8_t on);

#endif
