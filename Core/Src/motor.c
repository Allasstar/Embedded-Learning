#include "motor.h"
#include "main.h"

#define PWM_MAX 8400
#define SLOTS 20
#define GLITCH_US 300
#define STOP_TIMEOUT_US 200000

extern TIM_HandleTypeDef htim10;

static volatile uint32_t lastPulseCycles;
static volatile uint32_t periodUs;

static uint32_t UsSince(uint32_t startCycles)
{
    // Only the difference is converted: raw cycle stamps wrap cleanly at 2^32, converted µs would not
    return (DWT->CYCCNT - startCycles) / (SystemCoreClock / 1000000);
}

void Motor_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    HAL_GPIO_WritePin(MOTOR_DIR_GPIO_Port, MOTOR_DIR_Pin, GPIO_PIN_RESET);
    Motor_Set(0);
    HAL_TIM_PWM_Start(&htim10, TIM_CHANNEL_1);
}

void Motor_Set(int32_t permille)
{
    if (permille < 0) permille = 0;
    if (permille > MOTOR_OUTPUT_MAX) permille = MOTOR_OUTPUT_MAX;
    __HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, (uint32_t)permille * PWM_MAX / MOTOR_OUTPUT_MAX);
}

void Motor_OnPulse(void)
{
    uint32_t elapsed = UsSince(lastPulseCycles);
    // Slow edges through the sensor's comparator can trigger twice; real pulses are always > 10 ms apart
    if (elapsed < GLITCH_US)
        return;

    periodUs = elapsed;
    lastPulseCycles = DWT->CYCCNT;
}

uint32_t Motor_GetRpm(void)
{
    // Clearing the period keeps a stopped motor at 0 even after the cycle counter wraps
    if (UsSince(lastPulseCycles) > STOP_TIMEOUT_US)
        periodUs = 0;

    uint32_t period = periodUs;
    if (period == 0)
        return 0;
    return 60000000UL / (period * SLOTS);
}
