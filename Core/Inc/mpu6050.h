#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    int16_t ax, ay, az;
    int16_t temperature;
    int16_t gx, gy, gz;
} MpuRaw;

typedef struct
{
    float ax, ay, az;
    float gxDps, gyDps, gzDps;
    float celsius;
} MpuData;

void Mpu_Init(void);
void Mpu_CalibrateGyro(void);

void Mpu_ReadRaw(MpuRaw *out);
void Mpu_Convert(const MpuRaw *raw, MpuData *out);
void Mpu_Read(MpuData *out);

bool Mpu_StartRead(void);
bool Mpu_IsBusy(void);
bool Mpu_PollSample(MpuData *out);
void Mpu_OnI2cError(void);
