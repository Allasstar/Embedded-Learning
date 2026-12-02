#include "accel.h"
#include "log.h"
#include "main.h"
#include <string.h>

extern SPI_HandleTypeDef hspi1;

#define REG_WHO_AM_I 0x0F
#define REG_CTRL 0x20
#define SPI_READ 0x80
#define SPI_AUTO_INCREMENT 0x40

#define LIS302DL_ID 0x3B
#define LIS302DL_OUT_X 0x29
#define LIS302DL_G_PER_LSB 0.018f

#define LIS3DSH_ID 0x3F
#define LIS3DSH_OUT_X_L 0x28
#define LIS3DSH_G_PER_LSB 0.00006f

#define MAX_TRANSFER 7

typedef enum
{
    CHIP_NONE,
    CHIP_LIS302DL,
    CHIP_LIS3DSH,
} Chip;

static Chip chip = CHIP_NONE;

static void Exchange(const uint8_t *tx, uint8_t *rx, uint16_t count)
{
    HAL_GPIO_WritePin(CS_I2C_SPI_GPIO_Port, CS_I2C_SPI_Pin, GPIO_PIN_RESET);
    HAL_SPI_TransmitReceive(&hspi1, (uint8_t *)tx, rx, count, 10);
    HAL_GPIO_WritePin(CS_I2C_SPI_GPIO_Port, CS_I2C_SPI_Pin, GPIO_PIN_SET);
}

static void WriteRegister(uint8_t reg, uint8_t value)
{
    uint8_t tx[2] = {reg, value};
    uint8_t rx[2];
    Exchange(tx, rx, sizeof(tx));
}

// The first received byte is clocked in while the command goes out, so it carries no data.
static void ReadRegisters(uint8_t command, uint8_t *out, uint16_t count)
{
    uint8_t tx[MAX_TRANSFER] = {command};
    uint8_t rx[MAX_TRANSFER];
    Exchange(tx, rx, count + 1);
    memcpy(out, &rx[1], count);
}

bool Accel_Init(void)
{
    HAL_GPIO_WritePin(CS_I2C_SPI_GPIO_Port, CS_I2C_SPI_Pin, GPIO_PIN_SET);

    uint8_t id;
    ReadRegisters(SPI_READ | REG_WHO_AM_I, &id, 1);
    LOG("Accel WHO_AM_I = 0x%02X\n", id);

    if (id == LIS302DL_ID)
    {
        chip = CHIP_LIS302DL;
        // Power on, 100 Hz, +-2 g, X/Y/Z enabled.
        WriteRegister(REG_CTRL, 0x47);
    }
    else if (id == LIS3DSH_ID)
    {
        chip = CHIP_LIS3DSH;
        // 100 Hz, X/Y/Z enabled. Full scale defaults to +-2 g.
        WriteRegister(REG_CTRL, 0x67);
    }

    return chip != CHIP_NONE;
}

const char *Accel_Name(void)
{
    switch (chip)
    {
    case CHIP_LIS302DL:
        return "LIS302DL";
    case CHIP_LIS3DSH:
        return "LIS3DSH";
    default:
        return "no accel";
    }
}

void Accel_Read(float *ax, float *ay, float *az)
{
    uint8_t data[6];

    if (chip == CHIP_LIS302DL)
    {
        // 8-bit values at every second address (X, gap, Y, gap, Z); the auto-increment bit walks through them.
        ReadRegisters(SPI_READ | SPI_AUTO_INCREMENT | LIS302DL_OUT_X, data, 5);
        *ax = (int8_t)data[0] * LIS302DL_G_PER_LSB;
        *ay = (int8_t)data[2] * LIS302DL_G_PER_LSB;
        *az = (int8_t)data[4] * LIS302DL_G_PER_LSB;
    }
    else
    {
        // This chip increments the address by itself, and bit 6 is part of its address, so it must stay clear.
        ReadRegisters(SPI_READ | LIS3DSH_OUT_X_L, data, 6);
        *ax = (int16_t)((data[1] << 8) | data[0]) * LIS3DSH_G_PER_LSB;
        *ay = (int16_t)((data[3] << 8) | data[2]) * LIS3DSH_G_PER_LSB;
        *az = (int16_t)((data[5] << 8) | data[4]) * LIS3DSH_G_PER_LSB;
    }
}
