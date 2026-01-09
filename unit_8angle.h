#pragma once

#include "hardware/i2c.h"

#define ANGLE8_I2C_ADDR             0x43
#define ANGLE8_ANALOG_INPUT_12B_REG 0x00
#define ANGLE8_ANALOG_INPUT_8B_REG  0x10
#define ANGLE8_DIGITAL_INPUT_REG    0x20
#define ANGLE8_RGB_24B_REG          0x30

#define ANGLE8_FW_VERSION_REG 0xFE
#define ANGLE8_ADDRESS_REG    0xFF

#define ANGLE8_TOTAL_LED 9
#define ANGLE8_TOTAL_ADC 8

#define I2C_WIND_DOWN_US 500

void unit_8angle_read(uint8_t reg, uint8_t *buffer, uint8_t length);
void unit_8angle_write(uint8_t reg, uint8_t *buffer, uint8_t length);
int32_t unit_8angle_get_analog_input(uint8_t index);
bool unit_8angle_get_switch_enabled(void);
void unit_8angle_set_led_color(uint8_t index, uint8_t color[], uint8_t brightness);
void unit_8angle_reset_led_color(uint8_t index);