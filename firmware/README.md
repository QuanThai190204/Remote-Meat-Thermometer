# Firmware

The ESP-IDF v6.1.1 C++ prototype now implements the first complete sequential single-probe path:

- I²C initializes on GPIO8/GPIO9 at 100 kHz.
- The `ads1115` component performs single-shot conversion and eight-sample averaging.
- The `ntc_thermistor` component converts voltage to resistance, applies Steinhart–Hart conversion, and classifies basic probe faults.
- The application runs the measurement loop every two seconds with `xTaskDelayUntil()`.
- Connected-probe testing produced live resistance and temperature output.

## Implemented Components

- `main/main.cpp`: I²C lifecycle, acquisition, fault handling, conversion sequencing, and logging.
- `components/ads1115/`: ADS1115 registration, register access, ready polling, voltage scaling, and averaging.
- `components/ntc_thermistor/`: divider equation, Steinhart–Hart conversion, validation, and `ProbeStatus`.

## Thermistor Model

The component expects resistance in ohms and uses `1/T = A + B ln(R) + C[ln(R)]³`, with `T` in kelvin:

- `A = 6.91185836322301 × 10⁻⁴`
- `B = 2.17972892122434 × 10⁻⁴`
- `C = 9.45272223707700 × 10⁻⁸`

Calibration measurements span 35.8–210.8°F. The inconsistent `135.3°F → 29.12 kΩ` pair remains excluded. The firmware currently uses provisional divider constants of `3.404125 V` and `22190 Ω`; both require independent measurement.

## Probe-Fault Classification

`detect_probe_status()` returns:

- `InvalidReading` for a non-finite voltage
- `ShortCircuit` below `0.05 V`
- `OpenCircuit` above `3.354125 V`
- `Normal` otherwise

Classification occurs before resistance and temperature conversion. It reports likely conditions but does not replace hardware protection.

## Verified

1. Build, flash, boot, and serial logging.
2. ADS1115 detection at `0x48`, configuration, ready polling, raw reads, and voltage conversion.
3. Eight-sample averaging every two seconds.
4. Voltage-to-resistance and resistance-to-temperature conversion.
5. `147.6 kΩ → 62.84°F` versus a `62.6°F` reference.
6. `12.25 kΩ → 178.20°F` versus a `178.9°F` reference.
7. Live connected-probe measurement.
8. Initial open/short/non-finite classification.

## Not Yet Verified

- Supply voltage and fixed resistor with independent multimeter measurements.
- End-to-end accuracy across the calibrated range.
- Fault thresholds under representative noise and connector conditions.
- Fault persistence/debounce.
- The proposed FreeRTOS sensor/monitor task and queue architecture.
- Automated tests, multiple probes, and remote communication.

## Next Firmware Milestone

Move the proven sequential path into a periodic sensor task and publish a complete reading through a one-item queue to a blocking monitor task. Preserve explicit creation-failure checks and cleanup during this first refactor.

## Configuration and `sdkconfig`

The committed `sdkconfig.defaults` stores shared defaults, including the 16 MB flash size. Run `idf.py set-target esp32s3` from `firmware/` in a clean clone. ESP-IDF then generates the ignored local `sdkconfig` there. The VS Code ESP-IDF extension uses `firmware/` as the project root and exposes the same settings through **ESP-IDF: SDK Configuration Editor (menuconfig)**.
