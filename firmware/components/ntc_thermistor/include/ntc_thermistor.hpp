#pragma once

#include "esp_err.h"

class NtcThermistor {
public:
    // Probe-fault detection
    enum class ProbeStatus {
        Normal,
        ShortCircuit,
        OpenCircuit,
        InvalidReading
    };

    ProbeStatus detect_probe_status(
        float voltage
    ) const noexcept;

    // Compute tempreture from voltage reading
    esp_err_t voltage_to_resistance(
        float voltage,
        float& resistance_ohms
    ) const noexcept;

    esp_err_t resistance_to_temperature(
        float resistance_ohms,
        float& temperature_celsius
    ) const noexcept;
};