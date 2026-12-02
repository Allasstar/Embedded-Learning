#include "app.h"
#include "blue_button.h"
#include "graph.h"
#include "log.h"
#include "main.h"
#include "oled.h"
#include "timer.h"

#define LED_COUNT (sizeof(ledPins) / sizeof(ledPins[0]))

#define BALL_SIZE 4
#define BALL_AREA_TOP 24
#define SCREEN_COUNT 3
#define GRAPH_MAX 4095

static const uint16_t ledPins[] = {LD4_Pin, LD3_Pin, LD5_Pin, LD6_Pin};
static uint8_t ledIndex = 0;
static Timer blinkTimer = {.periodMs = 1000, .activeMs = 500};
static Timer frameTimer = {.periodMs = 33};
static Timer measureTimer = {.periodMs = 1000};

static uint8_t screen = 0;

static int32_t ballX = 10;
static int32_t ballY = BALL_AREA_TOP + 5;
static int32_t ballVelocityX = 2;
static int32_t ballVelocityY = 1;

static void WriteLedPin(uint8_t index, GPIO_PinState pinState);
static void MoveBall(void);
static void DrawFrame(void);
static void DrawDashboardScreen(uint32_t now);
static void DrawShapesScreen(uint32_t now);
static void DrawGraphScreen(uint32_t now);

void App_Start(void)
{
    LOG("App started\n");

    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    Oled_Init();
}

void App_Update(void)
{
    if (BlueButton_WasPressed())
    {
        ledIndex = (ledIndex + 1) % LED_COUNT;
        screen = (screen + 1) % SCREEN_COUNT;
        LOG("ledIndex = %d, screen = %d\n", ledIndex, screen);

        for (uint8_t i = 0; i < LED_COUNT; i++)
        {
            WriteLedPin(i, GPIO_PIN_RESET);
        }
    }

    if (Timer_IsActive(&blinkTimer))
    {
        WriteLedPin(ledIndex, GPIO_PIN_SET);
    }
    else
    {
        WriteLedPin(ledIndex, GPIO_PIN_RESET);
    }

    // Busy check first: while busy, the timer isn't consumed, so the frame is drawn as soon as the transfer ends.
    if (!Oled_IsBusy() && Timer_Fired(&frameTimer))
    {
        MoveBall();
        DrawFrame();
    }
}

static void WriteLedPin(uint8_t index, GPIO_PinState pinState)
{
    HAL_GPIO_WritePin(GPIOD, ledPins[index], pinState);
}

static void MoveBall(void)
{
    ballX += ballVelocityX;
    ballY += ballVelocityY;

    if (ballX <= 0 || ballX >= OLED_WIDTH - BALL_SIZE)
        ballVelocityX = -ballVelocityX;
    if (ballY <= BALL_AREA_TOP || ballY >= OLED_HEIGHT - BALL_SIZE)
        ballVelocityY = -ballVelocityY;
}

static void DrawFrame(void)
{
    uint32_t now = HAL_GetTick();

    Oled_Clear();
    switch (screen)
    {
    case 0:
        DrawDashboardScreen(now);
        break;
    case 1:
        DrawShapesScreen(now);
        break;
    default:
        DrawGraphScreen(now);
        break;
    }

    uint32_t updateStart = DWT->CYCCNT;
    Oled_Update();
    uint32_t updateUs = (DWT->CYCCNT - updateStart) / (SystemCoreClock / 1000000);

    if (Timer_Fired(&measureTimer))
        LOG("Oled_Update: %lu us\n", updateUs);
}

static void DrawDashboardScreen(uint32_t now)
{
    char text[22];

    snprintf(text, sizeof(text), "Up %lus", now / 1000);
    Oled_DrawString(0, 0, text);
    Oled_FillRect(0, 12, (now % 5000) * OLED_WIDTH / 5000, 8, 1);
    Oled_FillRect(ballX, ballY, BALL_SIZE, BALL_SIZE, 1);
}

static void DrawShapesScreen(uint32_t now)
{
    Oled_DrawStringScaled(0, 0, "Shapes", 2);
    Oled_DrawLine(0, 20, 60, 63, 1);
    Oled_DrawLine(0, 63, 60, 20, 1);
    Oled_DrawLine(0, 20, 60, 20, 1);
    Oled_DrawCircle(96, 44, 4 + (now / 100) % 16, 1);
}

static void DrawGraphScreen(uint32_t now)
{
    // Triangle wave standing in for an ADC reading (lesson 08 potentiometer): swap this line for the real sample.
    uint32_t phase = (now / 2) % 8192;
    Graph_Push(phase < 4096 ? phase : 8191 - phase);

    Oled_DrawString(0, 0, "Graph");
    Oled_DrawLine(0, 11, OLED_WIDTH - 1, 11, 1);
    Graph_Draw(12, OLED_HEIGHT - 12, GRAPH_MAX);
}
