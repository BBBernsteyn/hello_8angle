#include "unit_8angle.h"

void unit_8angle_read(uint8_t reg, uint8_t *buffer, uint8_t length){
    i2c_write_blocking(i2c_default, ANGLE8_I2C_ADDR, (uint8_t[]){reg}, 1, false);
    i2c_read_blocking(i2c_default, ANGLE8_I2C_ADDR, buffer, length, false);

    sleep_us(I2C_WIND_DOWN_US);
}

void unit_8angle_write(uint8_t reg, uint8_t *buffer, uint8_t length){
    i2c_write_blocking(i2c_default, ANGLE8_I2C_ADDR, (uint8_t[]){reg}, 1, true);
    i2c_write_blocking(i2c_default, ANGLE8_I2C_ADDR, buffer, length, false);

    sleep_us(I2C_WIND_DOWN_US);
}

int32_t unit_8angle_get_analog_input(uint8_t index){
    uint8_t buffer[2];
    unit_8angle_read(ANGLE8_ANALOG_INPUT_12B_REG + (index * 2), buffer, 2);

    return buffer[0] | (buffer[1] << 8);
}

bool unit_8angle_get_switch_enabled(void) {
    uint8_t buffer[1];
    unit_8angle_read(ANGLE8_DIGITAL_INPUT_REG, buffer, 1);

    return buffer[0];
}

// Color is defined as (uint8_t[3]){blue, green, red})
void unit_8angle_set_led_color(uint8_t index, uint8_t color[], uint8_t brightness) {
    uint8_t color_and_brightness[4] = {color[0], color[1], color[2], brightness};
    unit_8angle_write(ANGLE8_RGB_24B_REG + (index * 4), color, 4);
}

void unit_8angle_reset_led_color(uint8_t index) {
    unit_8angle_set_led_color(index, (uint8_t[]){0, 0, 0}, 0);
}