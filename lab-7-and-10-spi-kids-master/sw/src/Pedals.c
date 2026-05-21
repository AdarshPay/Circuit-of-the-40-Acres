// File **********Pedals.c***********
// Spring 2026 - Embedded Lab (ECE 445L) Final Project - UT Austin
// Runs on the TM4C
// Sebastian Grannen, Jack Korzen, Adarsh Payyakkil, & Lyla Milam

// Interface the pedals to get the ADC output and make it a function of speed

#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"
#include "GearShifter.h"

volatile uint32_t gasPedal = 0;
volatile uint32_t breakPedal = 0;

// Initializes ADC8 and ADC9 sampling, 125k max sampling
// SS2 triggering event: software trigger, busy-wait sampling
// Gas Pedal: Ain9 (PE4)
// Break Pedal: Ain8 (PE5)
void Pedal_ADC_Init(void){ 
  volatile uint32_t delay;                         
  SYSCTL_RCGCADC_R |= 0x00000001; // 1) activate ADC0
  SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R4; // 1) activate clock for Port E
  delay = SYSCTL_RCGCGPIO_R;      // 2) allow time for clock to stabilize
  delay = SYSCTL_RCGCGPIO_R;
  GPIO_PORTE_DIR_R &= ~0x30;      // 3) make PE4 PE5 input
  GPIO_PORTE_AFSEL_R |= 0x30;     // 4) enable alternate function on PE4 PE5
  GPIO_PORTE_DEN_R &= ~0x30;      // 5) disable digital I/O on PE4 PE5
                                  // 5a) configure PE4 as ?? (skip this line because PCTL is for digital only)
  GPIO_PORTE_PCTL_R = GPIO_PORTE_PCTL_R&0xFF00FFFF;
  GPIO_PORTE_AMSEL_R |= 0x30;     // 6) enable analog functionality on PE4 PE5
  ADC0_PC_R &= ~0xF;              // 8) clear max sample rate field
  ADC0_PC_R |= 0x1;               //    configure for 125K samples/sec
  ADC0_SSPRI_R = 0x3210;          // 9) Sequencer 3 is lowest priority
  ADC0_ACTSS_R &= ~0x0004;        // 10) disable sample sequencer 2
  ADC0_EMUX_R &= ~0x0F00;         // 11) seq2 is software trigger
  ADC0_SSMUX2_R = 0x0089;         // 12) set channels for SS2
  ADC0_SSCTL2_R = 0x0060;         // 13) no TS0 D0 IE0 END0 TS1 D1, yes IE1 END1
  ADC0_IM_R &= ~0x0004;           // 14) disable SS2 interrupts
  ADC0_ACTSS_R |= 0x0004;         // 15) enable sample sequencer 2
}

//------------Pedals_ADC_In------------
// Samples Gas (PE4 - ADC9) and Break Pedal (PE5 - ADC8)
// breakPedal is ADC8 (PE5) 0 to 4095
// gasPedal is ADC9 (PE4) 0 to 4095
void Pedals_ADC_In(void){ 
  ADC0_PSSI_R = 0x0004;            // 1) initiate SS2
  while((ADC0_RIS_R&0x04)==0){};   // 2) wait for conversion done
		
  gasPedal = ADC0_SSFIFO2_R&0xFFF;  // 3A) read PE4
  breakPedal = ADC0_SSFIFO2_R&0xFFF;  // 3B) read PE5
		
  ADC0_ISC_R = 0x0004;             // 4) acknowledge completion
}