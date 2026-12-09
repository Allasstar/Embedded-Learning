#pragma once

#include <stdint.h>

#define MOTOR_SPEED_MAX 1000

void Motor_Init(void);
void Motor_Update(void);
void Motor_Set(int32_t speed);
int32_t Motor_GetSpeed(void);
void Motor_OnPulse(void);
uint32_t Motor_RpmCounting(void);
uint32_t Motor_RpmFromPeriod(void);
