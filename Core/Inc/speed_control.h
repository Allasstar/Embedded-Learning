#pragma once

extern float kp;
extern float ki;
extern float kd;
extern float targetRpm;

void SpeedControl_Init(void);
void SpeedControl_Update(void);
