#include "delay_us.h"
#include "main.h"

static uint32_t cyclesPerUs;

void DelayUs_Init(void)
{
    cyclesPerUs = SystemCoreClock / 1000000;
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

void DelayUs(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t cycles = us * cyclesPerUs;
    while (DWT->CYCCNT - start < cycles)
    {
    }
}

uint32_t UsStamp(void)
{
    return DWT->CYCCNT;
}

// Subtract raw cycle counts and divide only the difference, so the 2^32 wrap of CYCCNT cancels out.
uint32_t UsSince(uint32_t stamp)
{
    return (DWT->CYCCNT - stamp) / cyclesPerUs;
}
