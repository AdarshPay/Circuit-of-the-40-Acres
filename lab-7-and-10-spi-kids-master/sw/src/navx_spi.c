#include <stdint.h>
#include <stdbool.h>
#include "tm4c123gh6pm.h"
#include "navx_spi.h"

/* ---------------- navX register definitions ---------------- */
#define NAVX_REG_WHOAMI            0x00
#define NAVX_REG_UPDATE_RATE_HZ    0x04
#define NAVX_REG_OP_STATUS         0x08
#define NAVX_REG_CAL_STATUS        0x09
#define NAVX_REG_SELFTEST_STATUS   0x0A
#define NAVX_REG_TIMESTAMP_L_L     0x12
#define NAVX_REG_YAW_L             0x16

#define NAVX_SPI_WRITE_BIT         0x80
#define NAVX_SPI_DUMMY             0xFF

#define NAVX_CS_LOW()   (GPIO_PORTD_AHB_DATA_R &= ~(1U << 1))
#define NAVX_CS_HIGH()  (GPIO_PORTD_AHB_DATA_R |=  (1U << 1))

static float yaw_offset = 0.0f;
static float pitch_offset = 0.0f;
static float roll_offset = 0.0f;
static bool offsets_valid = false;

void navX_SetZero(void)
{
    float yaw, pitch, roll, heading;
    while(!navx_readRaw(&yaw, &pitch, &roll, &heading));
    // if () {
        yaw_offset = yaw;
        pitch_offset = pitch;
        roll_offset = roll;
        offsets_valid = true;
    // }
}

/* ---------------- timing ---------------- */
static void delay_us(uint32_t us)
{
    volatile uint32_t i;
    while (us--) {
        for (i = 0; i < 20; i++) {
            __asm(" NOP");
        }
    }
}

/* ---------------- low-level SSI helpers ---------------- */
static void SSI1_FlushRx(void)
{
    volatile uint32_t dummy;
    while ((SSI1_SR_R & SSI_SR_RNE) != 0) {
        dummy = SSI1_DR_R;
        (void)dummy;
    }
}

static uint8_t SSI1_Transfer(uint8_t data)
{
    while ((SSI1_SR_R & SSI_SR_TNF) == 0) {}
    SSI1_DR_R = data;
    while ((SSI1_SR_R & SSI_SR_RNE) == 0) {}
    return (uint8_t)(SSI1_DR_R & 0xFF);
}

/* ---------------- CRC ---------------- */
static uint8_t navx_crc7(const uint8_t *msg, uint8_t len)
{
    uint8_t crc = 0;
    uint8_t i, j;

    for (i = 0; i < len; i++) {
        crc ^= msg[i];
        for (j = 0; j < 8; j++) {
            if (crc & 1U) {
                crc ^= 0x91U;
            }
            crc >>= 1;
        }
    }
    return crc;
}

