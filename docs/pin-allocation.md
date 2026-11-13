# ESP32-S3 Pin Allocation

This allocation applies to the current Freenove ESP32-S3-WROOM Board Lite prototype.

## Assigned Pins

| Pin | Assigned function | Reason |
|---|---|---|
| 3V3 | ADS1115 power and divider excitation | Keeps the ADC and I²C bus at 3.3 V logic levels |
| GND | Shared ground | Provides a common voltage reference |
| GPIO8 | I²C SDA | Available general-purpose pin; no conflict with required onboard resources |
| GPIO9 | I²C SCL | Available, adjacent to GPIO8, and suitable for I²C routing |

The ESP32-S3 GPIO matrix allows the I²C peripheral to be routed to suitable general-purpose pins. The firmware must explicitly configure GPIO8 as SDA and GPIO9 as SCL.

## Pins Reserved or Avoided

| Pins | Reason |
|---|---|
| GPIO0, GPIO3, GPIO45, GPIO46 | Strapping pins sampled during reset |
| GPIO19, GPIO20 | Native USB D− and D+ |
| GPIO35, GPIO36, GPIO37 | Connected to the module's built-in PSRAM interface |
| GPIO39–GPIO42 | External JTAG signals; retained for debugging flexibility |
| GPIO43, GPIO44 | UART0 transmit and receive |
| GPIO48 | Onboard WS2812 RGB LED |

Reserved pins may have additional GPIO functions, but avoiding them reduces boot, debugging, memory, and peripheral conflicts during early development.

## Verification Rule

The pin allocation must be checked against the exact board revision and schematic before a permanent PCB is designed. Third-party pinout graphics are useful references but do not replace the Espressif datasheet or board schematic.

