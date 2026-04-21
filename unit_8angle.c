#include "unit_8angle.h"
#include "pico/stdlib.h"

// Module state
static i2c_inst_t *unit_8angle_i2c = NULL;
static uint8_t unit_8angle_addr = UNIT_8ANGLE_I2C_ADDR;
static bool unit_8angle_initialized = false;

// Power control state (UNIT_PIN_INVALID = not configured)
#define UNIT_PIN_INVALID 0xFF
static uint unit_8angle_power_pin = UNIT_PIN_INVALID;

void unit_8angle_power_ctrl_init(uint gpio_pin)
{
    unit_8angle_power_pin = gpio_pin;
    gpio_init(gpio_pin);
    gpio_set_dir(gpio_pin, GPIO_OUT);
    gpio_put(gpio_pin, 1); // MOSFET on, 8Angle powered
}

bool unit_8angle_power_ctrl_enabled(void)
{
    return unit_8angle_power_pin != UNIT_PIN_INVALID;
}

void unit_8angle_power_cycle(uint off_ms)
{
    if (!unit_8angle_power_ctrl_enabled()) return;
    unit_8angle_initialized = false;
    gpio_put(unit_8angle_power_pin, 0); // cut power
    sleep_ms(off_ms);
    gpio_put(unit_8angle_power_pin, 1); // restore power
    sleep_ms(UNIT_8ANGLE_POWER_CYCLE_BOOT_MS);
}

// Initialization
unit_8angle_status_t unit_8angle_init(i2c_inst_t *i2c, uint sda_pin, uint scl_pin, uint baudrate)
{
    unit_8angle_i2c = i2c;
    i2c_init(i2c, baudrate);
    gpio_set_function(sda_pin, GPIO_FUNC_I2C);
    gpio_set_function(scl_pin, GPIO_FUNC_I2C);
    // 8Angle brings its own I2C pullups:
    // gpio_pull_up(sda_pin);
    // gpio_pull_up(scl_pin);

    unit_8angle_initialized = true;

    // Reset all LEDs on init
    return UNIT_8ANGLE_OK;//unit_8angle_reset_all_leds();
}

bool unit_8angle_is_initialized(void)
{
    return unit_8angle_initialized;
}

// Low-level I2C operations
unit_8angle_status_t unit_8angle_read(uint8_t reg, uint8_t *buffer, uint8_t length)
{
    if (!unit_8angle_initialized) {
        return UNIT_8ANGLE_NOT_INITIALIZED;
    }

    absolute_time_t timeout = make_timeout_time_us(UNIT_8ANGLE_I2C_TIMEOUT_US);

    uint8_t reg_buf = reg;
    int ret = i2c_write_blocking_until(unit_8angle_i2c, unit_8angle_addr, &reg_buf, 1, false, timeout);
    if (ret == PICO_ERROR_TIMEOUT) {
        return UNIT_8ANGLE_I2C_TIMEOUT;
    }
    if (ret < 0) {
        return UNIT_8ANGLE_I2C_ERROR;
    }

    timeout = make_timeout_time_us(UNIT_8ANGLE_I2C_TIMEOUT_US);
    ret = i2c_read_blocking_until(unit_8angle_i2c, unit_8angle_addr, buffer, length, false, timeout);
    if (ret == PICO_ERROR_TIMEOUT) {
        return UNIT_8ANGLE_I2C_TIMEOUT;
    }
    if (ret < 0) {
        return UNIT_8ANGLE_I2C_ERROR;
    }

    return UNIT_8ANGLE_OK;
}

