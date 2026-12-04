#pragma once
#include <stdbool.h>
#include <stdint.h>

bool Dht11_Read(int32_t *celsiusTenths, int32_t *humidityPercent);
