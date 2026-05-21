#ifndef __USBGAMEPAD_H__
#define __USBGAMEPAD_H__

#include <stdint.h>

typedef struct __attribute__((packed))
{
  uint16_t buttons;
  uint8_t  hat;
  int8_t   x;
  int8_t   y;
  int8_t   z;
  int8_t   rx;
  int8_t   ry;
  int8_t   rz;
} VRGamepadReport_t;

typedef enum
{
  eStateNotConfigured,
  eStateIdle,
  eStateSuspend,
  eStateSending
} USBGamepadState_t;

void USBGamepad_Init(void);
void USBGamepad_Task(void);
void USBGamepad_SetReport(const VRGamepadReport_t *report);
uint8_t USBGamepad_IsReady(void);
void USBGamepad_ClearReport(void);

extern volatile USBGamepadState_t g_iGamepadState;

#endif