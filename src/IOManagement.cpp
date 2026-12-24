#include "IOManagement.h"

#include <zephyr/drivers/i2c.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(IOManagement, LOG_LEVEL_INF);

#define BUTTON_IO_ADDR 0x27

#define IODIR_REG   0x00
#define GPINTEN_REG 0x02
#define INTCON_REG  0x04
#define GPPU_REG    0x06
#define INTCAP_REG  0x08
#define GPIO_REG    0x09

#define ALL_PINS                        0xFF
#define ALL_BUTTONS_RELEASED            0xFF
#define COMPARE_WITH_PREVIOUS_PIN_VALUE 0x00

#define LAST_I2C_ADDRESS 0x7F

static const struct device *const i2cBus = DEVICE_DT_GET(DT_NODELABEL(i2c0));
static const struct gpio_dt_spec expanderInterrupt = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, expander_int_gpios);
static struct gpio_callback expanderInterruptCallback;

K_SEM_DEFINE(expanderInterruptSignal, 0, 1);

static void buttonIoExpanderISR(const struct device *port, struct gpio_callback *callback, uint32_t pins) {
    k_sem_give(&expanderInterruptSignal);
}

static void scanI2cBus() {
    LOG_INF("Scanning I2C bus...");

    int devicesFound = 0;
    for (uint16_t address = 0; address <= LAST_I2C_ADDRESS; address++) {
        if (i2c_write(i2cBus, nullptr, 0, address) == 0) {
            LOG_INF("I2C device found at address 0x%02X", address);
            devicesFound++;
        }
    }

    LOG_INF("Scan complete. Total devices found: %d", devicesFound);
}

static void initJoysticks() {
    adc_channel_setup_dt(&JOY1_H);
    adc_channel_setup_dt(&JOY1_V);
    adc_channel_setup_dt(&JOY2_H);
    adc_channel_setup_dt(&JOY2_V);
}

static void initButtons() {
    gpio_pin_configure_dt(&JOY1_BUTTON, GPIO_INPUT);
    gpio_pin_configure_dt(&JOY2_BUTTON, GPIO_INPUT);
    gpio_pin_configure_dt(&SW_OK, GPIO_INPUT);
    gpio_pin_configure_dt(&SW_BACK, GPIO_INPUT);
}

static void enableButtonIoExpanderInterrupt() {
    gpio_pin_configure_dt(&expanderInterrupt, GPIO_INPUT);
    gpio_init_callback(&expanderInterruptCallback, buttonIoExpanderISR, BIT(expanderInterrupt.pin));
    gpio_add_callback(expanderInterrupt.port, &expanderInterruptCallback);
    gpio_pin_interrupt_configure_dt(&expanderInterrupt, GPIO_INT_EDGE_TO_ACTIVE);
}

static void writeExpanderRegister(uint8_t reg, uint8_t value) {
    if (i2c_reg_write_byte(i2cBus, BUTTON_IO_ADDR, reg, value) != 0) {
        LOG_ERR("Failed to write IO expander register 0x%02X", reg);
    }
}

static uint8_t readExpanderRegister(uint8_t reg) {
    uint8_t value;
    if (i2c_reg_read_byte(i2cBus, BUTTON_IO_ADDR, reg, &value) != 0) {
        LOG_ERR("Failed to read IO expander register 0x%02X", reg);
        return ALL_BUTTONS_RELEASED;
    }
    return value;
}

static void configureButtonIoExpander() {
    writeExpanderRegister(IODIR_REG, ALL_PINS);
    writeExpanderRegister(GPPU_REG, ALL_PINS);
    writeExpanderRegister(GPINTEN_REG, ALL_PINS);
    writeExpanderRegister(INTCON_REG, COMPARE_WITH_PREVIOUS_PIN_VALUE);
}

void initIO() {
    scanI2cBus();
    initJoysticks();
    initButtons();
    gpio_pin_configure_dt(&SD_DETECT, GPIO_INPUT);
    enableButtonIoExpanderInterrupt();
    configureButtonIoExpander();
}

uint8_t readButtonIoExpander() {
    const uint8_t inputsAtInterrupt = readExpanderRegister(INTCAP_REG);
    const uint8_t currentInputs = readExpanderRegister(GPIO_REG);
    LOG_INF("Expander inputs: 0x%02X at interrupt, 0x%02X now", inputsAtInterrupt, currentInputs);

    return currentInputs;
}

void waitForButtonIoExpanderInterrupt() {
    k_sem_take(&expanderInterruptSignal, K_FOREVER);
}

ButtonState readButton(const struct gpio_dt_spec &button) {
    return gpio_pin_get_dt(&button) ? BUTTON_PRESSED : BUTTON_RELEASED;
}

bool isSdCardDetected() {
    return gpio_pin_get_dt(&SD_DETECT);
}

int readJoystickAxis(const struct adc_dt_spec &axis) {
    uint16_t reading = 0;
    struct adc_sequence sequence = {};
    sequence.buffer = &reading;
    sequence.buffer_size = sizeof(reading);

    adc_sequence_init_dt(&axis, &sequence);
    adc_read_dt(&axis, &sequence);
    return reading;
}
