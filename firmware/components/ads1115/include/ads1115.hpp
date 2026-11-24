#pragma once

#include <cstdint>

#include "driver/i2c_master.h"
#include "esp_err.h"

class Ads1115
{
public:
    static constexpr std::uint8_t DEFAULT_ADDRESS = 0x48;
    static constexpr std::uint32_t DEFAULT_SPEED_HZ = 100000;
    static constexpr int DEFAULT_TIMEOUT_MS = 100;

    explicit Ads1115(
        std::uint8_t address = DEFAULT_ADDRESS
    );

    ~Ads1115();

    Ads1115(const Ads1115&) = delete;
    Ads1115& operator=(const Ads1115&) = delete;

    esp_err_t initialize(
        i2c_master_bus_handle_t bus_handle
    );

    esp_err_t probe(
    int timeout_ms = DEFAULT_TIMEOUT_MS
    ) const;

    std::uint8_t address() const;


private:
    std::uint8_t address_;
    i2c_master_dev_handle_t device_handle_{nullptr};
    i2c_master_bus_handle_t bus_handle_{nullptr};
};