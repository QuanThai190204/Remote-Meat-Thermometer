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

## Near-Term FreeRTOS Architecture

The next implementation step is limited to two tasks and a one-item latest-reading queue:

- **Sensor task (proposed priority 5):** owns acquisition, probe-fault classification, and temperature conversion on a two-second `xTaskDelayUntil()` cadence.
- **Monitor task (proposed priority 2):** blocks on the queue and logs completed readings.
- **Latest-reading queue:** stores one copied `TemperatureReading` containing voltage, resistance, Celsius temperature, probe status, and conversion result.

This design has been reviewed but not implemented or tested. Queue and task creation will initially retain explicit failure checks and cleanup; changing fatal startup failures to `configASSERT()` was considered and deferred.

## Future Expansion

The ADS1115 provides four multiplexed analog inputs. Additional ADS1115 devices may share the I²C bus if they use different addresses. Wireless communication and the final user interface will be selected after the sensing subsystem is validated.

