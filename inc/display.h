#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>

#define TFT_RED     0xF800
#define TFT_GREEN   0x07E0
#define TFT_BLUE    0x001F
#define TFT_YELLOW  0xFFE0
#define TFT_CYAN    0x07FF
#define TFT_MAGENTA 0xF81F

void initDisplay(bool SD_enable = true);
void fillScreen(uint16_t color);
void rotateColors();

#endif
