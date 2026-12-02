#include "tilt.h"
#include <math.h>

#define RAD_TO_DEG 57.29578f
#define GYRO_WEIGHT 0.98f

void Tilt_FromAccel(float ax, float ay, float az, float *roll, float *pitch)
{
    *roll = atan2f(ay, az) * RAD_TO_DEG;
    *pitch = atan2f(-ax, sqrtf(ay * ay + az * az)) * RAD_TO_DEG;
}

void Tilt_Update(Tilt *tilt, const MpuData *data, float dt)
{
    float accRoll, accPitch;
    Tilt_FromAccel(data->ax, data->ay, data->az, &accRoll, &accPitch);

    // Starting from the accelerometer angle skips the seconds the filter would need to converge from zero.
    if (!tilt->seeded)
    {
        tilt->roll = accRoll;
        tilt->pitch = accPitch;
        tilt->seeded = true;
        return;
    }

    tilt->roll = GYRO_WEIGHT * (tilt->roll + data->gxDps * dt) + (1.0f - GYRO_WEIGHT) * accRoll;
    tilt->pitch = GYRO_WEIGHT * (tilt->pitch + data->gyDps * dt) + (1.0f - GYRO_WEIGHT) * accPitch;
}
