// File **********Lab7.c***********
// Spring 2026 - Embedded Lab (ECE 445L) Final Project - UT Austin
// Runs on the TM4C
// Sebastian Grannen, Jack Korzen, Adarsh Payyakkil, & Lyla Milam

#include <stdint.h>
#include "../inc/tm4c123gh6pm.h"
#include "../inc/PLL.h"
#include "../inc/SysTickInts.h"
// #include "../inc/TLV5616.h"
#include "Timer0A.h"
#include "../inc/Timer1A.h"
#include "Timer4A.h"

#include "Button.h"
#include "Pedals.h"
#include "GearShifter.h"
#include "USBGamepad.h"
#include "navx_spi.h"
#include "LED.h"
#include "DAC0.h"
#include "Wheel.h"
#include <stdbool.h>
#include <math.h>

static int8_t ADC12_To_0_127(uint32_t adc, uint32_t adcMin, uint32_t adcMax)
{
  if(adc < adcMin) adc = adcMin;
  if(adc > adcMax) adc = adcMax;

  return (int8_t)((((int32_t)adc - (int32_t)adcMin) * 127) /
                  ((int32_t)adcMax - (int32_t)adcMin));
}

#include <stdint.h>

int8_t GasPedalADC_To_TriggerAxis(uint32_t adc, uint32_t fullyPressed, uint32_t notPressed)
{
    // Prevent divide-by-zero
    if(fullyPressed == notPressed){
        return 0;
    }

    // Handle either increasing or decreasing ADC range
    if(notPressed > fullyPressed){
        // Example: not pressed = 1050, fully pressed = 100
        if(adc > notPressed) adc = notPressed;
        if(adc < fullyPressed) adc = fullyPressed;

        return (int8_t)(((int32_t)(notPressed - adc) * 127) /
                        (int32_t)(notPressed - fullyPressed));
    } else {
        // Example: not pressed = 100, fully pressed = 1050
        if(adc < notPressed) adc = notPressed;
        if(adc > fullyPressed) adc = fullyPressed;

        return (int8_t)(((int32_t)(adc - notPressed) * 127) /
                        (int32_t)(fullyPressed - notPressed));
    }
}

int8_t PedalsWithDirection(uint8_t speed){
	if (direction){	// if reverse
		return -speed;
	} else {
		return speed;
	}
}

int8_t SteeringCountToAxis(int32_t count)
{
    const int32_t maxCount = 80;   // full left/right = one full rotation

    if(count > maxCount)  count = maxCount;
    if(count < -maxCount) count = -maxCount;

    return (int8_t)((count * 127) / maxCount);
}

static float ClampFloat(float x, float minVal, float maxVal)
{
  if(x < minVal) return minVal;
  if(x > maxVal) return maxVal;
  return x;
}

static float AbsFloat(float x)
{
  return (x < 0.0f) ? -x : x;
}

static float ApplyDeadband(float x, float deadbandDeg)
{
  if(AbsFloat(x) < deadbandDeg) return 0.0f;
  return x;
}

// Wrap any angle into [-180, 180]
static float Wrap180(float deg)
{
  while(deg > 180.0f)  deg -= 360.0f;
  while(deg < -180.0f) deg += 360.0f;
  if(deg > 90 || deg < -90) {
    navX_SetZero();
  }
  return deg;
}

// Validate navX angles before use
static bool NavXAnglesAreValid(float yaw, float pitch, float roll)
{
  if(!isfinite(yaw) || !isfinite(pitch) || !isfinite(roll))
    return false;

  // yaw can wrap, so just wrap it first
  yaw = Wrap180(yaw);

  // pitch/roll should never be absurd
  if(pitch < -180.0f || pitch > 180.0f) return false;
  if(roll  < -180.0f || roll  > 180.0f) return false;

  return true;
}

