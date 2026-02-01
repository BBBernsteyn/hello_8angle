#include <stdio.h>
#include "pico/stdlib.h"
#include "inttypes.h"
#include "unit_8angle.h"

void unit_8angle_init(void)
{
#if !defined(i2c_default) || !defined(PICO_DEFAULT_I2C_SDA_PIN) || \
    !defined(PICO_DEFAULT_I2C_SCL_PIN)
#warning This requires a board with I2C pins
    puts("Default I2C pins were not defined");
#else
    i2c_init(i2c_default, 200 * 1000);
    gpio_set_function(PICO_DEFAULT_I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(PICO_DEFAULT_I2C_SCL_PIN, GPIO_FUNC_I2C);

    for (uint8_t i = 0; i < 8; i++)
    {
        unit_8angle_reset_led_color(i);
    }
#endif
}

int main()
{
    stdio_init_all();
    unit_8angle_init();

    printf("Hello, 8angle!\n");

    while (true)
    {
        bool switch_enabled = unit_8angle_get_switch_enabled();

        Unit8angleLedParams led_params;
        led_params.red = unit_8angle_get_analog_input_8bits(0);
        led_params.blue = unit_8angle_get_analog_input_8bits(1);
        led_params.green = unit_8angle_get_analog_input_8bits(2);
        led_params.brightness = unit_8angle_get_analog_input_8bits(3);

        for (uint8_t i = 0; i < 4; i++)
        {
            uint8_t offset = switch_enabled ? 0 : 4;
            unit_8angle_set_led_color(offset + i, led_params);
        }

        led_params.red = unit_8angle_get_analog_input_8bits(4);
        led_params.blue = unit_8angle_get_analog_input_8bits(5);
        led_params.green = unit_8angle_get_analog_input_8bits(6);
        led_params.brightness = unit_8angle_get_analog_input_8bits(7);

        for (uint8_t i = 0; i < 4; i++)
        {
            uint8_t offset = switch_enabled ? 4 : 0;
            unit_8angle_set_led_color(offset + i, led_params);
        }
    }

    while (true)
    {
        for (uint8_t i = 0; i < 8; i++)
        {
            uint16_t raw_value_12bits = _unit_8angle_get_analog_input_12bits(i);
            uint16_t normalized_value_12bits = unit_8angle_get_analog_input_12bits(i);
            uint16_t raw_value_8bits = _unit_8angle_get_analog_input_8bits(i);
            uint16_t normalized_value_8bits = unit_8angle_get_analog_input_8bits(i);

            printf("CH%" PRIu8 ": %" PRIu8 " %" PRId16 " -> %" PRIu8 " %" PRId16 "\r\n", i + 1, raw_value_8bits, raw_value_12bits, normalized_value_8bits, normalized_value_12bits);
        }

        sleep_ms(1000);
    }
}
