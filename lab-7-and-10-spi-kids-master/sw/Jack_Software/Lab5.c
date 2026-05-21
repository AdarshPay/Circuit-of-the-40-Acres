#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"
#include "../inc/PLL.h"
#include "Sound.h"
#include "HornSwitch.h"

void DisableInterrupts(void);
void EnableInterrupts(void);

int main(void){
  DisableInterrupts();

  PLL_Init(Bus80MHz);   // 80 MHz system clock
  HornSwitch_Init();    // PB2 interrupt + input
  Sound_Init();         // DAC + SysTick audio

  EnableInterrupts();

  while(1){
    // negative logic: pressed = 0
    if(HornSwitch_Pressed()){
      Sound_HornOn();
    }else{
      Sound_HornOff();
    }
    //Sound_HornOn();
  }
}
