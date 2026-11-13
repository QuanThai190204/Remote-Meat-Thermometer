# Firmware

The ESP-IDF firmware project will be created here after the initial breadboard wiring is verified.

The first firmware milestone will contain only:

1. A minimal ESP-IDF C++ application.
2. Serial logging.
3. I²C master initialization on GPIO8/GPIO9.
4. An address probe confirming that the ADS1115 responds at `0x48`.

Temperature conversion will not be implemented until raw ADC readings and the electrical circuit have been validated.

