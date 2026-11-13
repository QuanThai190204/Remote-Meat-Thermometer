# Decision 0003: Use ESP-IDF with C++

**Status:** Accepted  
**Date:** 2026-11-12

## Context

The project is intended both as a working thermometer and as preparation for entry-level embedded-software roles. The developer is already comfortable with C++ and wants to build stronger C and embedded-systems skills.

## Decision

Use ESP-IDF as the framework and write the application primarily in C++, while learning the C concepts required to use ESP-IDF APIs correctly.

## Rationale

- ESP-IDF exposes the RTOS, drivers, build system, logging, error handling, and debugging workflow used by the platform.
- C++ allows existing language knowledge to be applied without hiding the underlying C interfaces.
- Interoperating with C APIs provides practical experience with pointers, structures, callbacks, ownership, and explicit error handling.

## Consequences

- The application entry point will use C linkage when defined in a C++ source file.
- CMake and ESP-IDF configuration become part of the learning scope.
- Firmware will be developed incrementally so each hardware interface can be tested independently.

