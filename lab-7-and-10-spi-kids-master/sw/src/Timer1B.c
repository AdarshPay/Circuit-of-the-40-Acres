// Timer1B.c
// Runs on LM4F120/TM4C123
// Use Timer1B in periodic mode to request interrupts at a particular
// period.
// Daniel Valvano
// August 4, 2024
/* This example accompanies the book
   "Embedded Systems: Introduction to ARM Cortex M Microcontrollers"
   ISBN: 978-1469998749, Jonathan Valvano, copyright (c) 2024
   Volume 1, Program 9.8
  "Embedded Systems: Real Time Interfacing to ARM Cortex M Microcontrollers",
   ISBN: 978-1463590154, Jonathan Valvano, copyright (c) 2024
   Volume 2, Program 7.5, example 7.6
 Copyright 2024 by Jonathan W. Valvano, valvano@mail.utexas.edu
    You may use, edit, run or distribute this file
    as long as the above copyright notice remains
 THIS SOFTWARE IS PROVIDED "AS IS".  NO WARRANTIES, WHETHER EXPRESS, IMPLIED
 OR STATUTORY, INCLUDING, BUT NOT LIMITED TO, IMPLIED WARRANTIES OF
 MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE APPLY TO THIS SOFTWARE.
 VALVANO SHALL NOT, IN ANY CIRCUMSTANCES, BE LIABLE FOR SPECIAL, INCIDENTAL,
 OR CONSEQUENTIAL DAMAGES, FOR ANY REASON WHATSOEVER.
 For more information about my classes, my research, and my books, see
 http://users.ece.utexas.edu/~valvano/
 */

#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"
#include "../inc/CortexM.h"

#define NVIC_EN0_INT22          0x00400000  // Interrupt 22 enable
#define TIMER_CFG_16_BIT        0x00000004  // 16-bit timer configuration
#define TIMER_TBMR_TBMR_PERIOD  0x00000002  // Periodic Timer mode
#define TIMER_CTL_TBEN          0x00000100  // GPTM TimerB Enable
#define TIMER_IMR_TBTOIM        0x00000100  // GPTM TimerB Time-Out Interrupt Mask
#define TIMER_ICR_TBTOCINT      0x00000100  // GPTM TimerB Time-Out Raw Interrupt

void (*PeriodicTask1B)(void);   // user function

// ***************** Timer1B_Init ****************
// Activate Timer1B interrupts to run user task periodically
// Inputs:  task is a pointer to a user function
//          period in 12.5ns units
//          priority 0 (highest) to 7 (lowest)
// Outputs: none
void Timer1B_Init(void(*task)(void), uint32_t period, uint32_t priority){
  SYSCTL_RCGCTIMER_R |= 0x02;      // 0) activate timer1
  PeriodicTask1B = task;           // user function
  TIMER1_CTL_R &= ~0x00000100;     // 1) disable timer1B during setup
  TIMER1_CFG_R = 0x00000004;       // 2) configure for 16-bit timer mode (required for B)
  TIMER1_TBMR_R = 0x00000002;      // 3) configure for periodic mode, default down-count settings
  TIMER1_TBILR_R = period-1;       // 4) reload value
  TIMER1_TBPR_R = 0;               // 5) 12.5ns timer1B
  TIMER1_ICR_R = 0x00000100;       // 6) clear timer1B timeout flag
  TIMER1_IMR_R |= 0x00000100;      // 7) arm timeout interrupt
  NVIC_PRI5_R = (NVIC_PRI5_R&0xFF00FFFF)|(priority<<21); // 8) priority bits 23:21
  NVIC_EN0_R = NVIC_EN0_INT22;     // 9) enable interrupt 22 in NVIC
  TIMER1_CTL_R |= 0x00000100;      // 10) enable timer1B
}

void Timer1B_Handler(void){
  TIMER1_ICR_R = TIMER_ICR_TBTOCINT; // acknowledge timer1B timeout
  (*PeriodicTask1B)();                // execute user task
}

void Timer1B_Stop(void){
  NVIC_EN0_R &= ~(1<<22);          // 9) disable interrupt 22 in NVIC
  TIMER1_CTL_R &= ~0x00000100;     // 10) disable timer1B
}