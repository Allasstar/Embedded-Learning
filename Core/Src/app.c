#include "app.h"
#include "blue_button.h"
#include "log.h"
#include "main.h"
#include "motor.h"
#include "timer.h"

#define PRESET_COUNT (sizeof(presets) / sizeof(presets[0]))
#define MODE_RAMP PRESET_COUNT
#define RAMP_STEP 5

static const int16_t presets[] = {0, 500, 1000, 0, -500, -1000};
static uint8_t mode;
static int8_t rampDirection;
static Timer rampTimer = { .periodMs = 50 };
static Timer logTimer = { .periodMs = 100 };

static void NextMode(void);
static void UpdateRamp(void);

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == SPEED_Pin)
        Motor_OnPulse();
}

void App_Start(void)
{
    Motor_Init();
    LOG("App started\n");
}

void App_Update(void)
{
    Motor_Update();

    if (BlueButton_WasPressed())
        NextMode();

    if (mode == MODE_RAMP && Timer_Fired(&rampTimer))
        UpdateRamp();

    if (Timer_Fired(&logTimer))
    {
        LOG("%ld, %lu, %lu\n",
            (long)Motor_GetSpeed(),
            (unsigned long)Motor_RpmCounting(),
            (unsigned long)Motor_RpmFromPeriod());
    }
}

static void NextMode(void)
{
    mode = (mode + 1) % (PRESET_COUNT + 1);

    if (mode == MODE_RAMP)
    {
        LOG("Ramp\n");
        rampDirection = 1;
        Motor_Set(0);
        Timer_Restart(&rampTimer);
        return;
    }

    Motor_Set(presets[mode]);
}

static void UpdateRamp(void)
{
    int32_t speed = Motor_GetSpeed() + rampDirection * RAMP_STEP;

    if (speed >= MOTOR_SPEED_MAX)
    {
        speed = MOTOR_SPEED_MAX;
        rampDirection = -1;
    }
    else if (speed <= 0)
    {
        speed = 0;
        rampDirection = 0;
    }

    Motor_Set(speed);
}
