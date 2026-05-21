// File **********GearShifter.c***********
// Spring 2026 - Embedded Lab (ECE 445L) Final Project - UT Austin
// Runs on the TM4C
// Sebastian Grannen, Jack Korzen, Adarsh Payyakkil, & Lyla Milam

// Interface the gear shifter to tell if we are 
#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"
#include "Pedals.h"
#include "Timer1B.h"

volatile uint8_t direction = 0; 
//uint32_t pressedForward = 0;
//uint32_t pressedReversed = 0;

//PE0 & 1 for gear shifter
void GearShifter_Init(void){
  SYSCTL_RCGCGPIO_R |= 0x10;          // activate clock for Port E

  GPIO_PORTE_DIR_R &= ~0x03;          // PE0&1 input
  GPIO_PORTE_DEN_R |=  0x03;          // enable digital I/O

  GPIO_PORTE_IS_R  &= ~0x03;          // edge-sensitive
  GPIO_PORTE_IBE_R &= ~0x03;          // not both edges
  GPIO_PORTE_IEV_R &= ~0x03;          // falling edge
  GPIO_PORTE_ICR_R  =  0x03;          // clear flags
  GPIO_PORTE_IM_R  |=  0x03;          // arm interrupt

  NVIC_PRI1_R = (NVIC_PRI1_R & 0xFFFFFF1F) | (5 << 5);	
  NVIC_EN0_R |= (1 << 4);             // enable Port E interrupt
}

void directionDebounce(void){
  Timer1B_Stop();
  uint32_t portE = (GPIO_PORTE_DATA_R & 0x03);

  if(portE & 0x02){ // PE1 high - in forward
    //pressedForward++;
    direction = 0;
  } else if(portE & 0x01){ // PE0 high - in reverse
    //pressedReversed++;
    direction = 1;
  }
}

void GPIOPortE_Handler(void){
	uint32_t portE = (GPIO_PORTE_RIS_R & 0x03);

	// direction - 0 is forward, 1 is reverse
	if(portE & 0x02){ // PE1 high - in forward
    GPIO_PORTE_ICR_R = 0x02;
  } else if(portE & 0x01){ // PE0 high - in reverse
    GPIO_PORTE_ICR_R = 0x01;
  }
	
  Timer1B_Init(&directionDebounce, 159999, 6); // 2ms delay, lower priority
}