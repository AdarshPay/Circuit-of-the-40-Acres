// Switch.c
// Runs on TM4C123
// Sets up the switches used 
// Sebastian Joseph Grannen & Lyla Grace Milam
// sjg3428 and lgm2398
// February 18th, 2026

#include <stdio.h>
#include <stdint.h>
#include "../inc/ST7735.h"
#include "../inc/PLL.h"
#include "../inc/tm4c123gh6pm.h"
#include "../inc/Timer0A.h"
#include "Switch.h"
// #include "music.h"

volatile uint32_t SP1, SP2, SP3, SP4; // semaphores
volatile uint32_t count = 0;

void Switch_Init(void){
  // change initalize switches to PB 0, 1, 2, 3

	SP1 = 0; SP2 = 0; SP3 = 0; SP4 = 0; // clear semaphores

	volatile uint32_t delay;
	SYSCTL_RCGCGPIO_R |= 0x02; // GPIOB port is bit 2
	delay = SYSCTL_RCGCGPIO_R; // add delay
	
	GPIO_PORTB_AMSEL_R &= ~0x0F; // disables analog for PB 0, 1, 2, 3
	GPIO_PORTB_AFSEL_R &= ~0x0F; // disables function for PB 0, 1, 2, 3
	GPIO_PORTB_PCTL_R = (GPIO_PORTB_PCTL_R & 0xFFFF0000); // sets pin 5 to GPIO
	GPIO_PORTB_DIR_R &= ~0x0F; // sets PB 0, 1, 2, 3 to input
	GPIO_PORTB_DEN_R |= 0x0F; // enables digital I/O for PB 0, 1, 2, 3
	
	GPIO_PORTB_IS_R &= ~0x0F;     // (d) PB 0, 1, 2, 3 is edge-sensitive
  GPIO_PORTB_IBE_R &= ~0x0F;    //     PB 0, 1, 2, 3 is not both edges
	GPIO_PORTB_IEV_R &= ~0x0F;    //     PB 0, 1, 2, 3 falling edge event
	GPIO_PORTB_ICR_R = 0x0F;      // (e) clear flag PB 0, 1, 2, 3
  GPIO_PORTB_IM_R |= 0x0F;      // (f) arm interrupt on PB 0, 1, 2, 3
	
	NVIC_PRI0_R = (NVIC_PRI0_R&0xFFFF1FFF)|0x00000002; // PortE=priority 2	??
  NVIC_EN0_R = 0x02; // enable interrupts on B (bit 2)
}
/*
void GPIOPortB_Handler(void){
	uint32_t pushed = (GPIO_PORTB_RIS_R & 0x0F);	// acknowledge flags
	GPIO_PORTB_ICR_R = 0x0F;

	if (pushed&0x01) {
		//SP1 = 1;
		if (!paused) {
			paused = 1;
			unpaused = 0;
		} else {
			paused = 0;
			unpaused = 1;
		}
	}
	if ((pushed&0x02)>>1) {
		//SP2 = 1;
		Note = 0;
		paused = 1;
		unpaused = 0;
	}
	if ((pushed&0x04)>>2) {
		SP3 = 1;
	}
	if ((pushed&0x08)>>3) {
		SP4 = 1;
	}
}

*/