unit_8angle_status_t unit_8angle_write(uint8_t reg, const uint8_t *buffer, uint8_t length)
{
    if (!unit_8angle_initialized) {
        return UNIT_8ANGLE_NOT_INITIALIZED;
    }

    absolute_time_t timeout = make_timeout_time_us(UNIT_8ANGLE_I2C_TIMEOUT_US);

    uint8_t reg_buf = reg;
    int ret = i2c_write_blocking_until(unit_8angle_i2c, unit_8angle_addr, &reg_buf, 1, true, timeout);
    if (ret == PICO_ERROR_TIMEOUT) {
        return UNIT_8ANGLE_I2C_TIMEOUT;
    }
    if (ret < 0) {
        return UNIT_8ANGLE_I2C_ERROR;
    }

    timeout = make_timeout_time_us(UNIT_8ANGLE_I2C_TIMEOUT_US);
    ret = i2c_write_blocking_until(unit_8angle_i2c, unit_8angle_addr, buffer, length, false, timeout);
    if (ret == PICO_ERROR_TIMEOUT) {
        return UNIT_8ANGLE_I2C_TIMEOUT;
    }
    if (ret < 0) {
        return UNIT_8ANGLE_I2C_ERROR;
    }

    return UNIT_8ANGLE_OK;
}

// Internal: raw analog read functions
static unit_8angle_status_t get_analog_input_12bits_raw(uint8_t index, uint16_t *value)
{
    uint8_t buffer[2];
    unit_8angle_status_t status = unit_8angle_read(UNIT_8ANGLE_ANALOG_INPUT_12B_REG + (index * 2), buffer, 2);
    if (status != UNIT_8ANGLE_OK) {
        return status;
    }
    *value = buffer[0] | (buffer[1] << 8);
    return UNIT_8ANGLE_OK;
}

static unit_8angle_status_t get_analog_input_8bits_raw(uint8_t index, uint8_t *value)
{
    return unit_8angle_read(UNIT_8ANGLE_ANALOG_INPUT_8B_REG + index, value, 1);
}

// Public analog input functions with normalization
unit_8angle_status_t unit_8angle_get_analog_input_12bits(uint8_t index, uint16_t *value)
{
    if (index >= UNIT_8ANGLE_TOTAL_ADC) {
        return UNIT_8ANGLE_INVALID_INDEX;
    }

    uint16_t raw_value;
    unit_8angle_status_t status = get_analog_input_12bits_raw(index, &raw_value);
    if (status != UNIT_8ANGLE_OK) {
        return status;
    }

    uint16_t normalized = raw_value * ((float)MAX_DOC_VALUE_12BIT / MAX_POT_VALUE_12BIT);
    if (normalized > MAX_DOC_VALUE_12BIT) {
        normalized = MAX_DOC_VALUE_12BIT;
    }

    *value = MAX_DOC_VALUE_12BIT - normalized;
    return UNIT_8ANGLE_OK;
}

unit_8angle_status_t unit_8angle_get_analog_input_8bits(uint8_t index, uint8_t *value)
{
    if (index >= UNIT_8ANGLE_TOTAL_ADC) {
        return UNIT_8ANGLE_INVALID_INDEX;
    }

    uint8_t raw_value;
    unit_8angle_status_t status = get_analog_input_8bits_raw(index, &raw_value);
    if (status != UNIT_8ANGLE_OK) {
        return status;
    }

    uint8_t normalized = raw_value * ((float)MAX_DOC_VALUE_8BIT / MAX_POT_VALUE_8BIT);
    if (normalized > MAX_DOC_VALUE_8BIT) {
        normalized = MAX_DOC_VALUE_8BIT;
    }

    *value = MAX_DOC_VALUE_8BIT - normalized;
    return UNIT_8ANGLE_OK;
}

// Bulk read functions
unit_8angle_status_t unit_8angle_get_all_analog_inputs_12bits(uint16_t values[UNIT_8ANGLE_TOTAL_ADC])
{
    if (!unit_8angle_initialized) {
        return UNIT_8ANGLE_NOT_INITIALIZED;
    }

    // Read all 16 bytes at once (8 x 2 bytes)
    uint8_t buffer[16];
    unit_8angle_status_t status = unit_8angle_read(UNIT_8ANGLE_ANALOG_INPUT_12B_REG, buffer, 16);
    if (status != UNIT_8ANGLE_OK) {
        return status;
    }

    for (uint8_t i = 0; i < UNIT_8ANGLE_TOTAL_ADC; i++) {
        uint16_t raw_value = buffer[i * 2] | (buffer[i * 2 + 1] << 8);
        uint16_t normalized = raw_value * ((float)MAX_DOC_VALUE_12BIT / MAX_POT_VALUE_12BIT);
        if (normalized > MAX_DOC_VALUE_12BIT) {
            normalized = MAX_DOC_VALUE_12BIT;
        }
        values[i] = MAX_DOC_VALUE_12BIT - normalized;
    }

    return UNIT_8ANGLE_OK;
}

