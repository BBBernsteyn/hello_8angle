#pragma once

#include "hardware/i2c.h"

#define ANGLE8_I2C_ADDR 0x43
#define ANGLE8_ANALOG_INPUT_12B_REG 0x00
#define ANGLE8_ANALOG_INPUT_8B_REG 0x10
#define ANGLE8_DIGITAL_INPUT_REG 0x20
#define ANGLE8_RGB_24B_REG 0x30

#define ANGLE8_FW_VERSION_REG 0xFE
#define ANGLE8_ADDRESS_REG 0xFF

#define ANGLE8_TOTAL_LED 9
#define ANGLE8_TOTAL_ADC 8

#define MAX_POT_VALUE_12BIT 4088
#define MAX_DOC_VALUE_12BIT 4095
#define MAX_POT_VALUE_8BIT 254
#define MAX_DOC_VALUE_8BIT 255

void unit_8angle_read(uint8_t reg, uint8_t *buffer, uint8_t length);
void unit_8angle_write(uint8_t reg, uint8_t *buffer, uint8_t length);
// Note that the maximum value occurs at the leftmost physical position of the potentiometer,
// while the value reaches 0 at the end of its travel.

// Despite being documented to return 12-bit values in the range 0–4095,
// my 8Angle’s potentiometers consistently top out between 4088 and 4091.
// This is reflected in MAX_POT_VALUE_12BIT.
uint16_t _unit_8angle_get_analog_input_12bits(uint8_t index);

// Despite being documented to return 8-bit values in the range 0–255,
// all of my 8Angle’s potentiometers consistently top out at 254.
// This is reflected in MAX_POT_VALUE_8BIT.
uint8_t _unit_8angle_get_analog_input_8bits(uint8_t index);

// Fixing aforementioned shortcomings:
uint16_t unit_8angle_get_analog_input_12bits(uint8_t index);
uint8_t unit_8angle_get_analog_input_8bits(uint8_t index);

bool unit_8angle_get_switch_enabled(void);
void unit_8angle_reset_led_color(uint8_t index);
typedef struct Unit8angleLedParams
     {
         uint8_t red;
         uint8_t green;
         uint8_t blue;
         uint8_t brightness;
     } Unit8angleLedParams;

void unit_8angle_set_led_color(uint8_t index, Unit8angleLedParams led_params);