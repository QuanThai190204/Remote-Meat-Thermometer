# Decision 0001: Use an NTC Probe and ADS1115

**Status:** Accepted  
**Date:** 2026-11-10

## Context

The project needs a food-safe temperature probe that can eventually be expanded to several channels. Type-K thermocouples and NTC thermistor probes were considered.

## Decision

The first prototype will use an NTC food probe in a voltage divider, measured by an ADS1115 external ADC.

## Rationale

- NTC cooking probes are affordable and commonly available.
- One ADS1115 can measure four single-ended channels.
- Multiple ADS1115 modules can share one I²C bus at different addresses.
- The design provides a useful opportunity to learn analog measurement, calibration, I²C, and fault detection.

## Consequences

- The probe's resistance curve must be measured or documented.
- A suitable fixed-resistor value must be selected.
- Conversion accuracy depends on calibration, resistor tolerance, ADC configuration, noise, and probe construction.
- Different probe models cannot be assumed to use the same resistance-to-temperature relationship.

