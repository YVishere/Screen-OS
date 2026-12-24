#include "IOManagement.h"
#include "SD_intf.h"
#include "debug.h"
#include "display.h"

#include <stdlib.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

#define JOYSTICK_CHANGE_THRESHOLD 100
#define LOOP_DELAY_MS             10
#define DISPLAY_STACK_SIZE        2048
#define DISPLAY_PRIORITY          10

struct JoystickPositions {
    int joy1H;
    int joy1V;
    int joy2H;
    int joy2V;
};

struct Button {
    const char *name;
    const struct gpio_dt_spec &pin;
    ButtonState previousState;
};

static JoystickPositions readJoysticks() {
    return {
        readJoystickAxis(JOY1_H),
        readJoystickAxis(JOY1_V),
        readJoystickAxis(JOY2_H),
        readJoystickAxis(JOY2_V),
    };
}

static bool axisMoved(int current, int previous) {
    return abs(current - previous) > JOYSTICK_CHANGE_THRESHOLD;
}

static bool joysticksMoved(const JoystickPositions &current, const JoystickPositions &previous) {
    return axisMoved(current.joy1H, previous.joy1H) || axisMoved(current.joy1V, previous.joy1V) ||
           axisMoved(current.joy2H, previous.joy2H) || axisMoved(current.joy2V, previous.joy2V);
}

static void reportJoystickMovement(uint8_t expanderInputs) {
    static JoystickPositions lastReported = {};

    const JoystickPositions current = readJoysticks();
    if (!joysticksMoved(current, lastReported)) {
        return;
    }

    lastReported = current;
    LOG_INF("Joy1 H: %d V: %d | Joy2 H: %d V: %d | Buttons: 0x%02X",
            current.joy1H, current.joy1V, current.joy2H, current.joy2V, expanderInputs);
}

static void reportButtonChanges() {
    static Button buttons[] = {
        {"JOY1", JOY1_BUTTON, BUTTON_RELEASED},
        {"JOY2", JOY2_BUTTON, BUTTON_RELEASED},
        {"SW_OK", SW_OK, BUTTON_RELEASED},
        {"SW_BACK", SW_BACK, BUTTON_RELEASED},
    };

    for (Button &button : buttons) {
        const ButtonState currentState = readButton(button.pin);
        if (currentState != button.previousState) {
            button.previousState = currentState;
            LOG_INF("%s Button: %s", button.name, currentState == BUTTON_PRESSED ? "PRESSED" : "RELEASED");
        }
    }
}

static void runDebugLoop() {
    static uint8_t expanderInputs = readButtonIoExpander();

    if (buttonIoExpanderIntFlag) {
        expanderInputs = readButtonIoExpander();
    }

    reportJoystickMovement(expanderInputs);
    reportButtonChanges();
}

static void runDisplayLoop(void *, void *, void *) {
    while (true) {
        rotateColors();
        k_msleep(LOOP_DELAY_MS);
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

#if DEBUG_LOOP
    k_thread_start(displayThread);
#endif

    while (true) {
#if DEBUG_LOOP
        runDebugLoop();
#endif
        k_msleep(LOOP_DELAY_MS);
    }
}
