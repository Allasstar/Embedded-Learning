#pragma once
#include <stdbool.h>
#include <stdint.h>

void Rtc_Init(void);
bool Rtc_IsHalted(void);
void Rtc_SetTime(uint8_t hours, uint8_t minutes, uint8_t seconds);
void Rtc_GetTime(uint8_t *hours, uint8_t *minutes, uint8_t *seconds);
