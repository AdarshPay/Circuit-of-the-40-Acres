#ifndef __DAC0_H__
#define __DAC0_H__
 
#include <stdint.h>
 
// Initialize SSI0 for TLV5618A on:
// PA5 = SSI0Tx  -> DIN
// PA2 = SSI0Clk -> SCLK
// PA3 = SSI0Fss -> CSbar
 
// Waveform sample tables
extern const uint16_t Car_Horn[10887];
extern const uint16_t Tire_Screech[14615];
extern const uint16_t Engine_Rev[1000];
 
// Global state
extern uint16_t Time;
extern volatile uint8_t HornActive;
extern volatile uint32_t HornTime;

extern volatile uint8_t EngineActive;
extern volatile uint32_t EngineTime;

extern volatile uint8_t BrakeActive;
extern volatile uint32_t BrakeTime;
 
// DAC interface
void DAC_Init(void);
void DAC_WriteRaw(uint16_t word);
void DAC_OutA(uint16_t code);
void DAC_OutB(uint16_t code);
void DAC_OutAB(uint16_t codeA, uint16_t codeB);
 
// Periodic/sample output
void OutputDAC(void);
 
#endif // __DAC0_H__

