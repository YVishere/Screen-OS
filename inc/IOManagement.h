#ifndef __IO_MANAGEMENT_H__
#define __IO_MANAGEMENT_H__

#include <stdint.h>

#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/gpio.h>

#define ZEPHYR_USER_NODE DT_PATH(zephyr_user)

static const struct adc_dt_spec JOY1_H = ADC_DT_SPEC_GET_BY_NAME(ZEPHYR_USER_NODE, joy1_h);
static const struct adc_dt_spec JOY1_V = ADC_DT_SPEC_GET_BY_NAME(ZEPHYR_USER_NODE, joy1_v);
static const struct adc_dt_spec JOY2_H = ADC_DT_SPEC_GET_BY_NAME(ZEPHYR_USER_NODE, joy2_h);
static const struct adc_dt_spec JOY2_V = ADC_DT_SPEC_GET_BY_NAME(ZEPHYR_USER_NODE, joy2_v);

static const struct gpio_dt_spec JOY1_BUTTON = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, joy1_button_gpios);
static const struct gpio_dt_spec JOY2_BUTTON = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, joy2_button_gpios);
static const struct gpio_dt_spec SW_OK = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, sw_ok_gpios);
static const struct gpio_dt_spec SW_BACK = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, sw_back_gpios);
static const struct gpio_dt_spec SD_DETECT = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, sd_detect_gpios);

typedef enum {
    BUTTON_PRESSED,
    BUTTON_RELEASED
} ButtonState;

extern volatile bool buttonIoExpanderIntFlag;

void initIO();
uint8_t readButtonIoExpander();
ButtonState readButton(const struct gpio_dt_spec &button);
bool isSdCardDetected();
int readJoystickAxis(const struct adc_dt_spec &axis);

#endif
