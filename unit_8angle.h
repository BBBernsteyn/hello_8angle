#pragma once

#include "hardware/i2c.h"
#include <stdbool.h>

// Default I2C address
#define UNIT_8ANGLE_I2C_ADDR 0x43

// Register addresses
#define UNIT_8ANGLE_ANALOG_INPUT_12B_REG 0x00
#define UNIT_8ANGLE_ANALOG_INPUT_8B_REG 0x10
#define UNIT_8ANGLE_DIGITAL_INPUT_REG 0x20
#define UNIT_8ANGLE_RGB_24B_REG 0x30
#define UNIT_8ANGLE_FW_VERSION_REG 0xFE
#define UNIT_8ANGLE_ADDRESS_REG 0xFF

// Hardware limits
#define UNIT_8ANGLE_TOTAL_LED 9
#define UNIT_8ANGLE_TOTAL_ADC 8

// Potentiometer value limits
#define MAX_POT_VALUE_12BIT 4088
#define MAX_DOC_VALUE_12BIT 4095
#define MAX_POT_VALUE_8BIT 254
#define MAX_DOC_VALUE_8BIT 255

// I2C timeout in microseconds
#define UNIT_8ANGLE_I2C_TIMEOUT_US 10000

// Default power-off duration for power cycle recovery (ms)
#define UNIT_8ANGLE_POWER_CYCLE_OFF_MS 200
// Startup delay after power restored before I2C is ready (ms)
#define UNIT_8ANGLE_POWER_CYCLE_BOOT_MS 500

// Status codes
typedef enum {
    UNIT_8ANGLE_OK = 0,
    UNIT_8ANGLE_I2C_ERROR,
    UNIT_8ANGLE_I2C_TIMEOUT,
    UNIT_8ANGLE_INVALID_INDEX,
    UNIT_8ANGLE_NOT_INITIALIZED
} unit_8angle_status_t;

// LED parameters struct
typedef struct Unit8angleLedParams {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint8_t brightness;
} Unit8angleLedParams;

// LED helper macros
#define UNIT_8ANGLE_LED(r, g, b, br) ((Unit8angleLedParams){.red = (r), .green = (g), .blue = (b), .brightness = (br)})
#define UNIT_8ANGLE_LED_OFF UNIT_8ANGLE_LED(0, 0, 0, 0)
#define UNIT_8ANGLE_LED_RED(br) UNIT_8ANGLE_LED(255, 0, 0, (br))
#define UNIT_8ANGLE_LED_GREEN(br) UNIT_8ANGLE_LED(0, 255, 0, (br))
#define UNIT_8ANGLE_LED_BLUE(br) UNIT_8ANGLE_LED(0, 0, 255, (br))
#define UNIT_8ANGLE_LED_WHITE(br) UNIT_8ANGLE_LED(255, 255, 255, (br))

// Power control (optional) — requires N-channel MOSFET on 8Angle GND rail
// Call unit_8angle_power_ctrl_init once before unit_8angle_init.
// GPIO HIGH = MOSFET on = 8Angle powered; GPIO LOW = power cut.
void unit_8angle_power_ctrl_init(uint gpio_pin);
bool unit_8angle_power_ctrl_enabled(void);
void unit_8angle_power_cycle(uint off_ms);

// Initialization - must be called before using other functions
unit_8angle_status_t unit_8angle_init(i2c_inst_t *i2c, uint sda_pin, uint scl_pin, uint baudrate);

// Check if library is initialized
bool unit_8angle_is_initialized(void);

// Low-level I2C operations (with const correctness)
unit_8angle_status_t unit_8angle_read(uint8_t reg, uint8_t *buffer, uint8_t length);
unit_8angle_status_t unit_8angle_write(uint8_t reg, const uint8_t *buffer, uint8_t length);

// Analog input reading
// Note: Maximum value occurs at the leftmost physical position of the potentiometer,
// value reaches 0 at the end of its travel.
// The normalized functions correct for hardware quirks where pots don't reach full range.

// Normalized 12-bit value (0-4095), corrected and direction-inverted
unit_8angle_status_t unit_8angle_get_analog_input_12bits(uint8_t index, uint16_t *value);

// Normalized 8-bit value (0-255), corrected and direction-inverted
unit_8angle_status_t unit_8angle_get_analog_input_8bits(uint8_t index, uint8_t *value);

// Bulk read all 8 potentiometers at once
unit_8angle_status_t unit_8angle_get_all_analog_inputs_12bits(uint16_t values[UNIT_8ANGLE_TOTAL_ADC]);
unit_8angle_status_t unit_8angle_get_all_analog_inputs_8bits(uint8_t values[UNIT_8ANGLE_TOTAL_ADC]);

// Switch reading
unit_8angle_status_t unit_8angle_get_switch_enabled(bool *enabled);

// LED control
// LED indices: 0-7 correspond to each potentiometer, 8 is the center LED
unit_8angle_status_t unit_8angle_set_led_color(uint8_t index, Unit8angleLedParams led_params);
unit_8angle_status_t unit_8angle_reset_led_color(uint8_t index);
unit_8angle_status_t unit_8angle_set_all_leds(Unit8angleLedParams led_params);
unit_8angle_status_t unit_8angle_reset_all_leds(void);

// Device information
unit_8angle_status_t unit_8angle_get_firmware_version(uint8_t *version);

// I2C address management
// Note: After changing address, you must call unit_8angle_init again or
// use unit_8angle_set_device_address to update the library's target address
unit_8angle_status_t unit_8angle_change_i2c_address(uint8_t new_addr);
void unit_8angle_set_device_address(uint8_t addr);
uint8_t unit_8angle_get_device_address(void);
