# Unit 8Angle Library for Raspberry Pi Pico

A C library for interfacing the [M5Stack Unit 8Angle](https://docs.m5stack.com/en/unit/8Angle) with the Raspberry Pi Pico using the Pico SDK.

## About the M5Stack Unit 8Angle

The Unit 8Angle is an input module featuring 8 adjustable potentiometers, a toggle switch, and 9 individually addressable RGB LEDs (SK6812). It communicates via I2C (default address: `0x43`) and is useful for applications requiring multiple analog inputs with visual feedback.

## Features

- **Analog Input Reading**: Read potentiometer values in 8-bit (0-255) or 12-bit (0-4095) resolution
- **Normalized Values**: Corrects hardware quirks where potentiometers don't reach documented maximum values
- **Bulk Operations**: Read all potentiometers or set all LEDs efficiently
- **Switch State**: Read the digital toggle switch state
- **RGB LED Control**: Set individual LED colors with brightness control
- **Device Management**: Read firmware version and change I2C address
- **Error Handling**: All functions return status codes

## Hardware Observations

The library includes corrections for observed hardware behavior:

- 12-bit readings top out at ~4088-4091 instead of 4095
- 8-bit readings top out at 254 instead of 255
- Potentiometer maximum value is at the leftmost physical position

The `unit_8angle_get_analog_input_*` functions normalize and reverse these values to the full documented range.

## API Reference

### Status Codes

All functions return a status code:

```c
typedef enum {
    UNIT_8ANGLE_OK = 0,
    UNIT_8ANGLE_I2C_ERROR,
    UNIT_8ANGLE_I2C_TIMEOUT,
    UNIT_8ANGLE_INVALID_INDEX,
    UNIT_8ANGLE_NOT_INITIALIZED
} unit_8angle_status_t;
```

### Initialization

```c
unit_8angle_status_t unit_8angle_init(i2c_inst_t *i2c, uint sda_pin, uint scl_pin, uint baudrate);
bool unit_8angle_is_initialized(void);
```

### Reading Potentiometers

```c
// Single read (normalized values)
unit_8angle_status_t unit_8angle_get_analog_input_12bits(uint8_t index, uint16_t *value);
unit_8angle_status_t unit_8angle_get_analog_input_8bits(uint8_t index, uint8_t *value);

// Bulk read all 8 potentiometers
unit_8angle_status_t unit_8angle_get_all_analog_inputs_12bits(uint16_t values[8]);
unit_8angle_status_t unit_8angle_get_all_analog_inputs_8bits(uint8_t values[8]);
```

### Reading the Switch

```c
unit_8angle_status_t unit_8angle_get_switch_enabled(bool *enabled);
```

### Controlling LEDs

```c
typedef struct Unit8angleLedParams {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint8_t brightness;
} Unit8angleLedParams;

unit_8angle_status_t unit_8angle_set_led_color(uint8_t index, Unit8angleLedParams led_params);
unit_8angle_status_t unit_8angle_reset_led_color(uint8_t index);
unit_8angle_status_t unit_8angle_set_all_leds(Unit8angleLedParams led_params);
unit_8angle_status_t unit_8angle_reset_all_leds(void);
```

**LED indices**: 0-7 correspond to each potentiometer, 8 is the center LED.

#### LED Helper Macros

```c
UNIT_8ANGLE_LED(red, green, blue, brightness)
UNIT_8ANGLE_LED_OFF
UNIT_8ANGLE_LED_RED(brightness)
UNIT_8ANGLE_LED_GREEN(brightness)
UNIT_8ANGLE_LED_BLUE(brightness)
UNIT_8ANGLE_LED_WHITE(brightness)
```

### Device Information

```c
unit_8angle_status_t unit_8angle_get_firmware_version(uint8_t *version);
```

### I2C Address Management

```c
unit_8angle_status_t unit_8angle_change_i2c_address(uint8_t new_addr);
void unit_8angle_set_device_address(uint8_t addr);
uint8_t unit_8angle_get_device_address(void);
```

### Low-level I2C

```c
unit_8angle_status_t unit_8angle_read(uint8_t reg, uint8_t *buffer, uint8_t length);
unit_8angle_status_t unit_8angle_write(uint8_t reg, const uint8_t *buffer, uint8_t length);
```

## Usage Example

```c
#include "pico/stdlib.h"
#include "unit_8angle.h"

int main() {
    stdio_init_all();

    unit_8angle_status_t status = unit_8angle_init(
        i2c_default,
        PICO_DEFAULT_I2C_SDA_PIN,
        PICO_DEFAULT_I2C_SCL_PIN,
        100 * 1000
    );

    if (status != UNIT_8ANGLE_OK) {
        return 1;
    }

    while (true) {
        uint8_t value;
        unit_8angle_get_analog_input_8bits(0, &value);
        unit_8angle_set_led_color(0, UNIT_8ANGLE_LED(value, 0, 255 - value, 50));
    }
}
```

## License

MIT
