#include "app.h"
#include "accel.h"
#include "blue_button.h"
#include "log.h"
#include "main.h"
#include "mpu6050.h"
#include "oled.h"
#include "tilt.h"
#include "timer.h"

#define SCREEN_COUNT 2
#define CENTER_X 64
#define CENTER_Y 32
#define PIXELS_PER_DEGREE 1.5f
#define RING_RADIUS 8
#define BUBBLE_HALF 3

static Timer sampleTimer = {.periodMs = 10};
static Timer drawTimer = {.periodMs = 100};
static Timer logTimer = {.periodMs = 200};

static Tilt tilt;
static uint32_t lastSampleTick;
static uint8_t screen = 0;
static bool accelPresent;

static int32_t Clamp(int32_t value, int32_t low, int32_t high);
static void DrawFrame(void);
static void DrawBubbleScreen(void);
static void DrawCompareScreen(void);

void App_Start(void)
{
    LOG("App started\n");

    // The gyro calibration reads over blocking I2C, so it must finish before Oled_Init starts the first DMA frame.
    Mpu_Init();
    LOG("Keep the board still...\n");
    Mpu_CalibrateGyro();
    accelPresent = Accel_Init();
    Oled_Init();

    lastSampleTick = HAL_GetTick();
}

void App_Update(void)
{
    if (BlueButton_WasPressed())
        screen = (screen + 1) % SCREEN_COUNT;

    MpuData sample;
    if (Mpu_PollSample(&sample))
    {
        uint32_t now = HAL_GetTick();
        Tilt_Update(&tilt, &sample, (now - lastSampleTick) / 1000.0f);
        lastSampleTick = now;
    }

    // The OLED frame and the MPU read are both DMA transfers on I2C1: each one starts only when the bus is idle.
    // Checking busy first leaves the timer unconsumed, so the work runs as soon as the bus frees up.
    if (!Oled_IsBusy() && !Mpu_IsBusy() && Timer_Fired(&sampleTimer))
        Mpu_StartRead();

    if (!Oled_IsBusy() && !Mpu_IsBusy() && Timer_Fired(&drawTimer))
        DrawFrame();
}

static int32_t Clamp(int32_t value, int32_t low, int32_t high)
{
    if (value < low)
        return low;
    if (value > high)
        return high;
    return value;
}

static void DrawFrame(void)
{
    Oled_Clear();
    if (screen == 0)
        DrawBubbleScreen();
    else
        DrawCompareScreen();
    Oled_Update();

    if (Timer_Fired(&logTimer))
        LOG("roll %ld pitch %ld\n", (int32_t)tilt.roll, (int32_t)tilt.pitch);
}

static void DrawBubbleScreen(void)
{
    int32_t x = Clamp(CENTER_X + (int32_t)(tilt.roll * PIXELS_PER_DEGREE), BUBBLE_HALF + 1, OLED_WIDTH - BUBBLE_HALF - 2);
    int32_t y = Clamp(CENTER_Y + (int32_t)(tilt.pitch * PIXELS_PER_DEGREE), BUBBLE_HALF + 1, OLED_HEIGHT - BUBBLE_HALF - 2);

    char text[16];
    snprintf(text, sizeof(text), "R %ld P %ld", (int32_t)tilt.roll, (int32_t)tilt.pitch);

    Oled_DrawLine(0, CENTER_Y, OLED_WIDTH - 1, CENTER_Y, 1);
    Oled_DrawLine(CENTER_X, 0, CENTER_X, OLED_HEIGHT - 1, 1);
    Oled_DrawCircle(CENTER_X, CENTER_Y, RING_RADIUS, 1);
    Oled_FillRect(x - BUBBLE_HALF, y - BUBBLE_HALF, 2 * BUBBLE_HALF + 1, 2 * BUBBLE_HALF + 1, 1);
    Oled_DrawString(0, 0, text);
}

static void DrawCompareScreen(void)
{
    char text[22];

    snprintf(text, sizeof(text), "MPU6050 R %ld P %ld", (int32_t)tilt.roll, (int32_t)tilt.pitch);
    Oled_DrawString(0, 0, text);

    if (!accelPresent)
    {
        Oled_DrawString(0, 16, Accel_Name());
        return;
    }

    float ax, ay, az, roll, pitch;
    Accel_Read(&ax, &ay, &az);
    Tilt_FromAccel(ax, ay, az, &roll, &pitch);

    snprintf(text, sizeof(text), "%s R %ld P %ld", Accel_Name(), (int32_t)roll, (int32_t)pitch);
    Oled_DrawString(0, 16, text);

    snprintf(text, sizeof(text), "mg %ld %ld %ld", (int32_t)(ax * 1000), (int32_t)(ay * 1000), (int32_t)(az * 1000));
    Oled_DrawString(0, 32, text);
}
