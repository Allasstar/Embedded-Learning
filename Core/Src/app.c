#include "app.h"
#include "ds1302.h"
#include "encoder.h"
#include "log.h"
#include "main.h"
#include "oled.h"
#include "plant.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define SCREEN_PERIOD_MS 200
#define BUTTON_SAMPLE_MS 20
#define LONG_PRESS_MS 1000
#define LINE_HEIGHT 16
#define CHAR_WIDTH 6

typedef enum
{
    PRESS_NONE,
    PRESS_SHORT,
    PRESS_LONG,
} Press;

typedef enum
{
    FIELD_THRESHOLD,
    FIELD_WATER_SECONDS,
    FIELD_START_HOUR,
    FIELD_END_HOUR,
    FIELD_COUNT,
} Field;

static const char *const fieldLabels[FIELD_COUNT] = { "Min soil", "Water time", "Water from", "Water until" };

static bool inMenu;
static Field selectedField;
static uint32_t screenTick;
static uint32_t buttonSampleTick;
static uint32_t buttonDownTick;
static bool buttonDown;
static bool longPressReported;

static int32_t Clamp(int32_t value, int32_t min, int32_t max)
{
    if (value < min)
        return min;
    if (value > max)
        return max;
    return value;
}

static void StartClockIfHalted(void)
{
    if (!Rtc_IsHalted())
        return;

    // A new DS1302, or one whose coin cell ran flat, starts halted. The build time is the closest guess we have.
    const char *time = __TIME__;
    uint8_t hours = (time[0] - '0') * 10 + (time[1] - '0');
    uint8_t minutes = (time[3] - '0') * 10 + (time[4] - '0');
    uint8_t seconds = (time[6] - '0') * 10 + (time[7] - '0');
    Rtc_SetTime(hours, minutes, seconds);
    LOG("RTC was halted, set to %s\n", time);
}

static Press ReadButton(void)
{
    uint32_t now = HAL_GetTick();
    // Sampling less often than the contacts bounce is the debounce.
    if (now - buttonSampleTick < BUTTON_SAMPLE_MS)
        return PRESS_NONE;
    buttonSampleTick = now;

    bool down = HAL_GPIO_ReadPin(ENC_SW_GPIO_Port, ENC_SW_Pin) == GPIO_PIN_RESET;
    Press press = PRESS_NONE;
    if (down && !buttonDown)
    {
        buttonDownTick = now;
        longPressReported = false;
    }
    else if (down && !longPressReported && now - buttonDownTick >= LONG_PRESS_MS)
    {
        // Reported while still held, so the menu closes without waiting for the release.
        longPressReported = true;
        press = PRESS_LONG;
    }
    else if (!down && buttonDown && !longPressReported)
    {
        // A short press is only known on release: until then it could still become a long one.
        press = PRESS_SHORT;
    }
    buttonDown = down;
    return press;
}

static void ChangeField(Field field, int32_t steps)
{
    switch (field)
    {
    case FIELD_THRESHOLD:
        settings.thresholdPercent = Clamp(settings.thresholdPercent + steps, 5, 95);
        break;
    case FIELD_WATER_SECONDS:
        settings.waterSeconds = Clamp(settings.waterSeconds + steps, 1, PLANT_MAX_WATER_SECONDS);
        break;
    case FIELD_START_HOUR:
        settings.startHour = Clamp(settings.startHour + steps, 0, settings.endHour - 1);
        break;
    case FIELD_END_HOUR:
        settings.endHour = Clamp(settings.endHour + steps, settings.startHour + 1, 24);
        break;
    default:
        break;
    }
}

static void HandleInput(void)
{
    // Read even outside the menu, so turns made there don't pile up and jump a setting on entry.
    int32_t steps = Encoder_GetSteps();
    Press press = ReadButton();

    if (press == PRESS_LONG)
    {
        inMenu = false;
    }
    else if (press == PRESS_SHORT)
    {
        if (inMenu)
            selectedField = (selectedField + 1) % FIELD_COUNT;
        else
        {
            inMenu = true;
            selectedField = FIELD_THRESHOLD;
        }
    }

    if (inMenu && steps != 0)
        ChangeField(selectedField, steps);
}

static void FormatField(Field field, char *text, size_t size)
{
    switch (field)
    {
    case FIELD_THRESHOLD:
        snprintf(text, size, "%d%%", (int)settings.thresholdPercent);
        break;
    case FIELD_WATER_SECONDS:
        snprintf(text, size, "%ds", (int)settings.waterSeconds);
        break;
    case FIELD_START_HOUR:
        snprintf(text, size, "%02d:00", (int)settings.startHour);
        break;
    case FIELD_END_HOUR:
        snprintf(text, size, "%02d:00", (int)settings.endHour);
        break;
    default:
        text[0] = '\0';
        break;
    }
}

static void DrawMenu(void)
{
    char value[16];
    for (int32_t field = 0; field < FIELD_COUNT; field++)
    {
        int32_t y = field * LINE_HEIGHT;
        FormatField(field, value, sizeof(value));
        Oled_DrawString(0, y, fieldLabels[field], 0);
        Oled_DrawString(OLED_WIDTH - (int32_t)strlen(value) * CHAR_WIDTH, y, value, field == selectedField);
    }
}

static void DrawStatus(void)
{
    uint8_t hours, minutes, seconds;
    Rtc_GetTime(&hours, &minutes, &seconds);
    const PlantStatus *status = Plant_GetStatus();
    char line[32];

    snprintf(line, sizeof(line), "%02d:%02d:%02d %12s", hours, minutes, seconds, Plant_StateName(status->state));
    Oled_DrawString(0, 0, line, 0);

    snprintf(line, sizeof(line), "Soil %3d%%  (min %d)", (int)status->moisturePercent, (int)settings.thresholdPercent);
    Oled_DrawString(0, LINE_HEIGHT, line, 0);

    snprintf(line, sizeof(line), "Water  %d/%d today", (int)status->wateringsToday, PLANT_MAX_WATERINGS_PER_DAY);
    Oled_DrawString(0, 2 * LINE_HEIGHT, line, 0);

    if (status->hasWatered)
        snprintf(line, sizeof(line), "Last  %02d:%02d  %ds", status->lastWaterHour, status->lastWaterMinute,
                 (int)status->lastWaterSeconds);
    else
        snprintf(line, sizeof(line), "Last  --:--");
    Oled_DrawString(0, 3 * LINE_HEIGHT, line, 0);
}

static void DrawScreen(void)
{
    Oled_Clear();
    if (inMenu)
        DrawMenu();
    else
        DrawStatus();
    Oled_Update();
}

void App_Start(void)
{
    Rtc_Init();
    StartClockIfHalted();
    Oled_Init();
    Encoder_Init();
    Plant_Init();
    LOG("Plant watering started\n");
}

void App_Update(void)
{
    Plant_Update();
    HandleInput();

    // A full frame blocks the I2C bus for ~25 ms; the plant logic doesn't need a faster screen.
    if (HAL_GetTick() - screenTick >= SCREEN_PERIOD_MS)
    {
        screenTick = HAL_GetTick();
        DrawScreen();
    }
}
