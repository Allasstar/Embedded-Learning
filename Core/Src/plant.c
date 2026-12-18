#include "plant.h"
#include "ds1302.h"
#include "log.h"
#include "main.h"

#define MEASURE_PERIOD_MS 10000
#define RESERVOIR_PERIOD_MS 250

// Raw readings of this probe in dry air and in a glass of water. Every sensor differs: measure yours.
#define SOIL_DRY_RAW 3600
#define SOIL_WET_RAW 1400

// 1 when the water level module is wired to PB1. A floating PB1 would read as random "empty".
#define USE_WATER_LEVEL 0
#define WATER_EMPTY_RAW 500
#define WATER_REFILLED_RAW 800

extern ADC_HandleTypeDef hadc1;

Settings settings = { 35, 5, 7, 21 };

// Test hooks, edited from the debugger's Watch window.
volatile int32_t fakeSoil = 0;
volatile int32_t fakeHour = -1;
volatile uint32_t soakSeconds = 600;

static PlantStatus status;
static uint32_t stateTick;
static uint32_t measureTick;
static uint32_t reservoirTick;
static int32_t wateringSeconds;
static int32_t previousHour = -1;
static bool reservoirEmpty;

static int32_t Clamp(int32_t value, int32_t min, int32_t max)
{
    if (value < min)
        return min;
    if (value > max)
        return max;
    return value;
}

static uint32_t ReadAdc(uint32_t channel)
{
    ADC_ChannelConfTypeDef config = {0};
    config.Channel = channel;
    config.Rank = 1;
    config.SamplingTime = ADC_SAMPLETIME_480CYCLES;
    HAL_ADC_ConfigChannel(&hadc1, &config);

    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 10);
    uint32_t raw = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);
    return raw;
}

static int32_t ReadMoisturePercent(void)
{
    if (fakeSoil > 0)
        return fakeSoil;

    uint32_t raw = ReadAdc(ADC_CHANNEL_15);
    int32_t percent = ((int32_t)SOIL_DRY_RAW - (int32_t)raw) * 100 / (SOIL_DRY_RAW - SOIL_WET_RAW);
    LOG("soil raw %lu = %ld%%\n", raw, percent);
    return Clamp(percent, 0, 100);
}

static int32_t CurrentHour(void)
{
    uint8_t hours, minutes, seconds;
    Rtc_GetTime(&hours, &minutes, &seconds);
    return fakeHour >= 0 ? fakeHour : hours;
}

static void UpdateReservoir(void)
{
#if USE_WATER_LEVEL
    uint32_t raw = ReadAdc(ADC_CHANNEL_9);
    // Two thresholds, so ripples near the probe tip can't toggle between empty and refilled.
    if (raw < WATER_EMPTY_RAW)
        reservoirEmpty = true;
    else if (raw > WATER_REFILLED_RAW)
        reservoirEmpty = false;
#endif
}

static void EnterState(PlantState next)
{
    status.state = next;
    stateTick = HAL_GetTick();
    // The only place that switches the pump, so no forgotten branch can leave it running.
    HAL_GPIO_WritePin(PUMP_GPIO_Port, PUMP_Pin, next == PLANT_WATERING ? GPIO_PIN_SET : GPIO_PIN_RESET);
    LOG("state %s\n", Plant_StateName(next));
}

static void StartWatering(void)
{
    // Clamped here rather than only in the menu, so the 15 s limit holds whatever sets the value.
    wateringSeconds = Clamp(settings.waterSeconds, 1, PLANT_MAX_WATER_SECONDS);

    uint8_t seconds;
    Rtc_GetTime(&status.lastWaterHour, &status.lastWaterMinute, &seconds);
    status.hasWatered = true;
    status.lastWaterSeconds = wateringSeconds;
    status.wateringsToday++;
    EnterState(PLANT_WATERING);
}

static bool Measure(void)
{
    status.moisturePercent = ReadMoisturePercent();

    int32_t hour = CurrentHour();
    // "Hour went down" instead of exactly 23 -> 0 also covers a clock that was set back.
    if (hour < previousHour)
        status.wateringsToday = 0;
    previousHour = hour;

    bool dry = status.moisturePercent < settings.thresholdPercent;
    bool daytime = hour >= settings.startHour && hour < settings.endHour;
    bool underLimit = status.wateringsToday < PLANT_MAX_WATERINGS_PER_DAY;
    return dry && daytime && underLimit;
}

void Plant_Init(void)
{
    // Back-dated so the first measurement runs right away instead of after 10 s.
    measureTick = HAL_GetTick() - MEASURE_PERIOD_MS;
    EnterState(PLANT_MONITOR);
}

void Plant_Update(void)
{
    uint32_t now = HAL_GetTick();

    if (now - reservoirTick >= RESERVOIR_PERIOD_MS)
    {
        reservoirTick = now;
        UpdateReservoir();
    }
    if (reservoirEmpty && status.state != PLANT_NO_WATER)
        EnterState(PLANT_NO_WATER);

    bool needsWater = false;
    if (now - measureTick >= MEASURE_PERIOD_MS)
    {
        measureTick = now;
        needsWater = Measure();
    }

    switch (status.state)
    {
    case PLANT_MONITOR:
        if (needsWater)
            StartWatering();
        break;

    case PLANT_WATERING:
        if (now - stateTick >= (uint32_t)wateringSeconds * 1000)
            EnterState(PLANT_SOAKING);
        break;

    case PLANT_SOAKING:
        if (now - stateTick >= soakSeconds * 1000)
            EnterState(PLANT_MONITOR);
        break;

    case PLANT_NO_WATER:
        if (!reservoirEmpty)
            EnterState(PLANT_MONITOR);
        break;
    }
}

const PlantStatus *Plant_GetStatus(void)
{
    return &status;
}

const char *Plant_StateName(PlantState state)
{
    switch (state)
    {
    case PLANT_MONITOR:
        return "MONITOR";
    case PLANT_WATERING:
        return "WATERING";
    case PLANT_SOAKING:
        return "SOAKING";
    case PLANT_NO_WATER:
        return "NO WATER!";
    }
    return "?";
}
