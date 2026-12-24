#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>

#include <zephyr/devicetree.h>

#define SCREEN_WIDTH  DT_PROP(DT_CHOSEN(zephyr_display), width)
#define SCREEN_HEIGHT DT_PROP(DT_CHOSEN(zephyr_display), height)

#define TFT_BLACK   0x0000
#define TFT_WHITE   0xFFFF
#define TFT_RED     0xF800
#define TFT_GREEN   0x07E0
#define TFT_BLUE    0x001F
#define TFT_YELLOW  0xFFE0
#define TFT_CYAN    0x07FF
#define TFT_MAGENTA 0xF81F

void initDisplay(bool SD_enable = true);
void drawPixels(int x, int y, int width, int height, const uint16_t *pixels);
void fillScreen(uint16_t color);
void rotateColors();

#endif
