#pragma once
#include <stdint.h>

#define OLED_WIDTH 128
#define OLED_HEIGHT 64

void Oled_Init(void);
void Oled_Clear(void);
void Oled_Update(void);
void Oled_DrawString(int32_t x, int32_t y, const char *text, uint8_t inverted);
