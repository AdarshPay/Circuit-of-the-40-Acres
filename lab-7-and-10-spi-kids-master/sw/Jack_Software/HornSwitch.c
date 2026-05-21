#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"
#include "HornSwitch.h"

// =====================================
// PB2 = horn switch input
// negative logic:
//   released = 1
//   pressed  = 0
//
// Hardware debounce is external.
// This uses a falling-edge interrupt on PB2.
// =====================================

#define HORN_PIN 0x04   // PB2

static volatile uint8_t HornPressEvent = 0;

void HornSwitch_Init(void){
  SYSCTL_RCGCGPIO_R |= 0x02;              // enable Port B clock
  while((SYSCTL_PRGPIO_R & 0x02) == 0){}

  GPIO_PORTB_LOCK_R = 0x4C4F434B;
  GPIO_PORTB_CR_R |= HORN_PIN;

  GPIO_PORTB_AFSEL_R &= ~HORN_PIN;
  GPIO_PORTB_AMSEL_R &= ~HORN_PIN;
  GPIO_PORTB_PCTL_R &= ~0x00000F00;       // clear PB2 PCTL
  GPIO_PORTB_DIR_R &= ~HORN_PIN;          // input
  GPIO_PORTB_DEN_R |= HORN_PIN;           // digital enable
  GPIO_PORTB_PUR_R |= HORN_PIN;           // internal pull-up

  // Edge-triggered interrupt on falling edge
  GPIO_PORTB_IS_R  &= ~HORN_PIN;          // edge-sensitive
  GPIO_PORTB_IBE_R &= ~HORN_PIN;          // not both edges
  GPIO_PORTB_IEV_R &= ~HORN_PIN;          // falling edge
  GPIO_PORTB_ICR_R  = HORN_PIN;           // clear any prior flag
  GPIO_PORTB_IM_R  |= HORN_PIN;           // arm interrupt

  // NVIC interrupt for Port B = IRQ 1
  NVIC_PRI0_R = (NVIC_PRI0_R & 0xFFFF1FFF) | 0x00004000; // priority 2
  NVIC_EN0_R = 1 << 1;                    // enable IRQ 1
}

// Returns current switch level as pressed/not pressed
uint8_t HornSwitch_Pressed(void){
  return ((GPIO_PORTB_DATA_R & HORN_PIN) == 0);
}

// Returns 1 once per falling-edge event, then clears flag
uint8_t HornSwitch_WasPressed(void){
  uint8_t result = HornPressEvent;
  HornPressEvent = 0;
  return result;
}

void GPIOPortB_Handler(void){
  if(GPIO_PORTB_RIS_R & HORN_PIN){
    GPIO_PORTB_ICR_R = HORN_PIN;          // acknowledge interrupt
    HornPressEvent = 1;
  }
  
}
