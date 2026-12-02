#include "main.h"
#include "mpu6050.h"
#include "oled.h"

// HAL allows one definition of this callback, but both I2C1 users need to hear about errors.
void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance == I2C1)
    {
        Oled_OnI2cError();
        Mpu_OnI2cError();
    }
}
