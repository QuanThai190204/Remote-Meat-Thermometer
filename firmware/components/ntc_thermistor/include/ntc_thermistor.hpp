#pragma once

#include "esp_err.h"

class NtcThermistor {
public:
    NtcThermistor(
        float supply_voltage,
        float fixed_resistance_ohms
    ) noexcept;

    esp_err_t voltage_to_resistance(
        float voltage,
        float& resistance_ohms
    ) const noexcept;

private:
    float supply_voltage_;
    float fixed_resistance_ohms_;
};