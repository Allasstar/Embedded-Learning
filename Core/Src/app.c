#include "app.h"
#include "blue_button.h"
#include "log.h"
#include "main.h"
#include "motor.h"
#include "speed_control.h"

#define TARGET_LOW_RPM 60.0f
#define TARGET_HIGH_RPM 140.0f

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == SPEED_Pin)
        Motor_OnPulse();
}

void App_Start(void)
{
    Motor_Init();
    SpeedControl_Init();
    LOG("App started\n");
    LOG("tick,target,rpm,output\n");
}

void App_Update(void)
{
    if (BlueButton_WasPressed())
        targetRpm = (targetRpm == TARGET_LOW_RPM) ? TARGET_HIGH_RPM : TARGET_LOW_RPM;

    SpeedControl_Update();
}
