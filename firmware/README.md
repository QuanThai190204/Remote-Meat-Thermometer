# Firmware

The current firmware prototype uses ESP-IDF v6.1.1 and C++. It has progressed beyond the initial project skeleton:

- The application builds, flashes, and runs on the ESP32-S3.
- The I²C master initializes on GPIO8 (SDA) and GPIO9 (SCL) at 100 kHz.
- A separate `ads1115` component manages the ADC device handle through a non-copyable RAII class.
- The physical ADS1115 is wired with ADDR connected to GND and acknowledges at seven-bit address `0x48`.
- A logic-analyzer capture confirmed the address transfer and acknowledgment on the bus.

## Implemented Firmware Structure

- `main/main.cpp`: application entry point, I²C bus lifecycle, probe result handling, and logging.
- `components/ads1115/include/ads1115.hpp`: public ADS1115 interface.
- `components/ads1115/ads1115.cpp`: device registration, probing, and handle cleanup.
- `components/ads1115/CMakeLists.txt`: ADS1115 component registration and I²C driver dependency.

The ADS1115 probe calls `i2c_master_probe()` and distinguishes successful acknowledgment, `ESP_ERR_NOT_FOUND`, and other ESP-IDF failures.

## Verified

1. ESP-IDF build, flash, boot, and serial logging.
2. I²C controller initialization on GPIO8/GPIO9.
3. Physical device acknowledgment at `0x48`.
4. On-wire address byte and ACK behavior using a logic analyzer.

## Not Yet Verified

- ADS1115 configuration-register writes or readback.
- Raw ADC conversion values.
- Analog input voltage and voltage-divider operation.
- Probe resistance or temperature conversion.
- Calibration accuracy or operating range.

## Next Firmware Milestone

Implement ADS1115 register access, configure the multiplexer, programmable gain, operating mode, and data rate, then read back the configuration before attempting raw conversions.

## Configuration and `sdkconfig`

The committed `sdkconfig.defaults` stores intentional shared defaults, including the 16 MB flash size. Run `idf.py set-target esp32s3` once in a clean clone, then configure or build the project. ESP-IDF generates `firmware/sdkconfig` locally from Kconfig and these defaults. The generated file is ignored because it contains many environment- and tool-version-derived options.

The VS Code ESP-IDF extension uses the `firmware/` directory as the project root and reads the generated `sdkconfig` there. It can open the same configuration through **ESP-IDF: SDK Configuration Editor (menuconfig)**.
