#include <stdint.h>
#include "../inc/ST7735.h"
#include "Display.h"

#define SCREEN_W   128
#define SCREEN_H   160

#define XCENTER    64
#define YCENTER    80
#define HAND_LEN   45

#define BLACK      0x0000
#define WHITE      0xFFFF
#define RED        0xF800
#define YELLOW     0xFFE0
#define CYAN       0x07FF

// 18-degree steps: 360/18 = 20 positions
// index 0 = 0 deg = up
static const int8_t xTip[20] = {
   0,  14,  26,  36,  43,
  45,  43,  36,  26,  14,
   0, -14, -26, -36, -43,
 -45, -43, -36, -26, -14
};

static const int8_t yTip[20] = {
 -45, -43, -36, -26, -14,
   0,  14,  26,  36,  43,
  45,  43,  36,  26,  14,
   0, -14, -26, -36, -43
};

static int16_t oldX = XCENTER;
static int16_t oldY = YCENTER - HAND_LEN;

void Display_ShowHorn(uint8_t on){
  ST7735_SetCursor(2, 0);

  if(on){
    ST7735_OutString("HORN ON ");
  }else{
    ST7735_OutString("         ");  // clear line
  }
}

static void DrawLine(int x0, int y0, int x1, int y1, uint16_t color){
  int dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
  int sx = (x0 < x1) ? 1 : -1;
  int dy = (y1 > y0) ? -(y1 - y0) : -(y0 - y1);
  int sy = (y0 < y1) ? 1 : -1;
  int err = dx + dy;
  int e2;

  while(1){
    if((x0 >= 0) && (x0 < SCREEN_W) && (y0 >= 0) && (y0 < SCREEN_H)){
      ST7735_DrawPixel(x0, y0, color);
    }
    if((x0 == x1) && (y0 == y1)) break;
    e2 = 2 * err;
    if(e2 >= dy){
      err += dy;
      x0 += sx;
    }
    if(e2 <= dx){
      err += dx;
      y0 += sy;
    }
  }
}

static void DrawCenterDot(uint16_t color){
  int x, y;
  for(y = -2; y <= 2; y++){
    for(x = -2; x <= 2; x++){
      ST7735_DrawPixel(XCENTER + x, YCENTER + y, color);
    }
  }
}

static void DrawFace(void){
  int i;
  ST7735_FillScreen(BLACK);

  // simple tick marks every 18 degrees
  for(i = 0; i < 20; i++){
    int x = XCENTER + xTip[i];
    int y = YCENTER + yTip[i];
    ST7735_DrawPixel(x, y, WHITE);
  }

  DrawCenterDot(YELLOW);
}

void Display_Init(void){
  ST7735_InitR(INITR_REDTAB);
  ST7735_SetRotation(2);
  DrawFace();
  DrawLine(XCENTER, YCENTER, oldX, oldY, RED);
}

void Display_DrawPointer(int32_t angle){
  int32_t idx;
  int16_t newX, newY;

  // erase old hand
  DrawLine(XCENTER, YCENTER, oldX, oldY, BLACK);

  // convert to one of 20 positions
  idx = ((angle + 9) / 18) % 20;
  if(idx < 0) idx += 20;

  newX = XCENTER + xTip[idx];
  newY = YCENTER + yTip[idx];

  // redraw static items that may have been erased
  DrawFace();

  // draw new hand
  DrawLine(XCENTER, YCENTER, newX, newY, RED);

  oldX = newX;
  oldY = newY;
}

