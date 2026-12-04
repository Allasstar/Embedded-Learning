#include "app.h"
#include "blue_button.h"
#include "bmp280.h"
#include "delay_us.h"
#include "dht11.h"
#include "ds18b20.h"
#include "log.h"
#include "main.h"
#include "timer.h"
#include <stdlib.h>

#define LED_COUNT (sizeof(ledPins) / sizeof(ledPins[0]))

static const uint16_t ledPins[] = {LD4_Pin, LD3_Pin, LD5_Pin, LD6_Pin};
static uint8_t ledIndex = 0;
static Timer blinkTimer = { .periodMs = 1000, .activeMs = 500 };
static Timer reportTimer = { .periodMs = 2000 };
static bool bmpReady;

static void WriteLedPin(uint8_t index, GPIO_PinState pinState);
static void LogTenths(bool valid, int32_t tenths);
static void ReportWeather(void);

void App_Start(void)
{
    LOG("App started\n");
    DelayUs_Init();
    bmpReady = Bmp280_Init();
    Timer_Restart(&reportTimer);
}

void App_Update(void)
{
    Ds18b20_Update();

    if (Timer_Fired(&reportTimer))
    {
        ReportWeather();
    }

    if (BlueButton_WasPressed())
    {
        ledIndex = (ledIndex + 1) % LED_COUNT;
        LOG("ledIndex = %d\n", ledIndex);

        for (uint8_t i = 0; i < LED_COUNT; i++)
        {
            WriteLedPin(i, GPIO_PIN_RESET);
        }
    }

    if (Timer_IsActive(&blinkTimer))
    {
        WriteLedPin(ledIndex, GPIO_PIN_SET);
    }
    else
    {
        WriteLedPin(ledIndex, GPIO_PIN_RESET);
    }
}

static void WriteLedPin(uint8_t index, GPIO_PinState pinState)
{
    HAL_GPIO_WritePin(GPIOD, ledPins[index], pinState);
}

static void LogTenths(bool valid, int32_t tenths)
{
    if (!valid)
    {
        LOG(" n/a");
        return;
    }
    // Sign printed separately because -0.5 would otherwise lose it (tenths / 10 == 0).
    LOG(" %s%ld.%ld", tenths < 0 ? "-" : "", labs(tenths) / 10, labs(tenths) % 10);
}

static void ReportWeather(void)
{
    int32_t bmpCenti = 0;
    uint32_t pascal = 0;
    bool bmpOk = bmpReady && Bmp280_Read(&bmpCenti, &pascal);

    int32_t dsTenths = 0;
    bool dsOk = Ds18b20_GetTenths(&dsTenths);

    int32_t dhtTenths = 0;
    int32_t humidity = 0;
    bool dhtOk = Dht11_Read(&dhtTenths, &humidity);

    LOG("T");
    LogTenths(bmpOk, bmpCenti / 10);
    LogTenths(dsOk, dsTenths);
    LogTenths(dhtOk, dhtTenths);
    if (dhtOk)
        LOG("  H %ld%%", humidity);
    else
        LOG("  H n/a");
    if (bmpOk)
        LOG("  P %lu hPa\n", pascal / 100);
    else
        LOG("  P n/a\n");
}
