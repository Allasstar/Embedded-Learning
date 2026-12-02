#pragma once
#include <stdbool.h>

bool Accel_Init(void);
const char *Accel_Name(void);
void Accel_Read(float *ax, float *ay, float *az);
