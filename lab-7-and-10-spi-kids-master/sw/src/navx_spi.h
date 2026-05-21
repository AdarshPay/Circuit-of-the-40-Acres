#ifndef NAVX_SPI_H
#define NAVX_SPI_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint32_t timestamp;
    uint8_t  op_status;
    uint8_t  cal_status;
    uint8_t  selftest_status;
    float yaw_deg;
    float roll_deg;
    float pitch_deg;
    float heading_deg;
} navx_data_t;

// Public function prototypes
void navX_SPI_Init(void);
bool navX_ReadRegisters(uint8_t start_reg, uint8_t count, uint8_t *buf);
bool navX_WriteRegister(uint8_t reg, uint8_t value);
bool navX_ReadYawPitchRoll(float *yaw, float *pitch, float *roll, float *heading);
bool navX_ReadData(navx_data_t *out);
bool navX_ReadWhoAmI(uint8_t *whoami);
void navX_SetZero(void);
bool navx_readRaw(float *yaw, float *pitch, float *roll, float *heading);

#endif