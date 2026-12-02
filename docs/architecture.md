# System Architecture

## Current Prototype

```mermaid
flowchart LR
    R[Fixed resistor] --> J[Measurement junction]
    P[NTC probe] --> J
    J --> A[ADS1115 analog input]
    A --> I[I2C bus]
    I --> E[ESP32-S3 firmware]
    E --> L[Serial logs]
```

The fixed resistor and thermistor form a voltage divider. The ADS1115 measures the divider voltage, and the ESP32-S3 retrieves the result through I²C.

## Planned Firmware Layers

```mermaid
flowchart TB
    App[Application and alarms] --> Model[Temperature conversion]
    Model --> Probe[Probe measurement service]
    Probe --> ADC[ADS1115 driver]
    ADC --> Bus[ESP-IDF I2C driver]
    Bus --> Hardware[ESP32-S3 hardware]
```

Separating these responsibilities will allow each layer to be tested independently:

- The I²C layer moves bytes between devices.
- The ADS1115 driver configures the converter and returns ADC readings.
- The probe layer converts ADC readings into voltage and resistance while detecting electrical faults.
- The conversion layer turns resistance into temperature using calibrated probe data.
- The application layer handles reporting, alarms, connectivity, and user-facing behavior.

## Implemented FreeRTOS Architecture

The current firmware uses three tasks:

- **Sensor task — priority 5, 2560-byte stack:** owns I²C and ADS1115 access, performs fault classification and temperature conversion, marks any failed measurement as a system fault, and publishes readings every two seconds.
- **Alarm task — priority 4, 2048-byte stack:** evaluates the latest reading and records target-temperature state.
- **Monitor task — priority 2, 2048-byte stack:** blocks for readings and produces diagnostic logs.

Two one-element queues copy the latest `TemperatureReading` to the alarm and monitor consumers. The structure contains voltage, resistance, Celsius temperature, probe status, and conversion result. `PROBE_FAULT_BIT` is set for electrical probe faults, ADS1115 timeouts, and calculation failures; `TARGET_REACHED_BIT` records whether a valid reading has reached the 71.0°C target.

The sensor task starts each ADS1115 single-shot conversion and blocks on a direct task notification. GPIO10 receives the active-low `ALERT/RDY` falling edge; the ISR uses `vTaskNotifyGiveFromISR()` and `portYIELD_FROM_ISR()`. Eight completed samples are averaged for each published reading. Resource creation retains explicit failure handling and cleanup.

## Future Expansion

The ADS1115 provides four multiplexed analog inputs. Additional ADS1115 devices may share the I²C bus if they use different addresses. Wireless communication and the final user interface will be selected after the sensing subsystem is validated.

