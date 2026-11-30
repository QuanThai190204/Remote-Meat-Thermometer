# Preliminary Bill of Materials

| Item | Quantity | Status | Purpose |
|---|---:|---|---|
| Freenove ESP32-S3-WROOM Board Lite | 1 | Available | Main controller, connectivity, and debugging |
| ADS1115 breakout | 1 | Planned/available | High-resolution external ADC |
| ThermoPro TP16 NTC food probe | 1 | Available; preliminary characterization complete | Temperature sensor; fitted model requires independent validation |
| Matching female probe jack | 1 | Planned/available | Detachable probe connection |
| 18 kΩ, 1% fixed precision resistor | 1 per probe | Candidate; not yet validated | Forms voltage divider optimized near 155–160°F |
| Solderless breadboard | 1 | Available | Initial prototype assembly |
| Jumper wires | As required | Available | Temporary interconnections |
| USB data cable | 1–2 | Available | Power, flashing, logging, and debugging |

## Selection Notes

- The available probe came with a ThermoPro TP16; eBasic sells a compatible replacement. A preliminary Steinhart–Hart model has now been fitted from measured data, but the nominal rating, tolerance, and independent accuracy remain unverified.
- The 18 kΩ candidate was selected to place the divider near half supply around the main 155–160°F cooking range. Its actual resistance and full divider behavior still require measurement.
- Probe characterization requires a multimeter and a trusted reference thermometer; these are test equipment rather than product BOM items.
- Exact manufacturer part numbers and measured component values will be added when the physical components are verified.
- Purchase receipts and personal order information are intentionally excluded from the public repository.

