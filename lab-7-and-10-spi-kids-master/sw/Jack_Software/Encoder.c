#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"
#include "Encoder.h"

// PB0 = CLK
// PB1 = DT
// PB2 = SW

static volatile int32_t Count = 0;
static volatile int32_t Angle = 0;
static volatile uint8_t Button = 0;
static uint8_t PrevState = 0;

static const int8_t QuadTable[16] = {
  0, -1,  1, 0,
  1,  0,  0,-1,
 -1,  0,  0, 1,
  0,  1, -1, 0
};

static int32_t WrapAngle(int32_t angle){
  while(angle >= 360) angle -= 360;
  while(angle < 0) angle += 360;
  return angle;
}

void Encoder_Init(void){
  SYSCTL_RCGCGPIO_R |= 0x02;
  while((SYSCTL_PRGPIO_R & 0x02) == 0){}

  // PB0, PB1, PB2 input
  GPIO_PORTB_DIR_R &= ~0x07;
  GPIO_PORTB_DEN_R |= 0x07;
  GPIO_PORTB_AFSEL_R &= ~0x07;
  GPIO_PORTB_AMSEL_R &= ~0x07;
  GPIO_PORTB_PCTL_R &= ~0x00000FFF;
  GPIO_PORTB_PUR_R |= 0x07;   // pull-ups on PB0, PB1, PB2

  PrevState = GPIO_PORTB_DATA_R & 0x03;
  Count = 0;
  Angle = 0;
  Button = 0;
}

void Encoder_Update(void){
  uint8_t curr;
  uint8_t trans;
  int8_t step;
  uint8_t sw;

  // read quadrature state from PB1-0
  curr = GPIO_PORTB_DATA_R & 0x03;

  if(curr != PrevState){
    trans = (PrevState << 2) | curr;
    step = QuadTable[trans];

    Count += step;
    Angle = (Count * 360) / 80;
    Angle = WrapAngle(Angle);

    PrevState = curr;
  }

  // read switch on PB2, active low
  sw = (GPIO_PORTB_DATA_R >> 2) & 0x01;
  Button = (sw == 0);
}

int32_t Encoder_GetCount(void){
  return Count;
}

int32_t Encoder_GetAngle(void){
  return Angle;
}

uint8_t Encoder_ButtonPressed(void){
  return Button;
}
