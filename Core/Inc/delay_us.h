#pragma once
#include <stdint.h>

void DelayUs_Init(void);
void DelayUs(uint32_t us);
uint32_t UsStamp(void);
uint32_t UsSince(uint32_t stamp);
