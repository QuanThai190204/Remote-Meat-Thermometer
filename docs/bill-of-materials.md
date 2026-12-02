# Preliminary Bill of Materials

| Item | Quantity | Status | Purpose |
|---|---:|---|---|
| Freenove ESP32-S3-WROOM Board Lite | 1 | Available | Main controller, connectivity, and debugging |
| ADS1115 breakout | 1 | Planned/available | High-resolution external ADC |
| ThermoPro TP16 NTC food probe | 1 | Available; preliminary characterization complete | Temperature sensor; fitted model requires independent validation |
| Matching female probe jack | 1 | Planned/available | Detachable probe connection |
| 22 kΩ fixed precision resistor | 1 per probe | Nominal choice; physical value not yet recorded | Forms the NTC divider; firmware currently uses provisional `22190 Ω` |
| Solderless breadboard | 1 | Available | Initial prototype assembly |
| Jumper wires | As required | Available | Temporary interconnections |
| USB data cable | 1–2 | Available | Power, flashing, logging, and debugging |
| MSP3218 3.2-inch SPI TFT display | 1 | Available; integration not started | Planned local temperature and status display |

## Selection Notes

- The MSP3218 display controller, logic voltage, power needs, and pin mapping must be verified before SPI pins are assigned.

- The available probe came with a ThermoPro TP16; eBasic sells a compatible replacement. A preliminary Steinhart–Hart model has now been fitted from measured data, but the nominal rating, tolerance, and independent accuracy remain unverified.
- The nominal 22 kΩ choice places the divider midpoint near 147.4°F and remains close to the main 155–160°F range. The physical resistor must be measured before replacing the provisional `22190 Ω` firmware constant.
- Probe characterization requires a multimeter and a trusted reference thermometer; these are test equipment rather than product BOM items.
- Exact manufacturer part numbers and measured component values will be added when the physical components are verified.
- Purchase receipts and personal order information are intentionally excluded from the public repository.

