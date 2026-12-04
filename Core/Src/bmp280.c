#include "bmp280.h"
#include "log.h"
#include "main.h"

#define REG_CALIB 0x88
#define REG_CHIP_ID 0xD0
#define REG_CTRL_MEAS 0xF4
#define REG_DATA 0xF7
#define CHIP_ID_BMP280 0x58
#define CHIP_ID_BME280 0x60
#define CTRL_T1_P1_NORMAL 0x27

extern I2C_HandleTypeDef hi2c1;

static uint16_t address;
static uint16_t T1, P1;
static int16_t T2, T3, P2, P3, P4, P5, P6, P7, P8, P9;
static int32_t tFine;

static uint16_t Le16(const uint8_t *p)
{
    return (uint16_t)(p[0] | (p[1] << 8));
}

static bool ReadRegs(uint8_t reg, uint8_t *buf, uint16_t len)
{
    return HAL_I2C_Mem_Read(&hi2c1, address, reg, I2C_MEMADD_SIZE_8BIT, buf, len, 10) == HAL_OK;
}

bool Bmp280_Init(void)
{
    address = 0x76 << 1;
    if (HAL_I2C_IsDeviceReady(&hi2c1, address, 2, 5) != HAL_OK)
    {
        address = 0x77 << 1;
        if (HAL_I2C_IsDeviceReady(&hi2c1, address, 2, 5) != HAL_OK)
        {
            LOG("BMP280: no device on 0x76/0x77\n");
            return false;
        }
    }

    uint8_t id;
    if (!ReadRegs(REG_CHIP_ID, &id, 1))
        return false;
    LOG("BMP280: addr 0x%02X, chip id 0x%02X\n", address >> 1, id);
    if (id != CHIP_ID_BMP280 && id != CHIP_ID_BME280)
        return false;

    uint8_t c[24];
    if (!ReadRegs(REG_CALIB, c, 24))
        return false;
    T1 = Le16(&c[0]);
    T2 = (int16_t)Le16(&c[2]);
    T3 = (int16_t)Le16(&c[4]);
    P1 = Le16(&c[6]);
    P2 = (int16_t)Le16(&c[8]);
    P3 = (int16_t)Le16(&c[10]);
    P4 = (int16_t)Le16(&c[12]);
    P5 = (int16_t)Le16(&c[14]);
    P6 = (int16_t)Le16(&c[16]);
    P7 = (int16_t)Le16(&c[18]);
    P8 = (int16_t)Le16(&c[20]);
    P9 = (int16_t)Le16(&c[22]);

    uint8_t ctrl = CTRL_T1_P1_NORMAL;
    return HAL_I2C_Mem_Write(&hi2c1, address, REG_CTRL_MEAS, I2C_MEMADD_SIZE_8BIT, &ctrl, 1, 10) == HAL_OK;
}

bool Bmp280_Read(int32_t *centiCelsius, uint32_t *pascal)
{
    uint8_t d[6];
    if (!ReadRegs(REG_DATA, d, 6))
        return false;

    int32_t adcP = (d[0] << 12) | (d[1] << 4) | (d[2] >> 4);
    int32_t adcT = (d[3] << 12) | (d[4] << 4) | (d[5] >> 4);

    int32_t v1 = ((((adcT >> 3) - ((int32_t)T1 << 1))) * T2) >> 11;
    int32_t v2 = (((((adcT >> 4) - (int32_t)T1) * ((adcT >> 4) - (int32_t)T1)) >> 12) * T3) >> 14;
    tFine = v1 + v2;
    *centiCelsius = (tFine * 5 + 128) >> 8;

    int64_t p1 = (int64_t)tFine - 128000;
    int64_t p2 = p1 * p1 * P6;
    p2 += (p1 * P5) << 17;
    p2 += ((int64_t)P4) << 35;
    p1 = ((p1 * p1 * P3) >> 8) + ((p1 * P2) << 12);
    p1 = ((((int64_t)1) << 47) + p1) * P1 >> 33;
    if (p1 == 0)
        return false;

    int64_t p = 1048576 - adcP;
    p = (((p << 31) - p2) * 3125) / p1;
    p1 = ((int64_t)P9 * (p >> 13) * (p >> 13)) >> 25;
    p2 = ((int64_t)P8 * p) >> 19;
    p = ((p + p1 + p2) >> 8) + ((int64_t)P7 << 4);
    *pascal = (uint32_t)(p / 256);
    return true;
}
