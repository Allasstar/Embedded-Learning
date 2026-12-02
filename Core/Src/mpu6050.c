#include "mpu6050.h"
#include "log.h"
#include "main.h"

extern I2C_HandleTypeDef hi2c1;

#define MPU_ADDR (0x68 << 1)

#define REG_SMPLRT_DIV 0x19
#define REG_CONFIG 0x1A
#define REG_GYRO_CONFIG 0x1B
#define REG_ACCEL_CONFIG 0x1C
#define REG_ACCEL_XOUT_H 0x3B
#define REG_PWR_MGMT_1 0x6B
#define REG_WHO_AM_I 0x75

#define BURST_LENGTH 14
#define ACCEL_LSB_PER_G 16384.0f
#define GYRO_LSB_PER_DPS 131.0f
#define CALIBRATION_SAMPLES 500

static float biasX, biasY, biasZ;
static uint8_t dmaBuffer[BURST_LENGTH];
static volatile bool busy;
static volatile bool sampleReady;

static void WriteRegister(uint8_t reg, uint8_t value)
{
    HAL_I2C_Mem_Write(&hi2c1, MPU_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &value, 1, 10);
}

static uint8_t ReadRegister(uint8_t reg)
{
    uint8_t value = 0;
    HAL_I2C_Mem_Read(&hi2c1, MPU_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &value, 1, 10);
    return value;
}

static int16_t Be16(const uint8_t *p)
{
    return (int16_t)((p[0] << 8) | p[1]);
}

static void Decode(const uint8_t *burst, MpuRaw *out)
{
    out->ax = Be16(&burst[0]);
    out->ay = Be16(&burst[2]);
    out->az = Be16(&burst[4]);
    out->temperature = Be16(&burst[6]);
    out->gx = Be16(&burst[8]);
    out->gy = Be16(&burst[10]);
    out->gz = Be16(&burst[12]);
}

void Mpu_Init(void)
{
    LOG("MPU WHO_AM_I = 0x%02X\n", ReadRegister(REG_WHO_AM_I));

    WriteRegister(REG_PWR_MGMT_1, 0x01);
    HAL_Delay(10);
    WriteRegister(REG_SMPLRT_DIV, 0x04);
    WriteRegister(REG_CONFIG, 0x03);
    WriteRegister(REG_GYRO_CONFIG, 0x00);
    WriteRegister(REG_ACCEL_CONFIG, 0x00);
}

void Mpu_CalibrateGyro(void)
{
    MpuRaw raw;
    int32_t sumX = 0, sumY = 0, sumZ = 0;

    for (int i = 0; i < CALIBRATION_SAMPLES; i++)
    {
        Mpu_ReadRaw(&raw);
        sumX += raw.gx;
        sumY += raw.gy;
        sumZ += raw.gz;
        HAL_Delay(2);
    }

    biasX = sumX / (float)CALIBRATION_SAMPLES;
    biasY = sumY / (float)CALIBRATION_SAMPLES;
    biasZ = sumZ / (float)CALIBRATION_SAMPLES;
}

void Mpu_ReadRaw(MpuRaw *out)
{
    uint8_t burst[BURST_LENGTH];
    HAL_I2C_Mem_Read(&hi2c1, MPU_ADDR, REG_ACCEL_XOUT_H, I2C_MEMADD_SIZE_8BIT, burst, sizeof(burst), 10);
    Decode(burst, out);
}

void Mpu_Convert(const MpuRaw *raw, MpuData *out)
{
    out->ax = raw->ax / ACCEL_LSB_PER_G;
    out->ay = raw->ay / ACCEL_LSB_PER_G;
    out->az = raw->az / ACCEL_LSB_PER_G;
    out->gxDps = (raw->gx - biasX) / GYRO_LSB_PER_DPS;
    out->gyDps = (raw->gy - biasY) / GYRO_LSB_PER_DPS;
    out->gzDps = (raw->gz - biasZ) / GYRO_LSB_PER_DPS;
    out->celsius = raw->temperature / 340.0f + 36.53f;
}

void Mpu_Read(MpuData *out)
{
    MpuRaw raw;
    Mpu_ReadRaw(&raw);
    Mpu_Convert(&raw, out);
}

bool Mpu_StartRead(void)
{
    // Set before starting: the completion interrupt could fire before the next line runs.
    busy = true;
    // A failed start fires no callback, so nothing else would ever clear the flag.
    if (HAL_I2C_Mem_Read_DMA(&hi2c1, MPU_ADDR, REG_ACCEL_XOUT_H, I2C_MEMADD_SIZE_8BIT, dmaBuffer, sizeof(dmaBuffer)) != HAL_OK)
    {
        busy = false;
        return false;
    }
    return true;
}

bool Mpu_IsBusy(void)
{
    return busy;
}

bool Mpu_PollSample(MpuData *out)
{
    if (!sampleReady)
        return false;

    sampleReady = false;
    MpuRaw raw;
    Decode(dmaBuffer, &raw);
    Mpu_Convert(&raw, out);
    return true;
}

void Mpu_OnI2cError(void)
{
    busy = false;
}

void HAL_I2C_MemRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance == I2C1)
    {
        busy = false;
        sampleReady = true;
    }
}
