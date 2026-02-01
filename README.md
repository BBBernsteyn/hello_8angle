# Unit 8Angle Library for Raspberry Pi Pico

A C library for interfacing the [M5Stack Unit 8Angle](https://docs.m5stack.com/en/unit/8Angle) with the Raspberry Pi Pico using the Pico SDK.

## About the M5Stack Unit 8Angle

The Unit 8Angle is an input module featuring 8 adjustable potentiometers, a toggle switch, and 9 individually addressable RGB LEDs (SK6812). It communicates via I2C (default address: `0x43`) and is useful for applications requiring multiple analog inputs with visual feedback.

## Features

This library provides:

- **Analog Input Reading**: Read potentiometer values in 8-bit (0-255) or 12-bit (0-4095) resolution
- **Normalized Values**: Corrects hardware quirks where potentiometers don't reach documented maximum values
- **Switch State**: Read the digital toggle switch state
- **RGB LED Control**: Set individual LED colors with brightness control

## Hardware Observations

The library includes corrections for observed hardware behavior:

- 12-bit readings top out at ~4088-4091 instead of 4095
- 8-bit readings top out at 254 instead of 255
- Potentiometer maximum value is at the leftmost physical position

The `unit_8angle_get_analog_input_*` functions normalize and reverse these values to the full documented range.

## API Reference

### Reading Potentiometers

```c
// Normalized 12-bit value (0-4095), corrected and inverted
uint16_t unit_8angle_get_analog_input_12bits(uint8_t index);

// Normalized 8-bit value (0-255), corrected and inverted
uint8_t unit_8angle_get_analog_input_8bits(uint8_t index);

// Raw values (uncorrected)
uint16_t _unit_8angle_get_analog_input_12bits(uint8_t index);
uint8_t _unit_8angle_get_analog_input_8bits(uint8_t index);
```

### Reading the Switch

```c
bool unit_8angle_get_switch_enabled(void);
```

### Controlling LEDs

```c
typedef struct Unit8angleLedParams {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint8_t brightness;
} Unit8angleLedParams;

void unit_8angle_set_led_color(uint8_t index, Unit8angleLedParams led_params);
void unit_8angle_reset_led_color(uint8_t index);
```

**LED indices**: 0-8 (9 LEDs total, one per potentiometer plus one extra)

### Low-level I2C

```c
void unit_8angle_read(uint8_t reg, uint8_t *buffer, uint8_t length);
void unit_8angle_write(uint8_t reg, uint8_t *buffer, uint8_t length);
```

## Usage Example

```c
#include "pico/stdlib.h"
#include "unit_8angle.h"

int main() {
    stdio_init_all();

    // Initialize I2C
    i2c_init(i2c_default, 200 * 1000);
    gpio_set_function(PICO_DEFAULT_I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(PICO_DEFAULT_I2C_SCL_PIN, GPIO_FUNC_I2C);

    while (true) {
        // Read first potentiometer
        uint8_t value = unit_8angle_get_analog_input_8bits(0);

        // Set LED color based on potentiometer
        Unit8angleLedParams led = {
            .red = value,
            .green = 0,
            .blue = 255 - value,
            .brightness = 50
        };
        unit_8angle_set_led_color(0, led);
    }
}
```

## License

MIT