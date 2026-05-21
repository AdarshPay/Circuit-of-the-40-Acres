#ifndef __ENCODER_H__
#define __ENCODER_H__

#include <stdint.h>

// Initialize encoder (PB0=CLK, PB1=DT, PB2=SW)
void Encoder_Init(void);

// Call frequently to update encoder state
void Encoder_Update(void);

// Get raw count (can increase/decrease forever)
int32_t Encoder_GetCount(void);

// Get angle (0–359 degrees)
int32_t Encoder_GetAngle(void);

// Returns 1 if button pressed, 0 otherwise
uint8_t Encoder_ButtonPressed(void);

#endif
