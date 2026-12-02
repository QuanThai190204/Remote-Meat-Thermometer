# ESP32-S3 Pin Allocation

This allocation applies to the current Freenove ESP32-S3-WROOM Board Lite prototype.

## Assigned Pins

| Pin | Assigned function | Reason |
|---|---|---|
| 3V3 | ADS1115 power and divider excitation | Keeps the ADC and I²C bus at 3.3 V logic levels |
| GND | Shared ground | Provides a common voltage reference |
| GPIO8 | I²C SDA | Available general-purpose pin; no conflict with required onboard resources |
| GPIO9 | I²C SCL | Available, adjacent to GPIO8, and suitable for I²C routing |
| GPIO10 | ADS1115 `ALERT/RDY` input | Receives the active-low conversion-ready falling edge; internal pull-up enabled in firmware |

The ESP32-S3 GPIO matrix allows the I²C peripheral to be routed to suitable general-purpose pins. The firmware explicitly configures GPIO8 as SDA, GPIO9 as SCL, and GPIO10 as the ADS1115 conversion-ready interrupt input. The breakout measures approximately 10 kΩ from `ALERT/RDY` to VDD, indicating an onboard pull-up; the GPIO10 internal pull-up is also enabled.

## Pins Reserved or Avoided

| Pins | Reason |
|---|---|
| GPIO0, GPIO3, GPIO45, GPIO46 | Strapping pins sampled during reset |
| GPIO19, GPIO20 | Native USB D− and D+ |
| GPIO35, GPIO36, GPIO37 | Connected to the module's built-in PSRAM interface |
| GPIO39–GPIO42 | External JTAG signals; retained for debugging flexibility |
| GPIO43, GPIO44 | UART0 transmit and receive; already connected internally to the board's USB-UART bridge |
| GPIO48 | Onboard WS2812 RGB LED |

Reserved pins may have additional GPIO functions, but avoiding them reduces boot, debugging, memory, and peripheral conflicts during early development.

## UART and JTAG Usage

UART and JTAG serve different purposes and can be used at the same time:

- **UART** provides a sequential byte stream used for logs, a command console, and simple communication.
- **JTAG** controls and observes the processor for breakpoints, stepping, register inspection, and memory inspection.

The board's USB-UART connector contains a USB-to-UART bridge already wired to ESP32-S3 UART0 on GPIO43 and GPIO44. Connecting that USB cable therefore uses those pins internally; no external jumper wires are required. Because the onboard bridge is attached to them, GPIO43 and GPIO44 should remain reserved while that interface is in use.

The native USB connector follows a different path through GPIO19 and GPIO20. It can provide the ESP32-S3's built-in USB Serial/JTAG interface. Using native USB JTAG does not prevent the separate USB-UART connector from providing serial logs.

If the final product later communicates with an external UART peripheral, such as another controller or a GPS module, a separate UART interface can be routed to other suitable free GPIO pins. That external connection would require TX, RX, and a common ground, with TX connected to the other device's RX and vice versa.

## Verification Rule

The pin allocation must be checked against the exact board revision and schematic before a permanent PCB is designed. Third-party pinout graphics are useful references but do not replace the Espressif datasheet or board schematic.

