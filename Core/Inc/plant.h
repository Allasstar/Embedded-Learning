#pragma once
#include <stdbool.h>
#include <stdint.h>

#define PLANT_MAX_WATER_SECONDS 15
#define PLANT_MAX_WATERINGS_PER_DAY 6

typedef enum
{
    PLANT_MONITOR,
    PLANT_WATERING,
    PLANT_SOAKING,
    PLANT_NO_WATER,
} PlantState;

typedef struct
{
    int32_t thresholdPercent;
    int32_t waterSeconds;
    int32_t startHour;
    int32_t endHour;
} Settings;

typedef struct
{
    PlantState state;
    int32_t moisturePercent;
    int32_t wateringsToday;
    bool hasWatered;
    uint8_t lastWaterHour;
    uint8_t lastWaterMinute;
    int32_t lastWaterSeconds;
} PlantStatus;

extern Settings settings;

void Plant_Init(void);
void Plant_Update(void);
const PlantStatus *Plant_GetStatus(void);
const char *Plant_StateName(PlantState state);
