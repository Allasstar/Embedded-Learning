#include "encoder.h"
#include "main.h"

#define EDGES_PER_DETENT 4

extern TIM_HandleTypeDef htim2;

static uint16_t lastCount;

void Encoder_Init(void)
{
    HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
    lastCount = __HAL_TIM_GET_COUNTER(&htim2);
}

int32_t Encoder_GetSteps(void)
{
    uint16_t count = __HAL_TIM_GET_COUNTER(&htim2);
    // The signed 16-bit difference stays correct across the 65535 -> 0 wrap.
    int16_t delta = (int16_t)(count - lastCount);
    int32_t steps = delta / EDGES_PER_DETENT;
    // Consume only whole detents so a half-turned knob isn't lost.
    lastCount += steps * EDGES_PER_DETENT;
    return steps;
}
