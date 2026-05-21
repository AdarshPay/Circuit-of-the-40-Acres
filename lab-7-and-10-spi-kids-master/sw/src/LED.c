#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "Timer4A.h"

#define PB3   (*((volatile uint32_t *)0x40005020))
#define PB4   (*((volatile uint32_t *)0x40005040))
#define PB5   (*((volatile uint32_t *)0x40005080))

#define PC5   (*((volatile uint32_t *)0x40006080))
#define PC6   (*((volatile uint32_t *)0x40006100))
#define PC7   (*((volatile uint32_t *)0x40006200))

extern uint8_t cycleCount = 0;

void LED_Init(void);

// PB LEDs
void PB3_On(void){  PB3 = 0x00; }
void PB3_Off(void){ PB3 = 0x08; }

void PB4_On(void){  PB4 = 0x00; }
void PB4_Off(void){ PB4 = 0x10; }

void PB5_On(void){  PB5 = 0x00; }
void PB5_Off(void){ PB5 = 0x20; }

// PC LEDs
void PC5_On(void){  PC5 = 0x00; }
void PC5_Off(void){ PC5 = 0x20; }

void PC6_On(void){  PC6 = 0x00; }
void PC6_Off(void){ PC6 = 0x40; }

void PC7_On(void){  PC7 = 0x00; }
void PC7_Off(void){ PC7 = 0x80; }

void LED_Init(void){
    
    volatile unsigned long delay;

    SYSCTL_RCGCGPIO_R |= 0x06;      // enable Port B and C
    delay = SYSCTL_RCGCGPIO_R;

    // PB3-5
    GPIO_PORTB_PCTL_R  &= ~0x00FFF000;
    GPIO_PORTB_AMSEL_R &= ~0x38;
    GPIO_PORTB_AFSEL_R &= ~0x38;
    GPIO_PORTB_DIR_R   |=  0x38;
    GPIO_PORTB_DEN_R   |=  0x38;

    // PC5-7
    GPIO_PORTC_PCTL_R  &= ~0xFFF00000;
    GPIO_PORTC_AMSEL_R &= ~0xE0;
    GPIO_PORTC_AFSEL_R &= ~0xE0;
    GPIO_PORTC_DIR_R   |=  0xE0;
    GPIO_PORTC_DEN_R   |=  0xE0;

    // all off first
    PB3_Off();
    PB4_Off();
    PB5_Off();
    PC5_Off();
    PC6_Off();
    PC7_Off();
}

void LED_ALL_ON(){
    PB3_On();
    PB4_On();
    PB5_On();
    PC5_On();
    PC6_On();
    PC7_On();
}

void LED_ALL_OFF(){
    PB3_Off();
    PB4_Off();
    PB5_Off();
    PC5_Off();
    PC6_Off();
    PC7_Off();
}

void GREEN(){
    PB5_On();
    PC7_On();
}

void YELLOW(){
    PB4_On();
    PC6_On();
}

void RED(){
    PB3_On();
    PC5_On();
}

void LED_Cycle(void){
    LED_ALL_OFF();
    switch(cycleCount){
        case 0:
            // Code for first LED state
            RED();
            break;

        case 1:
            // Code for second LED state
            YELLOW();
            break;

        case 2:
            // Code for third LED state
            GREEN();
            break;

        default:
            // Optional: handle unexpected values
            break;
    }
    cycleCount = (cycleCount + 1) % 3;
}

extern showCount = 0;

void LED_FinalCycle(void){
    LED_ALL_OFF();

    switch(showCount){
        case 0:   // red pair
            RED();
            break;

        case 1:   // yellow pair
            YELLOW();
            break;

        case 2:   // green pair
            GREEN();
            break;

        case 3:   // all off for flash effect
            break;

        case 4:   // outside to inside
            PB3_On();
            PC7_On();
            break;

        case 5:
            PB4_On();
            PC6_On();
            break;

        case 6:
            PB5_On();
            PC5_On();
            break;

        case 7:   // all off again
            break;

        case 8:   // all on big flash
            LED_ALL_ON();
            break;

        case 9:   // off
            break;

        case 10:  // all on big flash
            LED_ALL_ON();
            break;

        case 11:  // all on big flash
            LED_ALL_ON();
            break;
        
        case 12:  // all on big flash
            LED_ALL_ON();
            break;

        case 13:  // off
            break;

        case 14:  // all on big flash
            LED_ALL_ON();
            break;

        case 15:  // all on big flash
            LED_ALL_ON();
            break;
        
        case 16:  // all on big flash
            break;

        case 17:  // all on big flash
            LED_ALL_ON();
            break;

        case 18:  // off
            break;

        default:
            break;
    }

    showCount = (showCount + 1) % 12;
}



