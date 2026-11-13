# Decision 0001: Use an NTC Probe and ADS1115

**Status:** Accepted  
**Date:** 2026-11-10

## Initial Direction: Type-K Thermocouple

The initial design used a Type-K thermocouple with an MCP9600 thermocouple interface. This was attractive because Type-K thermocouples follow a standardized voltage-to-temperature relationship, while the MCP9600 provides amplification, cold-junction compensation, and digital temperature conversion. Unlike an undocumented consumer NTC probe, this approach would not require discovering a proprietary resistance-to-temperature curve before obtaining meaningful readings.

Two practical problems changed the direction during sourcing:

1. A suitable food probe with the required accessible or bare thermocouple leads could not be found for purchase in the selected form. Available probes generally used connectors or constructions that did not match the planned prototype interface.
2. The thermocouple probe and MCP9600 interface together were too expensive for the first prototype. Their combined cost was approximately comparable to the cost of the rest of the prototype hardware.

The thermocouple solution remained technically strong, but it did not fit the availability and cost goals of this first version. This led to reconsidering an NTC probe and external ADC.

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

The revised design deliberately accepts extra characterization and calibration work in exchange for lower component cost, easier sourcing, and simpler expansion to multiple cooking probes.

