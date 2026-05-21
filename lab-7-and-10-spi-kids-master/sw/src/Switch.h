// File **********Switch.h***********
// Lab 5
// Programs to interface with Switch buttons   
// Spring 2025

// 2-bit input, positive logic switches, positive logic software

#include <stdint.h>

extern volatile uint32_t SP1, SP2, SP3, SP4;

void Switch_Init(void);
void GPIOPortB_Handler(void);
