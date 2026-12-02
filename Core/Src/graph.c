#include "graph.h"
#include "oled.h"

static uint16_t samples[OLED_WIDTH];
static uint32_t head;

void Graph_Push(uint16_t sample)
{
    samples[head] = sample;
    head = (head + 1) % OLED_WIDTH;
}

void Graph_Draw(int32_t top, int32_t height, uint16_t maxValue)
{
    int32_t previousY = 0;

    // head points at the oldest sample, so column 0 is the oldest and the newest lands on the right edge.
    for (int32_t column = 0; column < OLED_WIDTH; column++)
    {
        uint16_t sample = samples[(head + column) % OLED_WIDTH];
        if (sample > maxValue)
            sample = maxValue;

        int32_t y = top + (height - 1) - (int32_t)sample * (height - 1) / maxValue;
        if (column == 0)
            previousY = y;

        Oled_DrawLine(column - 1, previousY, column, y, 1);
        previousY = y;
    }
}
