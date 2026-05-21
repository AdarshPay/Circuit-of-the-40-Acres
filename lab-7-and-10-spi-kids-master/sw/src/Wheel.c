// #include <stdint.h>
// #include "../inc/tm4c123gh6pm.h"
// #include "Wheel.h"

// #include "../inc/Timer2A.h"

// // PB0 = A / CLK
// // PB1 = B / DT
// // PB2 = SW

// static volatile int32_t Count = 0;   // now signed, no wrapping
// static volatile int32_t Angle = 0;
// static volatile uint8_t WheelButton = 0;
// static volatile uint8_t PrevState = 0;

// // Quadrature transition table
// static const int8_t QuadTable[16] = {
//    0, -1,  1,  0,
//    1,  0,  0, -1,
//   -1,  0,  0,  1,
//    0,  1, -1,  0
// };

// #define COUNTS_PER_REV 80   // adjust if needed

// static int32_t WrapAngle(int32_t angle){
//   angle %= 360;
//   if(angle < 0) angle += 360;
//   return angle;
// }

// void Wheel_Init(void){
//   SYSCTL_RCGCGPIO_R |= 0x02;              // enable Port B
//   while((SYSCTL_PRGPIO_R & 0x02) == 0){}  // wait ready

//   // PB0, PB1, PB2 inputs
//   GPIO_PORTB_DIR_R &= ~0x07;
//   GPIO_PORTB_DEN_R |= 0x07;
//   GPIO_PORTB_AFSEL_R &= ~0x07;
//   GPIO_PORTB_AMSEL_R &= ~0x07;
//   GPIO_PORTB_PCTL_R &= ~0x00000FFF;
//   GPIO_PORTB_PUR_R |= 0x07;               // pull-ups

//   Count = 0;
//   Angle = 0;
//   WheelButton = 0;
//   PrevState = GPIO_PORTB_DATA_R & 0x03;

//   // Disable interrupts during setup
//   GPIO_PORTB_IM_R &= ~0x07;

//   // Edge-sensitive
//   GPIO_PORTB_IS_R &= ~0x07;

//   // PB0 & PB1: both edges (quadrature)
//   GPIO_PORTB_IBE_R |= 0x03;

//   // PB2: falling edge (button)
//   GPIO_PORTB_IBE_R &= ~0x04;
//   GPIO_PORTB_IEV_R &= ~0x04;

//   // Clear any pending flags
//   GPIO_PORTB_ICR_R = 0x07;

//   // Arm interrupts
//   GPIO_PORTB_IM_R |= 0x07;

//   // Enable Port B interrupt in NVIC
//   NVIC_EN0_R |= (1 << 1);
// }

// void WheelButtonDebounce(void){
//   Timer2A_Stop();

//   // active low: pressed = 0
//   if((GPIO_PORTB_DATA_R & 0x04) == 0){
//     WheelButton = 1;
//   }

//   // clear flag and re-enable PB2 interrupt
//   GPIO_PORTB_ICR_R = 0x04;
//   GPIO_PORTB_IM_R |= 0x04;
// }

// uint8_t wheelbuttoncount = 0;

// void GPIOPortB_Handler(void){
//   uint32_t status;
//   uint8_t curr;
//   uint8_t trans;
//   int8_t step;

//   status = GPIO_PORTB_MIS_R;
//   GPIO_PORTB_ICR_R = status;

//   // Quadrature decode (PB0 + PB1)
//   if(status & 0x03){
//     curr = GPIO_PORTB_DATA_R & 0x03;
//     trans = (PrevState << 2) | curr;
//     step = QuadTable[trans];

//     Count += step;   // <-- positive one way, negative the other
//     Angle = WrapAngle((Count * 360) / COUNTS_PER_REV);

//     PrevState = curr;
//   }

//   // Button (PB2)
//   if(status & 0x04){
//     // disable PB2 interrupt during debounce
//     GPIO_PORTB_IM_R &= ~0x04;
//     GPIO_PORTB_ICR_R = 0x04;
//     wheelbuttoncount++;

//     Timer2A_Init(&WheelButtonDebounce, 159999, 6);
//   }
// }

// int32_t Wheel_GetCount(void){
//   return Count;
// }

// int32_t Wheel_GetAngle(void){
//   return Angle;
// }

// uint8_t Wheel_ButtonPressed(void){
//   uint8_t temp = WheelButton;
//   WheelButton = 0;
//   return temp;
// }

#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"
#include "Wheel.h"

