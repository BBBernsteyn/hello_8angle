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
    i2c_init(i2c_default, 400 * 1000);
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

    for (uint8_t i = 0; i < 8; i++)
    {
        unit_8angle_set_led_color(i, (uint8_t[3]){100, 100, 100}, 100);
    }

    while (true)
    {


        for (uint8_t i = 0; i < 8; i++)
        {
            int32_t value = unit_8angle_get_analog_input(i);
            printf("CH%" PRIu8 ": %" PRId32 "\r\n", i + 1, value);
        }

        bool switch_enabled = unit_8angle_get_switch_enabled();
        printf("Switch is %s\r\n", switch_enabled ? "enabled" : "disabled");

        sleep_ms(1000);
    }
}
