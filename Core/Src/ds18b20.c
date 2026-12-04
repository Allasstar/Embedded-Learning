#include "ds18b20.h"
#include "delay_us.h"
#include "main.h"

#define CMD_SKIP_ROM 0xCC
#define CMD_CONVERT 0x44
#define CMD_READ_SCRATCH 0xBE
#define CONVERSION_MS 750
#define RETRY_MS 1000

static uint32_t convertStart;
static uint32_t lastAttempt;
static bool converting;
static bool hasValue;
static int32_t tenths;

static void Line(GPIO_PinState level)
{
    HAL_GPIO_WritePin(DS18B20_GPIO_Port, DS18B20_Pin, level);
}

static bool OneWire_Reset(void)
{
    Line(GPIO_PIN_RESET);
    DelayUs(480);
    Line(GPIO_PIN_SET);
    DelayUs(70);
    bool present = HAL_GPIO_ReadPin(DS18B20_GPIO_Port, DS18B20_Pin) == GPIO_PIN_RESET;
    DelayUs(410);
    return present;
}

static void OneWire_WriteBit(int bit)
{
    __disable_irq();
    Line(GPIO_PIN_RESET);
    DelayUs(bit ? 6 : 60);
    Line(GPIO_PIN_SET);
    __enable_irq();
    DelayUs(bit ? 64 : 10);
}

static int OneWire_ReadBit(void)
{
    __disable_irq();
    Line(GPIO_PIN_RESET);
    DelayUs(3);
    Line(GPIO_PIN_SET);
    DelayUs(10);
    int bit = HAL_GPIO_ReadPin(DS18B20_GPIO_Port, DS18B20_Pin) == GPIO_PIN_SET;
    __enable_irq();
    DelayUs(53);
    return bit;
}

static void OneWire_WriteByte(uint8_t value)
{
    for (int i = 0; i < 8; i++)
        OneWire_WriteBit((value >> i) & 1);
}

static uint8_t OneWire_ReadByte(void)
{
    uint8_t value = 0;
    for (int i = 0; i < 8; i++)
        value |= OneWire_ReadBit() << i;
    return value;
}

void Ds18b20_Update(void)
{
    uint32_t now = HAL_GetTick();

    if (!converting)
    {
        // Throttles the 1 ms reset when the sensor is missing and avoids self-heating from back-to-back conversions.
        if (now - lastAttempt < RETRY_MS)
            return;
        lastAttempt = now;

        if (OneWire_Reset())
        {
            OneWire_WriteByte(CMD_SKIP_ROM);
            OneWire_WriteByte(CMD_CONVERT);
            converting = true;
            convertStart = now;
        }
    }
    else if (now - convertStart >= CONVERSION_MS)
    {
        converting = false;
        if (OneWire_Reset())
        {
            OneWire_WriteByte(CMD_SKIP_ROM);
            OneWire_WriteByte(CMD_READ_SCRATCH);
            uint8_t lsb = OneWire_ReadByte();
            uint8_t msb = OneWire_ReadByte();
            int16_t raw = (int16_t)((msb << 8) | lsb);
            tenths = raw * 10 / 16;
            hasValue = true;
        }
    }
}

bool Ds18b20_GetTenths(int32_t *celsiusTenths)
{
    *celsiusTenths = tenths;
    return hasValue;
}
