#include "ads1115.hpp"

Ads1115::Ads1115(std::uint8_t address)
    : address_{address}
{
}

Ads1115::~Ads1115()
{
    if (device_handle_ != nullptr) {
        i2c_master_bus_rm_device(device_handle_);
    }
}

esp_err_t Ads1115::initialize(
    i2c_master_bus_handle_t bus_handle
)
{
    if (bus_handle == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    if (device_handle_ != nullptr) {
        return ESP_ERR_INVALID_STATE;
    }

    i2c_device_config_t device_config{};

    device_config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    device_config.device_address = address_;
    device_config.scl_speed_hz = DEFAULT_SPEED_HZ;

    const esp_err_t result = i2c_master_bus_add_device(
    bus_handle,
    &device_config,
    &device_handle_
    );

    if (result == ESP_OK) {
        bus_handle_ = bus_handle;
    }

    return result;
}

esp_err_t Ads1115::probe(int timeout_ms) const
{
    if (bus_handle_ == nullptr) {
        return ESP_ERR_INVALID_STATE;
    }

    if (timeout_ms < 0) {
        return ESP_ERR_INVALID_ARG;
    }

    return i2c_master_probe(
        bus_handle_,
        address_,
        timeout_ms
    );
}

std::uint8_t Ads1115::address() const
{
    return address_;
}