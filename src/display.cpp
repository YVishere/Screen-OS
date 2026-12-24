#include "display.h"
#include "SD_intf.h"

#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/sys/util.h>

LOG_MODULE_REGISTER(display, LOG_LEVEL_INF);

#define SCREEN_WIDTH  DT_PROP(DT_CHOSEN(zephyr_display), width)
#define SCREEN_HEIGHT DT_PROP(DT_CHOSEN(zephyr_display), height)
#define ROWS_PER_WRITE 8

BUILD_ASSERT(SCREEN_HEIGHT % ROWS_PER_WRITE == 0);

static const struct device *const tft = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
static uint16_t pixels[SCREEN_WIDTH * ROWS_PER_WRITE] __aligned(4);

static const uint16_t colors[] = {TFT_RED, TFT_GREEN, TFT_BLUE, TFT_YELLOW, TFT_CYAN, TFT_MAGENTA};

void fillScreen(uint16_t color) {
    for (uint16_t &pixel : pixels) {
        pixel = sys_cpu_to_be16(color);
    }

    struct display_buffer_descriptor block = {};
    block.buf_size = sizeof(pixels);
    block.width = SCREEN_WIDTH;
    block.height = ROWS_PER_WRITE;
    block.pitch = SCREEN_WIDTH;

    for (int row = 0; row < SCREEN_HEIGHT; row += ROWS_PER_WRITE) {
        display_write(tft, 0, row, &block, pixels);
    }
}

void rotateColors() {
    static uint8_t colorIndex = 0;
    fillScreen(colors[colorIndex]);
    colorIndex = (colorIndex + 1) % ARRAY_SIZE(colors);
}

void initDisplay(bool SD_enable) {
    if (!device_is_ready(tft)) {
        LOG_ERR("Display not ready");
        return;
    }

    display_blanking_off(tft);
    fillScreen(TFT_CYAN);

    if (!SD_enable) {
        LOG_INF("Display initialized without SD card.");
        return;
    }

    if (mountTftSdCard() != 0) {
        return;
    }

    LOG_INF("Initialization done.");
}
