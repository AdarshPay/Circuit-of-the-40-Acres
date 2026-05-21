// File **********Button.c***********
// Spring 2026 - Embedded Lab (ECE 445L) Final Project - UT Austin
// Runs on the TM4C
// Sebastian Grannen, Jack Korzen, Adarsh Payyakkil, & Lyla Milam

// interfaces start/stop button from PC4 for VR racing game

#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"
#include "Button.h"
#include "../inc/Timer1A.h"

volatile uint8_t StartStopButtonFlag = 0;

//PC4 for button
void Button_Init(void){
  SYSCTL_RCGCGPIO_R |= 0x04;          // activate clock for Port C
	volatile uint32_t delay = SYSCTL_RCGCGPIO_R;

  GPIO_PORTC_DIR_R &= ~0x10;          // PC4 input
  GPIO_PORTC_DEN_R |=  0x10;          // enable digital I/O

  GPIO_PORTC_IS_R  &= ~0x10;          // edge-sensitive
  GPIO_PORTC_IBE_R &= ~0x10;          // not both edges
  GPIO_PORTC_IEV_R &= ~0x10;          // falling edge
  GPIO_PORTC_ICR_R  =  0x10;          // clear flags
  GPIO_PORTC_IM_R  |=  0x10;          // arm interrupt

  NVIC_PRI0_R = (NVIC_PRI0_R & 0xFF1FFFFF) | (5 << 21);  
  NVIC_EN0_R |= (1 << 2);             // enable Port C interrupt
}

void ButtonDebounce(void){
	Timer1A_Stop();
	uint32_t pc4Pushed = (GPIO_PORTC_DATA_R & 0x10);
	
	if(pc4Pushed){ // PC4 pressed: Stop/Start
		StartStopButtonFlag = 1;
  }
}

void GPIOPortC_Handler(void){
	uint32_t pc4Pushed = (GPIO_PORTC_RIS_R & 0x10);
	
  if(pc4Pushed){ // PC4 pressed: Stop/Start
		Timer1A_Init(&ButtonDebounce, 159999, 6); // 2ms delay, lower priority
    GPIO_PORTC_ICR_R = 0x10;
  }
}
