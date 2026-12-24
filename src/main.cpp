#include "IOManagement.h"
#include "SD_intf.h"
#include "debug.h"
#include "display/display.h"
#include "display/fileBrowser.h"
#include "display/fps.h"
#include "inputs.h"
#include "priorities.h"

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

#define FRAME_DELAY_MS     10
#define DISPLAY_STACK_SIZE 4096

static void runDisplayLoop(void *, void *, void *) {
    if (!DEBUG_LOOP) {
        startFileBrowser();
    }

    while (true) {
        if (DEBUG_LOOP) {
            rotateColors();
        } else {
            updateFileBrowser();
        }
        drawFps();
        k_msleep(FRAME_DELAY_MS);
    }
}

K_THREAD_DEFINE(displayThread, DISPLAY_STACK_SIZE, runDisplayLoop, nullptr, nullptr, nullptr,
                DISPLAY_PRIORITY, 0, SYS_FOREVER_MS);

int main() {
    initIO();

    if (isSdCardDetected()) {
        LOG_INF("SD card in holder detected");
        mountHolderSdCard();
        initDisplay(false);
    } else {
        initDisplay(true);
    }

    startInputThreads();
    k_thread_start(displayThread);
    return 0;
}
