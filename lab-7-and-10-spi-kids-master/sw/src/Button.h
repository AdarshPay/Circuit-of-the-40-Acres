// File **********Button.h***********  

#include <stdint.h>

extern volatile uint8_t StartStopButtonFlag;

void Button_Init(void);

void GPIOPortC_Handler(void);


