# Remote Meat Thermometer

An ESP32-S3–based remote meat thermometer developed as a hands-on embedded-systems project. The project is being built from first principles to practise hardware interfacing, ESP-IDF development, sensor calibration, debugging, testing, and technical documentation.

> **Status:** ADS1115 voltage acquisition is verified, and a preliminary Steinhart–Hart model has been fitted from 50 TP16 probe measurements; independent calibration validation is pending.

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
- ThermoPro TP16 NTC food-temperature probe with detachable connector; preliminary 50-point characterization completed
- Matching female probe jack
- Breadboard and jumper wires
- Fixed divider resistor; `18 kΩ, 1%` is the current candidate for the primary cooking range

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

The ADS1115 acquisition path is working, and 50 external temperature-resistance measurements have produced a preliminary Steinhart–Hart model over 2.1–92.1°C. The current milestone is to verify the cleaned dataset, measure the real divider components, build the 18 kΩ candidate divider, and validate temperature conversion against independent points.

## Planned Development Stages

1. [x] Verify the ADS1115 power and I²C wiring.
2. [x] Create and flash a minimal ESP-IDF C++ application.
3. [x] Initialize the I²C bus and detect the ADS1115 at `0x48`.
4. [x] Configure ADS1115 registers and read validated raw ADC values.
5. [ ] Calculate probe resistance.
6. [ ] Characterize and calibrate the probe.
7. [ ] Convert resistance into temperature.
8. [ ] Add fault detection and automated tests.
9. [ ] Expand to multiple probes.
10. [ ] Add remote communication and a user-facing interface.

## Important Limitations

- The preliminary TP16 Steinhart–Hart fit has not yet been validated with independent measurements; one inconsistent calibration pair remains under review.
- The `18 kΩ, 1%` fixed-resistor choice remains a candidate until the physical divider is measured and tested.
- ADS1115 register access and voltage acquisition are verified, but the provisional `3.404125 V` divider-supply estimate has not been confirmed with a multimeter.
- Temperature accuracy and operating range have not yet been validated.
- The current wiring is a prototype and is not suitable for unattended operation.

## Repository Safety

Credentials, Wi-Fi passwords, private certificates, generated build outputs, and local development files must not be committed. Public documentation should use cleaned diagrams and photographs that contain no personal information.

