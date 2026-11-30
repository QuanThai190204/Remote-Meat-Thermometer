# Preliminary Requirements

These requirements describe the current direction of the project. Numerical performance targets will be added only after the probe and prototype have been measured.

## Functional Requirements

1. The system shall measure temperature using at least one detachable NTC food probe.
2. The first prototype shall use a voltage divider and an ADS1115 external ADC.
3. The ESP32-S3 shall communicate with the ADS1115 over I²C.
4. The firmware shall expose raw ADC, voltage, resistance, and calculated temperature values for debugging.
5. The firmware shall detect common probe faults, including an unplugged probe and an electrical short.
6. The design shall allow later expansion to multiple probe channels.
7. The final system shall make temperature readings available remotely.

## Development Requirements

1. Firmware shall be developed with ESP-IDF.
2. Application code may use C++ while remaining compatible with ESP-IDF's C APIs.
3. Hardware and firmware changes shall be recorded in version control.
4. New features shall be introduced in independently testable stages.
5. Important engineering choices shall include documented reasoning and consequences.

## Safety and Reliability Requirements

1. All ESP32-S3 GPIO signals shall remain within 3.3 V logic limits.
2. The prototype shall remain unpowered while wiring is being changed or inspected.
3. Software shall reject measurements outside physically plausible electrical ranges.
4. Loss of a probe or ADC communication shall be reported as a fault rather than as a valid temperature.
5. Credentials shall not be stored in the public repository.

## Performance Targets to Determine

- Validate at least the common 125–205°F cooking region, with particular focus on 155–160°F; final supported limits remain to be confirmed
- Acceptable temperature error
- Update interval and response time
- Maximum supported cable length
- Required number of simultaneous probes
- Battery life or power-source requirements
- Wireless range and behavior after network loss

