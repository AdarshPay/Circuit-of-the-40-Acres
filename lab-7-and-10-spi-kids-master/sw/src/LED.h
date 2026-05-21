#ifndef LED_H
#define LED_H

#include <stdint.h>
#include "tm4c123gh6pm.h"
//#include "Timer4A.h"

// ===== GPIO bit-specific addresses =====
#define PB3   (*((volatile uint32_t *)0x40005020))
#define PB4   (*((volatile uint32_t *)0x40005040))
#define PB5   (*((volatile uint32_t *)0x40005080))

#define PC5   (*((volatile uint32_t *)0x40006080))
#define PC6   (*((volatile uint32_t *)0x40006100))
#define PC7   (*((volatile uint32_t *)0x40006200))

// ===== Global variable =====
extern volatile uint8_t cycleCount;

// ===== Function Prototypes =====
void LED_Init(void);

// Individual LED control
void PB3_On(void);
void PB3_Off(void);
void PB4_On(void);
void PB4_Off(void);
void PB5_On(void);
void PB5_Off(void);

void PC5_On(void);
void PC5_Off(void);
void PC6_On(void);
void PC6_Off(void);
void PC7_On(void);
void PC7_Off(void);

// Group control
void LED_ALL_ON(void);
void LED_ALL_OFF(void);

// Colors
void GREEN(void);
void YELLOW(void);
void RED(void);

// Cycling
void LED_Cycle(void);
void LED_CycleStart(void);
void LED_CycleStop(void);

void LED_FinalCycle(void);

#endif
