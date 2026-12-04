#pragma once
#include <stdbool.h>
#include <stdint.h>

bool Bmp280_Init(void);
bool Bmp280_Read(int32_t *centiCelsius, uint32_t *pascal);
