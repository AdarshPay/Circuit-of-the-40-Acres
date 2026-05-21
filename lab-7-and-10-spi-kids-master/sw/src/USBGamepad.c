#include <stdbool.h>
#include <stdint.h>

#include "../inc/tm4c123gh6pm.h"
#include "../inc/hw_memmap.h"
#include "../inc/hw_types.h"
#include "../inc/hw_gpio.h"
#include "../driverlib/debug.h"
#include "../driverlib/gpio.h"
#include "../driverlib/interrupt.h"
#include "../driverlib/rom.h"
#include "../driverlib/rom_map.h"
#include "../driverlib/sysctl.h"

#include "../usblib/usblib.h"
#include "../usblib/usbhid.h"
#include "../usblib/device/usbdevice.h"
#include "../usblib/device/usbdhid.h"
#include "../usblib/device/usbdhidgamepad.h"

#include "usb_gamepad_structs.h"
#include "USBGamepad.h"

// Current report buffer sent to host
static VRGamepadReport_t g_sReport;

// Flag telling the task loop a new report is ready to send
static volatile uint8_t g_bReportDirty = 0;

// Optional activity counter for blue LED blink
static uint32_t g_ui32Updates = 0;

// USB state
volatile USBGamepadState_t g_iGamepadState;

#ifdef DEBUG
void __error__(char *pcFilename, uint32_t ui32Line)
{
  while(1){}
}
#endif

uint32_t GamepadHandler(void *pvCBData, uint32_t ui32Event,
                        uint32_t ui32MsgData, void *pvMsgData)
{
  switch(ui32Event)
  {
    case USB_EVENT_CONNECTED:
      g_iGamepadState = eStateIdle;
      break;

    case USB_EVENT_DISCONNECTED:
      g_iGamepadState = eStateNotConfigured;
      break;

    case USB_EVENT_TX_COMPLETE:
      g_iGamepadState = eStateIdle;
      MAP_GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2, 0);
      break;

    case USB_EVENT_SUSPEND:
      g_iGamepadState = eStateSuspend;
      MAP_GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2, 0);
      break;

    case USB_EVENT_RESUME:
      g_iGamepadState = eStateIdle;
      break;

    case USBD_HID_EVENT_GET_REPORT:
      *(void **)pvMsgData = (void *)&g_sReport;
      break;

    default:
      break;
  }

  return 0;
}

void USBGamepad_ClearReport(void)
{
  g_sReport.buttons = 0;
  g_sReport.hat = 8;   // neutral
  g_sReport.x = 0;
  g_sReport.y = 0;
  g_sReport.z = 0;
  g_sReport.rx = 0;
  g_sReport.ry = 0;
  g_sReport.rz = 0;
}

void USBGamepad_Init(void)
{
  // Blue LED on PF2 for activity indication
  MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
  while((SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R5) == 0){}
  MAP_GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, GPIO_PIN_2);

  g_iGamepadState = eStateNotConfigured;
  g_bReportDirty = 0;
  g_ui32Updates = 0;

  USBGamepad_ClearReport();

  // USB pins PD4/PD5
  MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOD);
  SysCtlGPIOAHBEnable(SYSCTL_PERIPH_GPIOD);
  while((SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R3) == 0){}
  MAP_GPIOPinTypeUSBAnalog(GPIO_PORTD_AHB_BASE, GPIO_PIN_4 | GPIO_PIN_5);

  // Force device mode and initialize HID gamepad
  USBStackModeSet(0, eUSBModeForceDevice, 0);
  USBDHIDGamepadInit(0, &g_sGamepadDevice);
}

void USBGamepad_SetReport(const VRGamepadReport_t *report)
{
  IntMasterDisable();
  g_sReport = *report;
  g_bReportDirty = 1;
  IntMasterEnable();
}

uint8_t USBGamepad_IsReady(void)
{
  return (g_iGamepadState == eStateIdle);
}

void USBGamepad_Task(void)
{
  if((g_iGamepadState == eStateIdle) && g_bReportDirty)
  {
    uint32_t status;

    status = USBDHIDGamepadSendReport(&g_sGamepadDevice,
                                      &g_sReport,
                                      sizeof(g_sReport));

    if(status == USBDGAMEPAD_SUCCESS)
    {
      IntMasterDisable();
      g_iGamepadState = eStateSending;
      g_bReportDirty = 0;
      IntMasterEnable();

      if(g_ui32Updates++ >= 40)
      {
        MAP_GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2, GPIO_PIN_2);
        g_ui32Updates = 0;
      }
    }
  }
}