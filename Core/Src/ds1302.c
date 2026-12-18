#include "ds1302.h"
#include "main.h"

#define RTC_SECONDS 0x80
#define RTC_MINUTES 0x82
#define RTC_HOURS 0x84
#define RTC_WRITE_PROTECT 0x8E
#define RTC_CLOCK_HALT 0x80

static void DelayUs(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t cycles = us * (SystemCoreClock / 1000000);
    while (DWT->CYCCNT - start < cycles)
    {
    }
}

static void Pin(GPIO_TypeDef *port, uint16_t pin, int high)
{
    HAL_GPIO_WritePin(port, pin, high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void WriteByte(uint8_t value)
{
    for (int i = 0; i < 8; i++)
    {
        Pin(RTC_IO_GPIO_Port, RTC_IO_Pin, (value >> i) & 1);
        DelayUs(1);
        Pin(RTC_CLK_GPIO_Port, RTC_CLK_Pin, 1);
        DelayUs(1);
        Pin(RTC_CLK_GPIO_Port, RTC_CLK_Pin, 0);
    }
}

static uint8_t ReadByte(void)
{
    uint8_t value = 0;
    Pin(RTC_IO_GPIO_Port, RTC_IO_Pin, 1);
    for (int i = 0; i < 8; i++)
    {
        // The DS1302 drives each bit after a falling CLK edge and needs up to 800 ns to do it.
        DelayUs(1);
        if (HAL_GPIO_ReadPin(RTC_IO_GPIO_Port, RTC_IO_Pin))
            value |= 1 << i;
        Pin(RTC_CLK_GPIO_Port, RTC_CLK_Pin, 1);
        DelayUs(1);
        Pin(RTC_CLK_GPIO_Port, RTC_CLK_Pin, 0);
    }
    return value;
}

static uint8_t Read(uint8_t command)
{
    Pin(RTC_CE_GPIO_Port, RTC_CE_Pin, 1);
    DelayUs(4);
    WriteByte(command | 0x01);
    uint8_t value = ReadByte();
    Pin(RTC_CE_GPIO_Port, RTC_CE_Pin, 0);
    DelayUs(4);
    return value;
}

static void Write(uint8_t command, uint8_t value)
{
    Pin(RTC_CE_GPIO_Port, RTC_CE_Pin, 1);
    DelayUs(4);
    WriteByte(command & 0xFE);
    WriteByte(value);
    Pin(RTC_CE_GPIO_Port, RTC_CE_Pin, 0);
    DelayUs(4);
}

static uint8_t FromBcd(uint8_t b) { return (b >> 4) * 10 + (b & 0x0F); }
static uint8_t ToBcd(uint8_t v) { return ((v / 10) << 4) | (v % 10); }

void Rtc_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

bool Rtc_IsHalted(void)
{
    return (Read(RTC_SECONDS) & RTC_CLOCK_HALT) != 0;
}

void Rtc_SetTime(uint8_t hours, uint8_t minutes, uint8_t seconds)
{
    Write(RTC_WRITE_PROTECT, 0x00);
    Write(RTC_SECONDS, ToBcd(seconds));
    Write(RTC_MINUTES, ToBcd(minutes));
    Write(RTC_HOURS, ToBcd(hours));
    Write(RTC_WRITE_PROTECT, 0x80);
}

void Rtc_GetTime(uint8_t *hours, uint8_t *minutes, uint8_t *seconds)
{
    *seconds = FromBcd(Read(RTC_SECONDS) & 0x7F);
    *minutes = FromBcd(Read(RTC_MINUTES) & 0x7F);
    *hours = FromBcd(Read(RTC_HOURS) & 0x3F);
}
