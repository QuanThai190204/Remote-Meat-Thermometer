# Preliminary Bill of Materials

| Item | Quantity | Status | Purpose |
|---|---:|---|---|
| Freenove ESP32-S3-WROOM Board Lite | 1 | Available | Main controller, connectivity, and debugging |
| ADS1115 breakout | 1 | Planned/available | High-resolution external ADC |
| ThermoPro TP16 NTC food probe | 1 | Available; characterization required | Temperature sensor; no verified electrical curve identified |
| Matching female probe jack | 1 | Planned/available | Detachable probe connection |
| Fixed precision resistor | 1 per probe | Value not finalized | Forms voltage divider with the thermistor |
| Solderless breadboard | 1 | Available | Initial prototype assembly |
| Jumper wires | As required | Available | Temporary interconnections |
| USB data cable | 1–2 | Available | Power, flashing, logging, and debugging |

## Selection Notes

- The available probe came with a ThermoPro TP16; eBasic sells a compatible replacement, but no verified R25, Beta, Steinhart–Hart coefficients, resistance table, or tolerance has been identified.
- The resistor value will be selected after measuring the probe rather than assuming its nominal resistance.
- Probe characterization requires a multimeter and a trusted reference thermometer; these are test equipment rather than product BOM items.
- Exact manufacturer part numbers and measured component values will be added when the physical components are verified.
- Purchase receipts and personal order information are intentionally excluded from the public repository.

