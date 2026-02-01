#include "unit_8angle.h"

void unit_8angle_read(uint8_t reg, uint8_t *buffer, uint8_t length)
{
    i2c_write_blocking(i2c_default, ANGLE8_I2C_ADDR, (uint8_t[]){reg}, 1, false);
    i2c_read_blocking(i2c_default, ANGLE8_I2C_ADDR, buffer, length, false);
}

void unit_8angle_write(uint8_t reg, uint8_t *buffer, uint8_t length)
{
    i2c_write_blocking(i2c_default, ANGLE8_I2C_ADDR, (uint8_t[]){reg}, 1, true);
    i2c_write_blocking(i2c_default, ANGLE8_I2C_ADDR, buffer, length, false);
}

// Note that the maximum value occurs at the leftmost physical position of the potentiometer,
// while the value reaches 0 at the end of its travel.

// Despite being documented to return 12-bit values in the range 0–4095,
// my 8Angle’s potentiometers consistently top out between 4088 and 4091.
// This is reflected in MAX_POT_VALUE_12BIT.
uint16_t _unit_8angle_get_analog_input_12bits(uint8_t index)
{
    uint8_t buffer[2];
    unit_8angle_read(ANGLE8_ANALOG_INPUT_12B_REG + (index * 2), buffer, 2);

    return buffer[0] | (buffer[1] << 8);
}

// Despite being documented to return 8-bit values in the range 0–255,
// all of my 8Angle’s potentiometers consistently top out at 254.
// This is reflected in MAX_POT_VALUE_8BIT.
uint8_t _unit_8angle_get_analog_input_8bits(uint8_t index)
{
    uint8_t buffer;
    unit_8angle_read(ANGLE8_ANALOG_INPUT_8B_REG + index, &buffer, 1);

    return buffer;
}

// Fixing aforementioned shortcomings:
uint16_t unit_8angle_get_analog_input_12bits(uint8_t index)
{
    uint16_t raw_value_12bits = _unit_8angle_get_analog_input_12bits(index);
    uint16_t normalized_value_12bits = raw_value_12bits * ((float) MAX_DOC_VALUE_12BIT / MAX_POT_VALUE_12BIT);

    if(normalized_value_12bits > MAX_DOC_VALUE_12BIT){
        normalized_value_12bits = MAX_DOC_VALUE_12BIT;
    }

    return MAX_DOC_VALUE_12BIT - normalized_value_12bits;

}

uint8_t unit_8angle_get_analog_input_8bits(uint8_t index)
{
    uint8_t raw_value_8bits = _unit_8angle_get_analog_input_8bits(index);
    uint8_t normalized_value_8bits = raw_value_8bits * ((float) MAX_DOC_VALUE_8BIT / MAX_POT_VALUE_8BIT);
    if(normalized_value_8bits > MAX_DOC_VALUE_8BIT){
        normalized_value_8bits = MAX_DOC_VALUE_8BIT;
    }

    return MAX_DOC_VALUE_8BIT - normalized_value_8bits;
}

bool unit_8angle_get_switch_enabled(void)
{
    uint8_t buffer[1];
    unit_8angle_read(ANGLE8_DIGITAL_INPUT_REG, buffer, 1);

    return buffer[0];
}

void unit_8angle_set_led_color(uint8_t index, Unit8angleLedParams led_params)
{
    unit_8angle_write(ANGLE8_RGB_24B_REG + (index * 4), (uint8_t[4]){led_params.red, led_params.green, led_params.blue, led_params.brightness}, 4);
}

void unit_8angle_reset_led_color(uint8_t index)
{
    Unit8angleLedParams led_params;
    led_params.green = 0;
    led_params.blue = 0;
    led_params.red = 0;
    led_params.brightness = 0;

    unit_8angle_set_led_color(index, led_params);
}