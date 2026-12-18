#include "speed_control.h"
#include "log.h"
#include "main.h"
#include "motor.h"
#include "timer.h"

#define CONTROL_PERIOD_MS 50
#define RPM_SMOOTHING 0.3f
#define LOG_EVERY_STEPS 1

// Global, not static, so the debugger's Watch window can edit them while the loop runs
float kp = 2.0f;
float ki = 0.0f;
float kd = 0.0f;
float targetRpm = 0.0f;

static float integral;
static float previousRpm;
static float rpm;
static float output;
static uint32_t stepCount;
static Timer controlTimer = { .periodMs = CONTROL_PERIOD_MS };

static float Clamp(float value, float low, float high)
{
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static void Control(float dt)
{
    rpm += ((float)Motor_GetRpm() - rpm) * RPM_SMOOTHING;

    float error = targetRpm - rpm;
    // Derivative of the measurement, not of the error, so a target jump doesn't kick the motor
    float derivative = -(rpm - previousRpm) / dt;
    previousRpm = rpm;

    float unclamped = kp * error + ki * (integral + error * dt) + kd * derivative;
    output = Clamp(unclamped, 0.0f, (float)MOTOR_OUTPUT_MAX);

    // Anti-windup: a saturated output (e.g. stalled motor) must not keep growing the integral
    if (unclamped == output)
        integral += error * dt;

    if (targetRpm <= 0.0f)
    {
        output = 0.0f;
        integral = 0.0f;
    }

    Motor_Set((int32_t)output);
}

void SpeedControl_Init(void)
{
    Timer_Restart(&controlTimer);
}

void SpeedControl_Update(void)
{
    // Timer_Fired advances by whole periods, so dt stays exact even if a call comes late
    if (!Timer_Fired(&controlTimer))
        return;

    Control(CONTROL_PERIOD_MS / 1000.0f);

    // nano.specs printf has no %f, so log integers
    if (++stepCount % LOG_EVERY_STEPS == 0)
    {
        LOG("%lu,%ld,%ld,%ld\n",
            (unsigned long)HAL_GetTick(),
            (long)targetRpm,
            (long)rpm,
            (long)output);
    }
}
