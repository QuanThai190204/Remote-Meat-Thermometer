# Firmware

The ESP-IDF v6.1.1 C++ prototype implements the complete single-probe measurement path from ADS1115 voltage to reported temperature. It uses FreeRTOS tasks, queues, event groups, and a GPIO conversion-ready interrupt.

## Implemented Measurement Pipeline

1. The ADS1115 reads AIN0 in single-shot mode at address `0x48`, using the ±4.096 V range.
2. Eight completed samples are averaged for each measurement.
3. The voltage is checked for an open probe, short circuit, or invalid value.
4. Valid voltage is converted to thermistor resistance using the divider equation.
5. Resistance is converted to temperature with the calibrated three-coefficient Steinhart–Hart equation.
6. The completed `TemperatureReading` contains voltage, resistance, Celsius temperature, probe status, and the ESP-IDF result code.

The current Steinhart–Hart coefficients are:

- `A = 6.91185836322301e-4`
- `B = 2.17972892122434e-4`
- `C = 9.45272223707700e-8`

The calculation expects resistance in ohms. The firmware currently uses `22190 Ω` for the fixed divider resistor and `3.404125 V` for the divider supply. These remain provisional until the installed hardware is measured independently.

## FreeRTOS Architecture

- **Sensor task — priority 5, 2560-byte stack:** owns I²C and the ADS1115, performs fault detection and temperature conversion, and publishes a reading every two seconds.
- **Alarm task — priority 4, 2048-byte stack:** checks valid readings against the current test threshold and updates `TARGET_REACHED_BIT`.
- **Monitor task — priority 2, 2048-byte stack:** blocks on its queue and logs measurements or probe faults.
- **Queues:** separate one-element queues use `xQueueOverwrite()` so the alarm and monitor receive the newest copied reading.
- **Event group:** stores `PROBE_FAULT_BIT` and `TARGET_REACHED_BIT`.

Startup code checks FreeRTOS resource creation and cleans up resources that were already created if a later step fails.

## ADS1115 Conversion-Ready Interrupt

ADS1115 `ALERT/RDY` connects to ESP32-S3 GPIO10. The driver configures conversion-ready mode with `LoThresh = 0x0000`, `HiThresh = 0x8000`, and comparator assertion after one event.

For every sample, the sensor task starts a conversion and blocks in `ulTaskNotifyTake()` for up to 250 ms. The active-low GPIO10 ISR calls `vTaskNotifyGiveFromISR()`; `portYIELD_FROM_ISR()` lets the awakened sensor task run immediately when required. I²C access and calculations remain outside the ISR.

The breakout has an onboard pull-up of approximately 10 kΩ on `ALERT/RDY`; GPIO10's internal pull-up is also enabled.

## Current Test Configuration

`TARGET_TEMPERATURE_CELSIUS = 30.0f` is intentionally a temporary threshold used to test the alarm path. It is not the final cooking target. A later display or phone interface should make the target user-configurable.

## Verified

- ESP32-S3 build, flash, and boot
- ADS1115 detection and register access
- Raw ADC, voltage, resistance, and Steinhart–Hart temperature conversion
- Basic open/short probe detection
- Sensor, monitor, and alarm task data flow
- Runtime stack high-water-mark reporting
- GPIO10 interrupt and direct task notification
- Expected timeout when the GPIO interrupt is disabled

## Open Work

- Validate temperature accuracy against an independent reference.
- Measure the installed divider resistor and supply voltage.
- Add persistence or hysteresis to probe-fault and alarm handling.
- Integrate the MSP3218 3.2-inch SPI TFT display.
- Add automated tests, multiple probes, and remote communication.

## Next Firmware Milestone

Identify the MSP3218 controller and electrical requirements, allocate safe SPI pins, and add a display consumer without giving display code ownership of the ADS1115.

## Configuration and `sdkconfig`

Run `idf.py set-target esp32s3` from `firmware/` in a clean clone. ESP-IDF generates the ignored local `sdkconfig` from the committed `sdkconfig.defaults`. The VS Code ESP-IDF extension uses `firmware/` as the project root.
