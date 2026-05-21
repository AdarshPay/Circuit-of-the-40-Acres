// File **********Pedals.h***********  

#include <stdint.h>

extern volatile uint32_t gasPedal;
extern volatile uint32_t breakPedal;

void Pedal_ADC_Init(void);
void Pedals_ADC_In(void);
uint32_t Gas_ADC_to_Speed(void);
uint32_t Break_ADC_to_Speed(void);