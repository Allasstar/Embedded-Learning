#pragma once
#include <stdint.h>

#define OLED_WIDTH 128
#define OLED_HEIGHT 64

void Oled_Init(void);
void Oled_Clear(void);
void Oled_Update(void);
uint8_t Oled_IsBusy(void);
void Oled_OnI2cError(void);
void Oled_DrawPixel(int32_t x, int32_t y, uint8_t on);
void Oled_FillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint8_t on);
void Oled_DrawChar(int32_t x, int32_t y, char c);
void Oled_DrawString(int32_t x, int32_t y, const char *text);
void Oled_DrawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint8_t on);
void Oled_DrawCircle(int32_t centerX, int32_t centerY, int32_t radius, uint8_t on);
void Oled_DrawCharScaled(int32_t x, int32_t y, char c, int32_t scale);
void Oled_DrawStringScaled(int32_t x, int32_t y, const char *text, int32_t scale);
