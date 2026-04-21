#include <stdio.h>
#include "pico/stdlib.h"
#include "inttypes.h"
#include "unit_8angle.h"
#include "hardware/watchdog.h"

// GPIO pin driving the N-channel MOSFET gate on the 8Angle GND rail.
// Set to the actual pin used, or remove power_ctrl_init call if not wired.
#define POWER_CTRL_PIN 15

// Consecutive I2C errors before triggering a power cycle.
#define I2C_ERR_THRESHOLD 5

static void init_8angle(void)
{
    unit_8angle_status_t status = unit_8angle_init(
        i2c_default,
        PICO_DEFAULT_I2C_SDA_PIN,
        PICO_DEFAULT_I2C_SCL_PIN,
        400 * 1000);

    if (status != UNIT_8ANGLE_OK)
    {
        printf("Failed to initialize 8angle: %d\n", status);
        if (unit_8angle_power_ctrl_enabled())
        {
            printf("Power cycling 8angle...\n");
            unit_8angle_power_cycle(UNIT_8ANGLE_POWER_CYCLE_OFF_MS);
            init_8angle();
        }
        else
        {
            watchdog_enable(1, 1);
            while (1);
        }
    }
    else
    {
        printf("8angle initialized: %d\n", status);
    }
}

int main()
{
    stdio_init_all();

#if !defined(i2c_default) || !defined(PICO_DEFAULT_I2C_SDA_PIN) || \
    !defined(PICO_DEFAULT_I2C_SCL_PIN)
#warning This requires a board with I2C pins
    puts("Default I2C pins were not defined");
    return 1;
#else
    sleep_ms(1000);
    printf("Starting up!\n");

    // MOSFET power control: powers 8Angle on init and enables runtime recovery.
    // Remove this call if MOSFET hardware is not wired.
    unit_8angle_power_ctrl_init(POWER_CTRL_PIN);

    init_8angle();

    uint8_t fw_version;
    if (unit_8angle_get_firmware_version(&fw_version) == UNIT_8ANGLE_OK)
    {
        printf("Hello, 8angle! Firmware version: %d\n", fw_version);
    }
    else
    {
        printf("Failed to communicate with 8angle!\n");
        watchdog_enable(1, 1);
        while(1);
    }

    uint8_t i2c_err_count = 0;

    while (true)
    {
        bool switch_enabled;
        unit_8angle_status_t status = unit_8angle_get_switch_enabled(&switch_enabled);

        if (status != UNIT_8ANGLE_OK)
        {
            printf("I2C error %d (count: %d)\n", status, i2c_err_count + 1);
            if (++i2c_err_count >= I2C_ERR_THRESHOLD)
            {
                printf("8angle stalled — power cycling...\n");
                if (unit_8angle_power_ctrl_enabled())
                {
                    unit_8angle_power_cycle(UNIT_8ANGLE_POWER_CYCLE_OFF_MS);
                    init_8angle();
                }
                else
                {
                    watchdog_enable(1, 1);
                    while (1);
                }
                i2c_err_count = 0;
            }
            sleep_ms(100);
            continue;
        }

        i2c_err_count = 0;

        Unit8angleLedParams led_params;
        unit_8angle_get_analog_input_8bits(0, &led_params.red);
        unit_8angle_get_analog_input_8bits(1, &led_params.blue);
        unit_8angle_get_analog_input_8bits(2, &led_params.green);
        unit_8angle_get_analog_input_8bits(3, &led_params.brightness);

        for (uint8_t i = 0; i < 4; i++)
        {
            uint8_t offset = switch_enabled ? 0 : 4;
            unit_8angle_set_led_color(offset + i, led_params);
        }

        unit_8angle_get_analog_input_8bits(4, &led_params.red);
        unit_8angle_get_analog_input_8bits(5, &led_params.blue);
        unit_8angle_get_analog_input_8bits(6, &led_params.green);
        unit_8angle_get_analog_input_8bits(7, &led_params.brightness);

        for (uint8_t i = 0; i < 4; i++)
        {
            uint8_t offset = switch_enabled ? 4 : 0;
            unit_8angle_set_led_color(offset + i, led_params);
        }

        sleep_ms(100);

        /*
        for (uint8_t i = 0; i < 8; i++)
        {
            uint16_t value_12bits;
            uint8_t value_8bits;
            unit_8angle_get_analog_input_12bits(i, &value_12bits);
            unit_8angle_get_analog_input_8bits(i, &value_8bits);

            printf("CH%" PRIu8 ": %" PRIu8 " %" PRId16 "\r\n", i + 1, value_8bits, value_12bits);
        }

        sleep_ms(1000);
        */
    }
#endif
}
