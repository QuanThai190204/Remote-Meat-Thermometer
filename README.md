# Remote Meat Thermometer

An ESP32-S3–based remote meat thermometer developed as a hands-on embedded-systems project. The project is being built from first principles to practise hardware interfacing, ESP-IDF development, sensor calibration, debugging, testing, and technical documentation.

> **Status:** The complete single-probe path now reports live temperature from ADS1115 voltage, includes basic open/short detection, and uses an updated Steinhart–Hart model measured through 210.8°F. Independent accuracy validation is still pending.

## Project Goal

Build a multi-probe thermometer that can measure food temperature accurately and eventually report readings remotely. The first prototype focuses on proving one complete measurement channel before adding networking, user-interface, and multi-probe features.

## Planned Measurement Chain

```mermaid
flowchart LR
    Probe[NTC food probe] --> Divider[Voltage divider]
    Divider --> ADC[ADS1115 ADC]
    ADC -->|I2C| MCU[ESP32-S3]
    MCU --> Output[Logging and remote reporting]
```

The NTC probe changes resistance with temperature. A fixed resistor converts this resistance change into a voltage, the ADS1115 converts the voltage into a digital value, and the ESP32-S3 processes the reading.

## Current Hardware

- Freenove ESP32-S3-WROOM Board Lite
- ADS1115 16-bit external ADC breakout
- ThermoPro TP16 NTC food-temperature probe with detachable connector; characterization extended through 210.8°F
- Matching female probe jack
- Breadboard and jumper wires
- Fixed divider resistor; nominal `22 kΩ` selected, with `22190 Ω` still a provisional firmware constant

See [Bill of Materials](docs/bill-of-materials.md) for the current component status.

## Software Direction

- ESP-IDF rather than the Arduino framework
- Application code primarily in C++
- CMake-based ESP-IDF build system
- Serial logging and hardware debugging through the board's USB interfaces
- Small, testable development stages rather than implementing the complete product at once

## Documentation

- [Requirements](docs/requirements.md)
- [System architecture](docs/architecture.md)
- [Hardware design](docs/hardware-design.md)
- [Pin allocation](docs/pin-allocation.md)
- [Engineering decisions](docs/decisions/README.md)
- [Development journal](Remote%20Meat%20Thermometer%20-%20Development%20Journal.md)

## Current Milestone

The sequential firmware now averages ADS1115 readings, classifies basic probe faults, converts voltage to resistance, applies the calibrated Steinhart–Hart model, and logs live temperature. The current milestone is to preserve that working path while moving it into a periodic sensor task that publishes complete readings through a one-item FreeRTOS queue.

## Planned Development Stages

1. [x] Verify the ADS1115 power and I²C wiring.
2. [x] Create and flash a minimal ESP-IDF C++ application.
3. [x] Initialize the I²C bus and detect the ADS1115 at `0x48`.
4. [x] Configure ADS1115 registers and read validated raw ADC values.
5. [x] Calculate probe resistance.
6. [ ] Complete independent probe-calibration validation.
7. [x] Convert resistance into temperature.
8. [x] Add basic open/short probe-fault detection.
9. [ ] Refactor acquisition into FreeRTOS tasks and queues.
10. [ ] Add automated tests and fault-persistence logic.
11. [ ] Expand to multiple probes.
12. [ ] Add remote communication and a user-facing interface.

## Important Limitations

- The updated TP16 Steinhart–Hart fit has not yet been validated as an end-to-end accuracy specification; one inconsistent calibration pair remains excluded.
- The firmware's `22190 Ω` divider constant and `3.404125 V` supply value remain provisional until independently measured.
- ADS1115 register access and voltage acquisition are verified, but the provisional `3.404125 V` divider-supply estimate has not been confirmed with a multimeter.
- Temperature accuracy and operating range have not yet been validated.
- The current wiring is a prototype and is not suitable for unattended operation.

## Repository Safety

Credentials, Wi-Fi passwords, private certificates, generated build outputs, and local development files must not be committed. Public documentation should use cleaned diagrams and photographs that contain no personal information.

