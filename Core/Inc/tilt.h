#pragma once
#include "mpu6050.h"
#include <stdbool.h>

typedef struct
{
    float roll;
    float pitch;
    bool seeded;
} Tilt;

void Tilt_FromAccel(float ax, float ay, float az, float *roll, float *pitch);
void Tilt_Update(Tilt *tilt, const MpuData *data, float dt);
