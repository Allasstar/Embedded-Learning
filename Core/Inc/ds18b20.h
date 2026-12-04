#pragma once
#include <stdbool.h>
#include <stdint.h>

void Ds18b20_Update(void);
bool Ds18b20_GetTenths(int32_t *celsiusTenths);
