#include "ntc_thermistor.hpp"

#include <cmath>  


namespace {

// Steinhart-Hart coefficients for the calibrated probe.
// Resistance must be supplied in ohms.
constexpr double STEINHART_A =
    6.91185836322301e-4;

constexpr double STEINHART_B =
    2.17972892122434e-4;

constexpr double STEINHART_C =
    9.45272223707700e-8;

// Measured voltage-divider values.
constexpr double SUPPLY_VOLTAGE =
    3.404125;

constexpr double FIXED_RESISTANCE_OHMS =
    22190.0;

constexpr double KELVIN_OFFSET =
    273.15;

// Probe-fault detection thresholds
constexpr float SHORT_CIRCUIT_MAX_VOLTAGE =
    0.05f;

constexpr float OPEN_CIRCUIT_MIN_VOLTAGE =
    3.354125f;
}

// Detect probe status based on voltage reading
NtcThermistor::ProbeStatus NtcThermistor::detect_probe_status(
    float voltage
) const noexcept
{
    if (!std::isfinite(voltage)) {
        return ProbeStatus::InvalidReading;
    }

    if (voltage < SHORT_CIRCUIT_MAX_VOLTAGE) {
        return ProbeStatus::ShortCircuit;
    }

    if (voltage > OPEN_CIRCUIT_MIN_VOLTAGE) {
        return ProbeStatus::OpenCircuit;
    }

    return ProbeStatus::Normal;
}

// Convert resistance from voltage reading
esp_err_t NtcThermistor::voltage_to_resistance(
    float voltage,
    float& resistance_ohms
) const noexcept
{
    if (!std::isfinite(voltage) ||
        voltage < 0.0f ||
        voltage >= SUPPLY_VOLTAGE) {
        return ESP_ERR_INVALID_ARG;
    }

    const double voltage_double =
        static_cast<double>(voltage);

    const double calculated_resistance =
        FIXED_RESISTANCE_OHMS *
        voltage_double /
        (SUPPLY_VOLTAGE - voltage_double);

    if (!std::isfinite(calculated_resistance)) {
        return ESP_ERR_INVALID_STATE;
    }

    resistance_ohms =
        static_cast<float>(calculated_resistance);

    return ESP_OK;
}

// Convert temperature from resistance reading
esp_err_t NtcThermistor::resistance_to_temperature(
    float resistance_ohms,
    float& temperature_celsius
) const noexcept
{
    if (!std::isfinite(resistance_ohms) ||
        resistance_ohms <= 0.0f) {
        return ESP_ERR_INVALID_ARG;
    }

    const double resistance_double =
        static_cast<double>(resistance_ohms);

    const double log_resistance =
        std::log(resistance_double);

    const double log_resistance_cubed =
        log_resistance *
        log_resistance *
        log_resistance;

    const double inverse_temperature_kelvin =
        STEINHART_A +
        STEINHART_B * log_resistance +
        STEINHART_C * log_resistance_cubed;

    if (!std::isfinite(inverse_temperature_kelvin) ||
        inverse_temperature_kelvin <= 0.0) {
        return ESP_ERR_INVALID_STATE;
    }

    const double temperature_kelvin =
        1.0 / inverse_temperature_kelvin;

    const double calculated_temperature_celsius =
        temperature_kelvin - KELVIN_OFFSET;

    if (!std::isfinite(calculated_temperature_celsius)) {
        return ESP_ERR_INVALID_STATE;
    }

    temperature_celsius =
        static_cast<float>(
            calculated_temperature_celsius
        );

    return ESP_OK;
}