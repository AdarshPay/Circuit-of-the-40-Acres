// Timer0B.h
// Runs on TM4C123

#ifndef TIMER0B_H
#define TIMER0B_H

#include <stdint.h>

void Timer1B_Init(void(*task)(void), uint32_t period, uint32_t priority);

void Timer1B_Handler(void);

void Timer1B_Stop(void);

#endif // TIMER0B_H
