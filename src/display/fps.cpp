#include "display/fps.h"
#include "display/layout.h"

#include <stdio.h>

#include <zephyr/kernel.h>

static uint32_t previousFrameCycles = 0;

void drawFps() {
    const uint32_t currentCycles = k_cycle_get_32();
    const uint32_t frameTimeUs = k_cyc_to_us_ceil32(currentCycles - previousFrameCycles);
    previousFrameCycles = currentCycles;

    char text[FPS_COLUMNS + 1];
    snprintf(text, sizeof(text), "FPS %4u", (unsigned int)(USEC_PER_SEC / frameTimeUs));
    drawText(PATH_COLUMNS, HEADER_ROW, FPS_COLUMNS, text);
}