#include "../inc/Timer2A.h"

// PB0 = A / CLK
// PB1 = B / DT
// PB2 = SW

static volatile int32_t Count = 0;   // now signed, no wrapping
static volatile int32_t Angle = 0;
static volatile uint8_t WheelButton = 0;
static volatile uint8_t WheelButtonReleased = 0;
static volatile uint8_t PrevState = 0;
static volatile uint8_t LastButtonState = 1;   // 1=released, 0=pressed

uint32_t wheelPressed = 0;
uint32_t pressedBeforeDebounce = 0;

// Quadrature transition table
static const int8_t QuadTable[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};

#define COUNTS_PER_REV 80   // adjust if needed

static int32_t WrapAngle(int32_t angle){
  angle %= 360;
  if(angle < 0) angle += 360;
  return angle;
}

void Wheel_Init(void){
  SYSCTL_RCGCGPIO_R |= 0x02;              // enable Port B
  while((SYSCTL_PRGPIO_R & 0x02) == 0){}  // wait ready

  // PB0, PB1, PB2 inputs
  GPIO_PORTB_DIR_R &= ~0x07;
  GPIO_PORTB_DEN_R |= 0x07;
  GPIO_PORTB_AFSEL_R &= ~0x07;
  GPIO_PORTB_AMSEL_R &= ~0x07;
  GPIO_PORTB_PCTL_R &= ~0x00000FFF;
  GPIO_PORTB_PUR_R |= 0x07;               // pull-ups

  Count = 0;
  Angle = 0;
  WheelButton = 0;
  WheelButtonReleased = 0;
  PrevState = GPIO_PORTB_DATA_R & 0x03;
  LastButtonState = (GPIO_PORTB_DATA_R & 0x04) ? 1 : 0;

  // Disable interrupts during setup
  GPIO_PORTB_IM_R &= ~0x07;

  // Edge-sensitive
  GPIO_PORTB_IS_R &= ~0x07;

  // PB0 & PB1: both edges (quadrature)
  GPIO_PORTB_IBE_R |= 0x03;

  // PB2: both edges so we detect press and release
  GPIO_PORTB_IBE_R |= 0x04;

  // Clear any pending flags
  GPIO_PORTB_ICR_R = 0x07;

  // Arm interrupts
  GPIO_PORTB_IM_R |= 0x07;

  // Enable Port B interrupt in NVIC
  NVIC_EN0_R |= (1 << 1);
}

void WheelButtonDebounce(void){
  uint8_t now;

  Timer2A_Stop();
  now = (GPIO_PORTB_DATA_R & 0x04) ? 1 : 0;   // 1=released, 0=pressed

  if((LastButtonState == 1) && (now == 0)){
    WheelButton = 1;   // new press
  }
  if((LastButtonState == 0) && (now == 1)){
    WheelButtonReleased = 1;   // new release
  }

  LastButtonState = now;

  // clear flag and re-enable PB2 interrupt
  GPIO_PORTB_ICR_R = 0x04;
  GPIO_PORTB_IM_R |= 0x04;
}


void GPIOPortB_Handler(void){
  uint32_t status;
  uint8_t curr;
  uint8_t trans;
  int8_t step;

  status = GPIO_PORTB_MIS_R;
  GPIO_PORTB_ICR_R = status;

  // Quadrature decode (PB0 + PB1)
  if(status & 0x03){
    curr = GPIO_PORTB_DATA_R & 0x03;
    trans = (PrevState << 2) | curr;
    step = QuadTable[trans];

    Count += step;

    if(Count < -160){
      Count = -160;
    }
    else if(Count > 160){
      Count = 160;
    }

    Angle = (Count * 360) / COUNTS_PER_REV;
    PrevState = curr;
  }

  // Button (PB2)
  // Button (PB2)
  if(status & 0x04){
    // disable PB2 interrupt during debounce
    GPIO_PORTB_IM_R &= ~0x04;
    GPIO_PORTB_ICR_R = 0x04;

    Timer2A_Init(&WheelButtonDebounce, 159999, 6);
  }
}

int32_t Wheel_GetCount(void){
  return Count;
}

int32_t Wheel_GetAngle(void){
  return Angle;
}

uint8_t Wheel_ButtonPressed(void){
  uint8_t temp = WheelButton;
  WheelButton = 0;
  return temp;
}

uint8_t Wheel_ButtonReleased(void){
  uint8_t temp = WheelButtonReleased;
  WheelButtonReleased = 0;
  return temp;
}