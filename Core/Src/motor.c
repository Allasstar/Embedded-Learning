#include "motor.h"
#include "main.h"
#include "timer.h"

#define PWM_MAX 8400
#define SLOTS 20
#define COUNT_WINDOW_MS 100
#define GLITCH_US 300
#define STOP_TIMEOUT_US 200000

extern TIM_HandleTypeDef htim10;

static int32_t currentSpeed;

static volatile uint32_t pulseCount;
static volatile uint32_t lastPulseCycles;
static volatile uint32_t periodUs;

static uint32_t lastCount;
static uint32_t rpmCounting;
static Timer countTimer = { .periodMs = COUNT_WINDOW_MS };

static uint32_t UsSince(uint32_t startCycles)
{
    return (DWT->CYCCNT - startCycles) / (SystemCoreClock / 1000000);
}

void Motor_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    Motor_Set(0);
    HAL_TIM_PWM_Start(&htim10, TIM_CHANNEL_1);
    Timer_Restart(&countTimer);
}

void Motor_Update(void)
{
    if (!Timer_Fired(&countTimer))
        return;

    // Subtracting the previous total instead of zeroing the counter can't lose a pulse that lands between read and reset
    uint32_t count = pulseCount;
    rpmCounting = (count - lastCount) * 60000 / (COUNT_WINDOW_MS * SLOTS);
    lastCount = count;
}

void Motor_Set(int32_t speed)
{
    if (speed > MOTOR_SPEED_MAX) speed = MOTOR_SPEED_MAX;
    if (speed < -MOTOR_SPEED_MAX) speed = -MOTOR_SPEED_MAX;
    currentSpeed = speed;

    uint32_t duty = (uint32_t)(speed < 0 ? -speed : speed) * PWM_MAX / MOTOR_SPEED_MAX;

    if (speed >= 0)
    {
        HAL_GPIO_WritePin(MOTOR_DIR_GPIO_Port, MOTOR_DIR_Pin, GPIO_PIN_RESET);
        __HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, duty);
    }
    else
    {
        // With IB high, IA high means brake, so the drive time is IA's low time
        HAL_GPIO_WritePin(MOTOR_DIR_GPIO_Port, MOTOR_DIR_Pin, GPIO_PIN_SET);
        __HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, PWM_MAX - duty);
    }
}

int32_t Motor_GetSpeed(void)
{
    return currentSpeed;
}

void Motor_OnPulse(void)
{
    uint32_t elapsed = UsSince(lastPulseCycles);
    // Slow edges through the sensor's comparator can trigger twice; real pulses are always > 10 ms apart
    if (elapsed < GLITCH_US)
        return;

    periodUs = elapsed;
    lastPulseCycles = DWT->CYCCNT;
    pulseCount++;
}

uint32_t Motor_RpmCounting(void)
{
    return rpmCounting;
}

uint32_t Motor_RpmFromPeriod(void)
{
    // Without a timeout a stopped motor would keep reporting its last period forever
    if (UsSince(lastPulseCycles) > STOP_TIMEOUT_US)
        periodUs = 0;

    uint32_t period = periodUs;
    if (period == 0)
        return 0;
    return 60000000UL / (period * SLOTS);
}
