# Decision 0002: Use the ESP32-S3

**Status:** Accepted  
**Date:** 2026-11-12

## Context

The controller must read external sensors, support future wireless communication, and provide useful professional debugging capabilities.

## Decision

Use the Freenove ESP32-S3-WROOM Board Lite as the prototype controller.

## Rationale

- Integrated Wi-Fi and Bluetooth support future remote-monitoring features.
- Flexible GPIO routing supports common embedded interfaces such as I²C, SPI, and UART.
- Built-in USB Serial/JTAG enables hardware debugging without an external probe.
- On-module flash and PSRAM provide room for later features.
- The ESP32-S3 is supported by ESP-IDF, allowing development below the Arduino abstraction layer.

## Consequences

- Some exposed pins are reserved for PSRAM, USB, boot strapping, UART, or debugging.
- Pin allocation must be documented to prevent resource conflicts.
- ESP32-specific APIs will be used, although the underlying embedded concepts remain transferable.

