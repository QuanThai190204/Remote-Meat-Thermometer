#include "ntc_thermistor.hpp"

#include <cmath>

NtcThermistor::NtcThermistor(
    float supply_voltage,
    float fixed_resistance_ohms
) noexcept
    : supply_voltage_(supply_voltage),
      fixed_resistance_ohms_(fixed_resistance_ohms)
{
}

esp_err_t NtcThermistor::voltage_to_resistance(
    float voltage,
    float& resistance_ohms
) const noexcept
{
    if (!std::isfinite(supply_voltage_) ||
        !std::isfinite(fixed_resistance_ohms_) ||
        supply_voltage_ <= 0.0f ||
        fixed_resistance_ohms_ <= 0.0f) {
        return ESP_ERR_INVALID_STATE;
    }

    if (!std::isfinite(voltage) ||
        voltage < 0.0f ||
        voltage >= supply_voltage_) {
        return ESP_ERR_INVALID_ARG;
    }

    resistance_ohms =
        fixed_resistance_ohms_ * voltage /
        (supply_voltage_ - voltage);

    return ESP_OK;
}