unit_8angle_status_t unit_8angle_get_all_analog_inputs_8bits(uint8_t values[UNIT_8ANGLE_TOTAL_ADC])
{
    if (!unit_8angle_initialized) {
        return UNIT_8ANGLE_NOT_INITIALIZED;
    }

    // Read all 8 bytes at once
    uint8_t buffer[8];
    unit_8angle_status_t status = unit_8angle_read(UNIT_8ANGLE_ANALOG_INPUT_8B_REG, buffer, 8);
    if (status != UNIT_8ANGLE_OK) {
        return status;
    }

    for (uint8_t i = 0; i < UNIT_8ANGLE_TOTAL_ADC; i++) {
        uint8_t normalized = buffer[i] * ((float)MAX_DOC_VALUE_8BIT / MAX_POT_VALUE_8BIT);
        if (normalized > MAX_DOC_VALUE_8BIT) {
            normalized = MAX_DOC_VALUE_8BIT;
        }
        values[i] = MAX_DOC_VALUE_8BIT - normalized;
    }

    return UNIT_8ANGLE_OK;
}

// Switch reading
unit_8angle_status_t unit_8angle_get_switch_enabled(bool *enabled)
{
    if (!unit_8angle_initialized) {
        return UNIT_8ANGLE_NOT_INITIALIZED;
    }

    uint8_t buffer;
    unit_8angle_status_t status = unit_8angle_read(UNIT_8ANGLE_DIGITAL_INPUT_REG, &buffer, 1);
    if (status != UNIT_8ANGLE_OK) {
        return status;
    }

    *enabled = buffer != 0;
    return UNIT_8ANGLE_OK;
}

// LED control
unit_8angle_status_t unit_8angle_set_led_color(uint8_t index, Unit8angleLedParams led_params)
{
    if (index >= UNIT_8ANGLE_TOTAL_LED) {
        return UNIT_8ANGLE_INVALID_INDEX;
    }

    uint8_t data[4] = {led_params.red, led_params.green, led_params.blue, led_params.brightness};
    return unit_8angle_write(UNIT_8ANGLE_RGB_24B_REG + (index * 4), data, 4);
}

unit_8angle_status_t unit_8angle_reset_led_color(uint8_t index)
{
    return unit_8angle_set_led_color(index, UNIT_8ANGLE_LED_OFF);
}

unit_8angle_status_t unit_8angle_set_all_leds(Unit8angleLedParams led_params)
{
    for (uint8_t i = 0; i < UNIT_8ANGLE_TOTAL_LED; i++) {
        unit_8angle_status_t status = unit_8angle_set_led_color(i, led_params);
        if (status != UNIT_8ANGLE_OK) {
            return status;
        }
    }
    return UNIT_8ANGLE_OK;
}

unit_8angle_status_t unit_8angle_reset_all_leds(void)
{
    return unit_8angle_set_all_leds(UNIT_8ANGLE_LED_OFF);
}

// Device information
unit_8angle_status_t unit_8angle_get_firmware_version(uint8_t *version)
{
    if (!unit_8angle_initialized) {
        return UNIT_8ANGLE_NOT_INITIALIZED;
    }

    return unit_8angle_read(UNIT_8ANGLE_FW_VERSION_REG, version, 1);
}

// I2C address management
unit_8angle_status_t unit_8angle_change_i2c_address(uint8_t new_addr)
{
    if (!unit_8angle_initialized) {
        return UNIT_8ANGLE_NOT_INITIALIZED;
    }

    // Valid I2C addresses are 0x08-0x77
    if (new_addr < 0x08 || new_addr > 0x77) {
        return UNIT_8ANGLE_INVALID_INDEX;
    }

    return unit_8angle_write(UNIT_8ANGLE_ADDRESS_REG, &new_addr, 1);
}

void unit_8angle_set_device_address(uint8_t addr)
{
    unit_8angle_addr = addr;
}

uint8_t unit_8angle_get_device_address(void)
{
    return unit_8angle_addr;
}
