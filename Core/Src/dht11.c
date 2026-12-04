#include "dht11.h"
#include "delay_us.h"
#include "main.h"

#define ONE_THRESHOLD_US 40

static int32_t WaitFor(GPIO_PinState level, uint32_t timeoutUs)
{
    uint32_t stamp = UsStamp();
    while (HAL_GPIO_ReadPin(DHT_GPIO_Port, DHT_Pin) != level)
    {
        if (UsSince(stamp) > timeoutUs)
            return -1;
    }
    return (int32_t)UsSince(stamp);
}

static bool ReadBits(uint8_t data[5])
{
    if (WaitFor(GPIO_PIN_RESET, 100) < 0) return false;
    if (WaitFor(GPIO_PIN_SET, 100) < 0) return false;
    if (WaitFor(GPIO_PIN_RESET, 100) < 0) return false;

    for (int i = 0; i < 40; i++)
    {
        if (WaitFor(GPIO_PIN_SET, 80) < 0) return false;
        int32_t high = WaitFor(GPIO_PIN_RESET, 100);
        if (high < 0) return false;
        data[i / 8] <<= 1;
        if (high > ONE_THRESHOLD_US)
            data[i / 8] |= 1;
    }
    return true;
}

bool Dht11_Read(int32_t *celsiusTenths, int32_t *humidityPercent)
{
    uint8_t data[5] = { 0 };

    HAL_GPIO_WritePin(DHT_GPIO_Port, DHT_Pin, GPIO_PIN_RESET);
    HAL_Delay(20);
    HAL_GPIO_WritePin(DHT_GPIO_Port, DHT_Pin, GPIO_PIN_SET);

    // Bits are 50-120 us long; any interrupt in the middle stretches a pulse and flips a 0 into a 1.
    __disable_irq();
    bool ok = ReadBits(data);
    __enable_irq();

    if (!ok || (uint8_t)(data[0] + data[1] + data[2] + data[3]) != data[4])
        return false;

    *humidityPercent = data[0];
    *celsiusTenths = data[2] * 10 + data[3];
    return true;
}
