// File **********GearShifter.h***********  

#include <stdint.h>

extern volatile uint8_t direction;

void GearShifter_Init(void);
void GPIOPortE_Handler(void);