/* ---------------- decode helpers ---------------- */
static int16_t le_i16(const uint8_t *p)
{
    return (int16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint16_t le_u16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t le_u32(const uint8_t *p)
{
    return ((uint32_t)p[0]) |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static float signed_hundredths_to_float(const uint8_t *p)
{
    return ((float)le_i16(p)) / 100.0f;
}

static float unsigned_hundredths_to_float(const uint8_t *p)
{
    return ((float)le_u16(p)) / 100.0f;
}

/* ---------------- public navX functions ---------------- */
void navX_SPI_Init(void)
{
    SYSCTL_RCGCSSI_R |= (1U << 1);   // SSI1
    SYSCTL_RCGCGPIO_R |= (1U << 3);  // Port D
    SYSCTL_GPIOHBCTL_R |= (1U << 3); // Port D on AHB
    while ((SYSCTL_PRGPIO_R & (1U << 3)) == 0) {}

    SSI1_CR1_R &= ~SSI_CR1_SSE;

    GPIO_PORTD_AHB_AMSEL_R &= ~0x0F;
    GPIO_PORTD_AHB_DEN_R   |=  0x0F;

    // PD1 = manual CS
    GPIO_PORTD_AHB_DIR_R   |=  (1U << 1);

    // PD0, PD2, PD3 = SSI1
    GPIO_PORTD_AHB_AFSEL_R |=  (1U << 0) | (1U << 2) | (1U << 3);
    GPIO_PORTD_AHB_AFSEL_R &= ~(1U << 1);

    GPIO_PORTD_AHB_PCTL_R =
        (GPIO_PORTD_AHB_PCTL_R & ~0x0000FFFF) |
        0x00002202;

    GPIO_PORTD_AHB_DIR_R |=  (1U << 0) | (1U << 1) | (1U << 3);
    GPIO_PORTD_AHB_DIR_R &= ~(1U << 2);

    NAVX_CS_HIGH();

    SSI1_CC_R = 0x0;     // system clock
    SSI1_CPSR_R = 8;     // prescale

    // Mode 3, 8-bit, SCR=9 => 1 MHz if bus clock is 80 MHz
    SSI1_CR0_R = (9U << 8) | SSI_CR0_SPO | SSI_CR0_SPH | (7U << 0);
    SSI1_CR1_R = 0x0;    // master
    SSI1_CR1_R |= SSI_CR1_SSE;

    SSI1_FlushRx();
}

bool navX_ReadRegisters(uint8_t start_reg, uint8_t count, uint8_t *buf)
{
    uint8_t hdr[3];
    uint8_t rx_crc;
    uint8_t i;

    hdr[0] = start_reg & 0x7F;
    hdr[1] = count;
    hdr[2] = navx_crc7(hdr, 2);

    SSI1_FlushRx();

    // Phase 1: send read command
    NAVX_CS_LOW();
    SSI1_Transfer(hdr[0]);
    SSI1_Transfer(hdr[1]);
    SSI1_Transfer(hdr[2]);
    while (SSI1_SR_R & SSI_SR_BSY) {}
    NAVX_CS_HIGH();

    delay_us(250);

    SSI1_FlushRx();

    // Phase 2: read response bytes + CRC
    NAVX_CS_LOW();
    for (i = 0; i < count; i++) {
        buf[i] = SSI1_Transfer(NAVX_SPI_DUMMY);
    }
    rx_crc = SSI1_Transfer(NAVX_SPI_DUMMY);
    while (SSI1_SR_R & SSI_SR_BSY) {}
    NAVX_CS_HIGH();

    return (navx_crc7(buf, count) == rx_crc);
}

bool navX_WriteRegister(uint8_t reg, uint8_t value)
{
    uint8_t pkt[3];

    pkt[0] = reg | NAVX_SPI_WRITE_BIT;
    pkt[1] = value;
    pkt[2] = navx_crc7(pkt, 2);

    SSI1_FlushRx();

    NAVX_CS_LOW();
    SSI1_Transfer(pkt[0]);
    SSI1_Transfer(pkt[1]);
    SSI1_Transfer(pkt[2]);
    while (SSI1_SR_R & SSI_SR_BSY) {}
    NAVX_CS_HIGH();

    return true;
}

bool navX_ReadYawPitchRoll(float *yaw, float *pitch, float *roll, float *heading)
{
    uint8_t data[8];
    float raw_yaw, raw_roll, raw_pitch, raw_heading;

    if (!navX_ReadRegisters(NAVX_REG_YAW_L, 8, data)) {
        return false;
    }

    raw_yaw     = signed_hundredths_to_float(&data[0]);
    raw_roll    = signed_hundredths_to_float(&data[2]);
    raw_pitch   = signed_hundredths_to_float(&data[4]);
    raw_heading = unsigned_hundredths_to_float(&data[6]);

    if (offsets_valid) {
        *yaw   = raw_yaw   - yaw_offset;
        *pitch = raw_pitch - pitch_offset;
        *roll  = raw_roll  - roll_offset;
    } else {
        *yaw   = raw_yaw;
        *pitch = raw_pitch;
        *roll  = raw_roll;
    }

    *heading = raw_heading;
    return true;
}

bool navx_readRaw(float *yaw, float *pitch, float *roll, float *heading)
{
    uint8_t data[8];
    float raw_yaw, raw_roll, raw_pitch, raw_heading;

    if (!navX_ReadRegisters(NAVX_REG_YAW_L, 8, data)) {
        return false;
    }

    raw_yaw     = signed_hundredths_to_float(&data[0]);
    raw_roll    = signed_hundredths_to_float(&data[2]);
    raw_pitch   = signed_hundredths_to_float(&data[4]);
    raw_heading = unsigned_hundredths_to_float(&data[6]);

    if (offsets_valid) {
        *yaw   = raw_yaw;
        *pitch = raw_pitch;
        *roll  = raw_roll;
    } else {
        *yaw   = raw_yaw;
        *pitch = raw_pitch;
        *roll  = raw_roll;
    }

    *heading = raw_heading;
    return true;
}

bool navX_ReadData(navx_data_t *out)
{
    uint8_t data[22];

    if (!navX_ReadRegisters(NAVX_REG_OP_STATUS, 22, data)) {
        return false;
    }

    out->op_status       = data[0];
    out->cal_status      = data[1];
    out->selftest_status = data[2];
    out->timestamp       = le_u32(&data[10]);
    out->yaw_deg         = signed_hundredths_to_float(&data[14]);
    out->roll_deg        = signed_hundredths_to_float(&data[16]);
    out->pitch_deg       = signed_hundredths_to_float(&data[18]);
    out->heading_deg     = unsigned_hundredths_to_float(&data[20]);

    return true;
}

bool navX_ReadWhoAmI(uint8_t *whoami)
{
    uint8_t x;
    if (!navX_ReadRegisters(NAVX_REG_WHOAMI, 1, &x)) {
        return false;
    }
    *whoami = x;
    return true;
}