int8_t IMUAngle_To_Signed8(float angle_deg, float min_deg, float max_deg)
{
    float scaled;

    if (max_deg <= min_deg) {
        return 0;
    }

    // clamp
    if (angle_deg < min_deg) {
        angle_deg = min_deg;
    }
    if (angle_deg > max_deg) {
        angle_deg = max_deg;
    }

    // map [min_deg, max_deg] -> [-127, 127]
    scaled = ((angle_deg - min_deg) * 254.0f) / (max_deg - min_deg) - 127.0f;

    // final clamp just in case
    if (scaled < -127.0f) {
        scaled = -127.0f;
    }
    if (scaled > 127.0f) {
        scaled = 127.0f;
    }

    return (int8_t)scaled;
}



void DisableInterrupts(void); // Disable interrupts
void EnableInterrupts(void);  // Enable interrupts
void WaitForInterrupt(void);  // low power mode

float navx_yaw = 0.0f, navx_pitch = 0.0f, navx_roll = 0.0f, navx_heading = 0.0f;
static float prev_yaw   = 0.0f;
static float prev_pitch = 0.0f;
static float prev_roll  = 0.0f;
static bool imu_prev_valid = false;
bool navx_ok = false;

int main(void){
  VRGamepadReport_t report;

  DisableInterrupts();
  PLL_Init(Bus80MHz);

  Button_Init();
  Pedal_ADC_Init();
  GearShifter_Init();
  Wheel_Init();
  USBGamepad_Init();
  navX_SPI_Init();
  navX_SetZero();
  LED_Init();
  DAC_Init(); 
  Timer0A_Init(&OutputDAC, 7272, 0); 

  EnableInterrupts();

  USBGamepad_ClearReport();
  //LED_ALL_ON();
  Timer4A_Init(&LED_Cycle, 10000000, 7);
  //MIDI_StartSong();
  while(1){

  report.buttons = 0;
  report.hat = 8;

  if(StartStopButtonFlag){
	report.buttons |= 0x01;

  
  //-----------Horn--------------//
	if(Wheel_ButtonPressed()){
    HornActive = 1;
    HornTime = 0;
  }
  if(Wheel_ButtonReleased()){
    HornActive = 0;
  }
  //-----------------------------//		
    
  Pedals_ADC_In();

  //-----------Engine------------//
  if(gasPedal <= 400){
    EngineActive = 1;
    //EngineTime = 0;
  }
  else {
    EngineActive = 0;
  }	
  //-----------------------------//	

  //-----------Brakes------------//
  if(ADC12_To_0_127(breakPedal, 2260, 4095) >= 100){
    BrakeActive = 1;
  }
  else {
    BrakeActive = 0;
  }	
  //-----------------------------//	
	report.hat = 8;

	int32_t wheelCnt = Wheel_GetCount();

    report.x  = -1 * SteeringCountToAxis(wheelCnt);

	if(direction){ // in reverse, flip break and gas
		report.rz  = ADC12_To_0_127(breakPedal, 2260, 4095);
    	report.z = GasPedalADC_To_TriggerAxis(gasPedal,   5, 630);
	} else { // in forward
		report.rz  = GasPedalADC_To_TriggerAxis(gasPedal,   5, 630);
    	report.z = ADC12_To_0_127(breakPedal, 2260, 4095);
	}

	navx_ok = navX_ReadYawPitchRoll(&navx_yaw, &navx_pitch, &navx_roll, &navx_heading);

	if(navx_ok && NavXAnglesAreValid(navx_yaw, navx_pitch, navx_roll))
	{

    navx_yaw = Wrap180(navx_yaw);
    navx_pitch = Wrap180(navx_pitch);
    navx_roll = Wrap180(navx_roll);
		// Map delta degrees directly to HID axes
		report.rx   = IMUAngle_To_Signed8(navx_yaw,   -60.0f, 60.0f);
    report.ry = IMUAngle_To_Signed8(navx_pitch, -40.0f, 40.0f);
    report.y  = IMUAngle_To_Signed8(navx_roll,  -45.0f, 45.0f);
    // report.rx = navx_yaw; // yaw delta
		// report.ry = navx_pitch;  // pitch delta
		// report.y  = navx_roll;  // roll delta
	}
	else
	{
		imu_prev_valid = false;

		report.rx = 0;
		report.ry = 0;
		report.y  = 0;
	}

    USBGamepad_SetReport(&report);
    USBGamepad_Task();
  }

}


  
}


