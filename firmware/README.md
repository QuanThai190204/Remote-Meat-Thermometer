# Firmware

The current firmware prototype uses ESP-IDF v6.1.1 and C++. It has progressed from I²C device detection to periodic voltage acquisition:

- The application builds, flashes, and runs on the ESP32-S3.
- The I²C master initializes on GPIO8 (SDA) and GPIO9 (SCL) at 100 kHz.
- A separate `ads1115` component manages the ADC device handle through a non-copyable RAII class.
- The physical ADS1115 is wired with ADDR connected to GND and acknowledges at seven-bit address `0x48`.
- The driver configures single-shot conversions, checks the OS ready bit, reads signed conversion codes, and converts them to voltage.
- The application averages eight AIN0 samples at 8 SPS and reports a result on a two-second `xTaskDelayUntil()` schedule.

## Implemented Firmware Structure

- `main/main.cpp`: application entry point, I²C bus lifecycle, ADC settings, periodic averaging, and logging.
- `components/ads1115/include/ads1115.hpp`: public ADS1115 interface, typed register settings, and conversion API.
- `components/ads1115/ads1115.cpp`: device registration, register access, single-shot conversion, ready polling, raw-code scaling, averaging, and handle cleanup.
- `components/ads1115/CMakeLists.txt`: ADS1115 component registration and I²C driver dependency.

The conversion API keeps the input multiplexer, PGA range, and data rate explicit. `read_voltage()` starts a single conversion, polls readiness up to 20 times with a 10 ms interval, reads the signed result, and uses the selected PGA scale. `read_average_voltage()` rejects a zero sample count and returns the arithmetic mean of sequential conversions.

## Verified

1. ESP-IDF build, flash, boot, and serial logging.
2. I²C controller initialization on GPIO8/GPIO9.
3. Physical device acknowledgment at `0x48`.
4. On-wire address byte and ACK behavior using a logic analyzer.
5. ADS1115 configuration writes and configuration-register reads used for OS-bit readiness polling.
6. Signed conversion-register reads and PGA-aware raw-to-voltage conversion.
7. A raw AIN0 code of `7401` converted to approximately `0.925125 V` at the ±4.096 V range.
8. Eight-sample voltage averaging and periodic reporting every two seconds.

## Not Yet Verified

- Divider-supply voltage using an independent multimeter measurement.
- Voltage-divider operation with the selected NTC probe.
- Probe resistance or temperature conversion using real sensor measurements.
- Calibration accuracy or operating range.

## Next Firmware Milestone

Measure the actual divider supply and fixed resistor, connect the NTC voltage divider to AIN0, and validate the voltage-to-resistance stage before implementing resistance-to-temperature conversion.

## Configuration and `sdkconfig`

The committed `sdkconfig.defaults` stores intentional shared defaults, including the 16 MB flash size. From the `firmware/` directory, run `idf.py set-target esp32s3` once in a clean clone, then configure or build the project. Running this command from the repository root fails because the ESP-IDF `CMakeLists.txt` is in `firmware/`. ESP-IDF generates `sdkconfig` in that project directory from Kconfig and these defaults. The generated file is ignored because it contains many environment- and tool-version-derived options.

The VS Code ESP-IDF extension uses the `firmware/` directory as the project root and reads the generated `sdkconfig` there. It can open the same configuration through **ESP-IDF: SDK Configuration Editor (menuconfig)**.
