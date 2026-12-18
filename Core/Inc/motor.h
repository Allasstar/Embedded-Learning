#pragma once

#include <stdint.h>

#define MOTOR_OUTPUT_MAX 1000

void Motor_Init(void);
void Motor_Set(int32_t permille);
void Motor_OnPulse(void);
uint32_t Motor_GetRpm(void);
