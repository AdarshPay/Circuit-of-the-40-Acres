#ifndef _USB_GAMEPAD_STRUCTS_H_
#define _USB_GAMEPAD_STRUCTS_H_

#include <stdint.h>
#include "../usblib/device/usbdhidgamepad.h"

extern uint32_t GamepadHandler(void *pvCBData, uint32_t ui32Event,
                               uint32_t ui32MsgData, void *pvMsgData);

extern const uint8_t g_pui8CustomReportDescriptor[];
extern tUSBDHIDGamepadDevice g_sGamepadDevice;

#endif