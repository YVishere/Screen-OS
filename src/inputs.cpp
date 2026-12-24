#include "inputs.h"
#include "IOManagement.h"
#include "debug.h"
#include "priorities.h"

#include <stdlib.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(inputs, LOG_LEVEL_INF);

#define INPUT_STACK_SIZE          2048
#define INPUT_POLL_MS             10
#define DEBOUNCE_MS               20
#define JOYSTICK_CHANGE_THRESHOLD 100
#define JOYSTICK_CENTER           2048
#define JOYSTICK_DEADZONE         800
#define FIRST_REPEAT_DELAY_MS     400
#define REPEAT_DELAY_MS           150
#define MAX_PENDING_EVENTS        8

struct Debouncer {
    int stableValue;
    int latestValue;
    int64_t latestChangeTime;
};

struct Button {
    const char *name;
    const struct gpio_dt_spec &pin;
    Debouncer state;
};

struct JoystickPositions {
    int joy1H;
    int joy1V;
    int joy2H;
    int joy2V;
};

enum ButtonIndex {
    JOY1_INDEX,
    JOY2_INDEX,
    OK_INDEX,
    BACK_INDEX
};

enum JoystickDirection {
    JOYSTICK_CENTERED,
    JOYSTICK_UP,
    JOYSTICK_DOWN
};

K_MSGQ_DEFINE(navigationEvents, sizeof(NavigationEvent), MAX_PENDING_EVENTS, 4);

static volatile uint8_t expanderInputs = 0xFF;

static Button buttons[] = {
    {"JOY1", JOY1_BUTTON, {BUTTON_RELEASED, BUTTON_RELEASED, 0}},
    {"JOY2", JOY2_BUTTON, {BUTTON_RELEASED, BUTTON_RELEASED, 0}},
    {"SW_OK", SW_OK, {BUTTON_RELEASED, BUTTON_RELEASED, 0}},
    {"SW_BACK", SW_BACK, {BUTTON_RELEASED, BUTTON_RELEASED, 0}},
};

static bool stableValueChanged(Debouncer &debouncer, int value) {
    const int64_t now = k_uptime_get();

    if (value != debouncer.latestValue) {
        debouncer.latestValue = value;
        debouncer.latestChangeTime = now;
        return false;
    }

    if (value == debouncer.stableValue || now - debouncer.latestChangeTime < DEBOUNCE_MS) {
        return false;
    }

    debouncer.stableValue = value;
    return true;
}

static void sendNavigationEvent(NavigationEvent event) {
    k_msgq_put(&navigationEvents, &event, K_NO_WAIT);
}

bool getNavigationEvent(NavigationEvent &event) {
    return k_msgq_get(&navigationEvents, &event, K_NO_WAIT) == 0;
}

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

static void reportJoystickMovement() {
    static JoystickPositions lastReported = {};

    const JoystickPositions current = readJoysticks();
    if (!joysticksMoved(current, lastReported)) {
        return;
    }

    lastReported = current;
    const uint8_t latestExpanderInputs = expanderInputs;
    LOG_INF("Joy1 H: %d V: %d | Joy2 H: %d V: %d | Buttons: 0x%02X",
            current.joy1H, current.joy1V, current.joy2H, current.joy2V, latestExpanderInputs);
}

static JoystickDirection readJoystickDirection() {
    const int position = readJoystickAxis(JOY1_V);

    if (position < JOYSTICK_CENTER - JOYSTICK_DEADZONE) {
        return JOYSTICK_UP;
    }
    if (position > JOYSTICK_CENTER + JOYSTICK_DEADZONE) {
        return JOYSTICK_DOWN;
    }
    return JOYSTICK_CENTERED;
}

static void navigateWithJoystick() {
    static Debouncer direction = {JOYSTICK_CENTERED, JOYSTICK_CENTERED, 0};
    static int64_t nextRepeatTime = 0;

    const bool directionChanged = stableValueChanged(direction, readJoystickDirection());
    if (direction.stableValue == JOYSTICK_CENTERED) {
        return;
    }

    const int64_t now = k_uptime_get();
    if (!directionChanged && now < nextRepeatTime) {
        return;
    }

    nextRepeatTime = now + (directionChanged ? FIRST_REPEAT_DELAY_MS : REPEAT_DELAY_MS);
    sendNavigationEvent(direction.stableValue == JOYSTICK_UP ? NAVIGATE_UP : NAVIGATE_DOWN);
}

static void reportButtonChanges() {
    for (Button &button : buttons) {
        if (stableValueChanged(button.state, readButton(button.pin))) {
            LOG_INF("%s Button: %s", button.name,
                    button.state.stableValue == BUTTON_PRESSED ? "PRESSED" : "RELEASED");
        }
    }
}

static bool wasPressed(Button &button) {
    return stableValueChanged(button.state, readButton(button.pin)) &&
           button.state.stableValue == BUTTON_PRESSED;
}

static void navigateWithButtons() {
    if (wasPressed(buttons[OK_INDEX])) {
        sendNavigationEvent(NAVIGATE_SELECT);
    }
    if (wasPressed(buttons[BACK_INDEX])) {
        sendNavigationEvent(NAVIGATE_BACK);
    }
}

static void runDirectInputLoop(void *, void *, void *) {
    while (true) {
        if (DEBUG_LOOP) {
            reportJoystickMovement();
            reportButtonChanges();
        } else {
            navigateWithJoystick();
            navigateWithButtons();
        }
        k_msleep(INPUT_POLL_MS);
    }
}

static void runIoExpanderLoop(void *, void *, void *) {
    while (true) {
        expanderInputs = readButtonIoExpander();
        waitForButtonIoExpanderInterrupt();
    }
}

K_THREAD_DEFINE(directInputThread, INPUT_STACK_SIZE, runDirectInputLoop, nullptr, nullptr, nullptr,
                DIRECT_INPUT_PRIORITY, 0, SYS_FOREVER_MS);

K_THREAD_DEFINE(ioExpanderThread, INPUT_STACK_SIZE, runIoExpanderLoop, nullptr, nullptr, nullptr,
                IO_EXPANDER_PRIORITY, 0, SYS_FOREVER_MS);

void startInputThreads() {
    k_thread_start(directInputThread);
    k_thread_start(ioExpanderThread);
}
