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

## Future Expansion

The ADS1115 provides four multiplexed analog inputs. Additional ADS1115 devices may share the I²C bus if they use different addresses. Wireless communication and the final user interface will be selected after the sensing subsystem is validated.

