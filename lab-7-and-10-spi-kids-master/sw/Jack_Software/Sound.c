#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"
#include "Sound.h"

// =====================================================
// TLV5618 pin mapping
//   DIN   -> PC4
//   SCLK  -> PC5
//   CSbar -> PC6
//
// DAC channel used:
//   OUTA
//
// Notes:
// - VDD = 5V
// - Suggested REF ~= 1.65V for about 0 to 3.3V output
// - This code bit-bangs the DAC serial interface
// =====================================================

#define DAC_PORT_CLK_RCGC   SYSCTL_RCGCGPIO_R
#define DAC_PORT_PR         SYSCTL_PRGPIO_R

#define DAC_DATA_R          GPIO_PORTC_DATA_R
#define DAC_DIR_R           GPIO_PORTC_DIR_R
#define DAC_DEN_R           GPIO_PORTC_DEN_R
#define DAC_AFSEL_R         GPIO_PORTC_AFSEL_R
#define DAC_AMSEL_R         GPIO_PORTC_AMSEL_R
#define DAC_PCTL_R          GPIO_PORTC_PCTL_R

#define DAC_DIN             0x10    // PC4
#define DAC_SCLK            0x20    // PC5
#define DAC_CS              0x40    // PC6
#define DAC_PINS            (DAC_DIN | DAC_SCLK | DAC_CS)

// TLV5618 control nibble for DAC A, fast mode, normal power
// D15..D12 = 1100
#define TLV5618_DACA_FAST   0xC000

#define SOUND_SAMPLE_RATE   8000U

static volatile uint8_t HornOn = 0;
static volatile uint16_t LFSR = 0xACE1u;

static void DAC_WriteA(uint16_t code);
static void DAC_Send16(uint16_t word);
static void SmallDelay(void);
static uint16_t Noise_Next(void);

void Sound_Init(void){
  DAC_PORT_CLK_RCGC |= 0x04;            // Port C clock
  while((DAC_PORT_PR & 0x04) == 0){}

  DAC_AFSEL_R &= ~DAC_PINS;
  DAC_AMSEL_R &= ~DAC_PINS;
  DAC_PCTL_R  &= ~0x0FFF0000;           // clear PC4, PC5, PC6 PCTL
  DAC_DIR_R   |= DAC_PINS;
  DAC_DEN_R   |= DAC_PINS;

  // idle state
  DAC_DATA_R |= (DAC_CS | DAC_SCLK);
  DAC_DATA_R &= ~DAC_DIN;

  DAC_WriteA(0);

  NVIC_ST_CTRL_R = 0;
  NVIC_ST_RELOAD_R = (80000000 / SOUND_SAMPLE_RATE) - 1;
  NVIC_ST_CURRENT_R = 0;
  NVIC_ST_CTRL_R = 0x07;   // enable SysTick with interrupt, core clock
}

void Sound_SetHorn(uint8_t on){
  HornOn = on ? 1 : 0;
  if(!HornOn){
    DAC_WriteA(0);
  }
}

void Sound_HornOn(void){
  HornOn = 1;
}

void Sound_HornOff(void){
  HornOn = 0;
  DAC_WriteA(0);
}

void SysTick_Handler(void){
  if(HornOn){
    DAC_WriteA(Noise_Next());
  }else{
    DAC_WriteA(0);
  }
}

static uint16_t Noise_Next(void){
  uint16_t x = LFSR;
  uint16_t lsb = x & 1u;

  x >>= 1;
  if(lsb){
    x ^= 0xB400u;
  }
  LFSR = x;

  return (x & 0x0FFF);
}

static void DAC_WriteA(uint16_t code){
  uint16_t word;

  if(code > 4095){
    code = 4095;
  }

  word = TLV5618_DACA_FAST | (code & 0x0FFF);
  DAC_Send16(word);
}

static void DAC_Send16(uint16_t word){
  int i;

  // idle high
  DAC_DATA_R |= DAC_SCLK;
  DAC_DATA_R |= DAC_CS;
  SmallDelay();

  // start frame
  DAC_DATA_R &= ~DAC_CS;
  SmallDelay();

  for(i = 15; i >= 0; i--){
    if(word & (1U << i)){
      DAC_DATA_R |= DAC_DIN;
    }else{
      DAC_DATA_R &= ~DAC_DIN;
    }

    SmallDelay();

    // falling edge clocks data into TLV5618
    DAC_DATA_R &= ~DAC_SCLK;
    SmallDelay();

    DAC_DATA_R |= DAC_SCLK;
    SmallDelay();
  }

  // end frame
  DAC_DATA_R |= DAC_CS;
  DAC_DATA_R &= ~DAC_DIN;
}

static void SmallDelay(void){
  volatile uint32_t delay = 10;
  while(delay){
    delay--;
  }
}
