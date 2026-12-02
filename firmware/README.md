# Firmware

The ESP-IDF v6.1.1 C++ prototype now uses FreeRTOS tasks, queues, event groups, and a GPIO interrupt for the complete single-probe measurement path.

## Implemented Runtime Architecture

- **Sensor task:** priority 5, 2560-byte stack. Owns I²C and ADS1115 access, averages eight samples, performs probe and temperature conversion, updates event bits, and publishes every two seconds.
- **Alarm task:** priority 4, 2048-byte stack. Evaluates target temperature and records alarm state.
- **Monitor task:** priority 2, 2048-byte stack. Blocks on its queue and logs readings or faults.
- **Queues:** separate one-element monitor and alarm queues receive copied `TemperatureReading` structures through `xQueueOverwrite()`.
- **Event group:** stores `PROBE_FAULT_BIT` and `TARGET_REACHED_BIT`.

Startup code checks queue, event-group, and task creation results and cleans up already-created resources after a failure.

## ADS1115 Conversion-Ready Interrupt

ADS1115 `ALERT/RDY` connects to ESP32-S3 GPIO10. The driver writes `LoThresh = 0x0000` and `HiThresh = 0x8000`, enables assertion after one event, and continues using single-shot conversions.

For each of eight samples:

1. The sensor task starts a conversion.
2. It blocks in `ulTaskNotifyTake()` for up to 250 ms.
3. The active-low GPIO10 falling edge runs a minimal ISR.
4. `vTaskNotifyGiveFromISR()` wakes the sensor task, and `portYIELD_FROM_ISR()` requests immediate scheduling when appropriate.
5. The sensor task reads and scales the conversion result.

The ISR is not currently `IRAM_ATTR`; IRAM-safe operation is deferred. Disabling the GPIO interrupt produced the expected timeout, confirming dependence on the notification path.

The breakout measures approximately 10 kΩ between `ALERT/RDY` and VDD, confirming an onboard pull-up. GPIO10's internal pull-up is also enabled.

## Task and Alarm Testing

Initial stack measurements with larger allocations showed 2704 bytes remaining for the sensor task and 1932 bytes for the monitor task. The committed stacks were reduced to 2560 and 2048 bytes. The 2048-byte alarm stack later showed 860 bytes remaining.

An early expression combined two queue writes with `&&`; C++ short-circuit evaluation skipped the alarm write after a successful monitor write. Both overwrites are now executed separately, and the alarm path was verified.

The current `30.0°C` target is a temporary test value. Its source comment incorrectly labels it as approximately 160°F; 30°C is 86°F. Correcting the production threshold and comment remains required.

## Verified

1. Build, flash, boot, and ADS1115 detection at `0x48`.
2. Voltage, resistance, Steinhart–Hart temperature, and basic probe-fault conversion.
3. Sensor, monitor, and alarm tasks with copied latest-reading queues.
4. Target-alarm transition after correcting the skipped queue write.
5. Runtime stack high-water-mark reporting.
6. GPIO10 conversion-ready ISR and direct task-notification flow.
7. Expected `ESP_ERR_TIMEOUT` when the GPIO interrupt is disabled.
8. Onboard `ALERT/RDY` pull-up measured at approximately 10 kΩ.

## Open Work

- Correct the alarm threshold and Fahrenheit comment.
- Treat ADC timeout or conversion failure as system fault state.
- Re-measure stack headroom after display and communication integration.
- Validate fault behavior with controlled open and short tests.
- Independently measure divider supply and fixed resistor.
- Integrate the MSP3218 3.2-inch SPI TFT display.
- Add automated tests, multiple probes, and remote communication.

## Next Firmware Milestone

Identify the MSP3218 controller and electrical requirements, allocate safe SPI pins, and add a display consumer without allowing display code to access the ADS1115 directly.

## Configuration and `sdkconfig`

Run `idf.py set-target esp32s3` from `firmware/` in a clean clone. ESP-IDF generates the ignored local `sdkconfig` there from Kconfig and the committed `sdkconfig.defaults`. The VS Code ESP-IDF extension uses `firmware/` as the project root.
