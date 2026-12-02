#include "ads1115.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

//constructor and destructor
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

//public functions

// Helper function to read coversion
std::uint16_t Ads1115::build_configuration(
    Mux mux,
    PgaRange pga_range,
    OperatingMode operating_mode,
    DataRate data_rate,
    ComparatorQueue comparator_queue
) noexcept
{
    constexpr std::uint16_t START_CONVERSION = 1u << 15;

    return START_CONVERSION
        | (static_cast<std::uint16_t>(mux) << 12)
        | (static_cast<std::uint16_t>(pga_range) << 9)
        | (static_cast<std::uint16_t>(operating_mode) << 8)
        | (static_cast<std::uint16_t>(data_rate) << 5)
        | static_cast<std::uint16_t>(comparator_queue);
}


esp_err_t Ads1115::start_single_conversion(
    Mux mux,
    PgaRange pga_range,
    DataRate data_rate
)
{
    const ComparatorQueue comparator_queue =
        conversion_ready_enabled_
            ? ComparatorQueue::AssertAfterOne
            : ComparatorQueue::Disabled;

    const std::uint16_t configuration =
        build_configuration(
            mux,
            pga_range,
            OperatingMode::SingleShot,
            data_rate,
            comparator_queue
        );

    return write_register(
        Register::Config,
        configuration
    );
}

esp_err_t Ads1115::conversion_ready(
    bool& ready
) const
{
    ready = false;

    std::uint16_t configuration = 0;

    const esp_err_t result = read_register(
        Register::Config,
        configuration
    );

    if (result != ESP_OK) {
        return result;
    }

    constexpr std::uint16_t OS_MASK = 1u << 15;

    ready = (configuration & OS_MASK) != 0;

    return ESP_OK;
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


esp_err_t Ads1115::read_raw(
    std::int16_t& raw_value
) const
{
    std::uint16_t register_value = 0;

    const esp_err_t result = read_register(
        Register::Conversion,
        register_value
    );

    if (result != ESP_OK) {
        return result;
    }

    raw_value = static_cast<std::int16_t>(
        register_value
    );

    return ESP_OK;
}


float Ads1115::raw_to_voltage(
    std::int16_t raw_value,
    PgaRange pga_range
) noexcept
{
    float lsb_voltage = 0.0f;

    switch (pga_range) {
        case PgaRange::Fsr6_144V:
            lsb_voltage = 0.0001875f;
            break;

        case PgaRange::Fsr4_096V:
            lsb_voltage = 0.000125f;
            break;

        case PgaRange::Fsr2_048V:
            lsb_voltage = 0.0000625f;
            break;

        case PgaRange::Fsr1_024V:
            lsb_voltage = 0.00003125f;
            break;

        case PgaRange::Fsr0_512V:
            lsb_voltage = 0.000015625f;
            break;

        case PgaRange::Fsr0_256V:
            lsb_voltage = 0.0000078125f;
            break;
    }

    return static_cast<float>(raw_value) * lsb_voltage;
}

// Read Voltage from the ADC
esp_err_t Ads1115::read_voltage(
    Mux mux,
    PgaRange pga_range,
    DataRate data_rate,
    float& voltage
)
{
    esp_err_t result = start_single_conversion(
        mux,
        pga_range,
        data_rate
    );

    if (result != ESP_OK) {
        return result;
    }

    constexpr int max_poll_attempts = 20;

    for (int attempt = 0; attempt < max_poll_attempts; ++attempt) {
        bool ready = false;

        result = conversion_ready(ready);

        if (result != ESP_OK) {
            return result;
        }

        if (ready) {
            std::int16_t raw_value = 0;

            result = read_raw(raw_value);

            if (result != ESP_OK) {
                return result;
            }

            voltage = raw_to_voltage(raw_value, pga_range);
            return ESP_OK;
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }

    return ESP_ERR_TIMEOUT;
}

// Read Average Voltage from the ADC
esp_err_t Ads1115::read_average_voltage(
    Mux mux,
    PgaRange pga_range,
    DataRate data_rate,
    std::size_t sample_count,
    float& average_voltage
)
{
    if (sample_count == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    float voltage_sum = 0.0f;

    for (std::size_t sample = 0; sample < sample_count; ++sample) {
        float voltage = 0.0f;

        const esp_err_t result = read_voltage(
            mux,
            pga_range,
            data_rate,
            voltage
        );

        if (result != ESP_OK) {
            return result;
        }

        voltage_sum += voltage;
    }

    average_voltage =
        voltage_sum / static_cast<float>(sample_count);

    return ESP_OK;
}

esp_err_t Ads1115::enable_conversion_ready_pin()
{
    constexpr std::uint16_t LOW_THRESHOLD =
        0x0000;

    constexpr std::uint16_t HIGH_THRESHOLD =
        0x8000;

    esp_err_t result = write_register(
        Register::LoThresh,
        LOW_THRESHOLD
    );

    if (result != ESP_OK) {
        return result;
    }

    result = write_register(
        Register::HiThresh,
        HIGH_THRESHOLD
    );

    if (result != ESP_OK) {
        return result;
    }

    conversion_ready_enabled_ = true;

    return ESP_OK;
}

//private functions
esp_err_t Ads1115::write_register(
    Register register_address,
    std::uint16_t value
)
{
    if (device_handle_ == nullptr) {
        return ESP_ERR_INVALID_STATE;
    }

    const std::uint8_t write_buffer[] = {
        static_cast<std::uint8_t>(register_address),
        static_cast<std::uint8_t>((value >> 8) & 0xFF),
        static_cast<std::uint8_t>(value & 0xFF)
    };

    return i2c_master_transmit(
        device_handle_,
        write_buffer,
        sizeof(write_buffer),
        DEFAULT_TIMEOUT_MS
    );
}

esp_err_t Ads1115::read_register(
    Register register_address,
    std::uint16_t& value
) const
{
    if (device_handle_ == nullptr) {
        return ESP_ERR_INVALID_STATE;
    }

    const std::uint8_t pointer =
        static_cast<std::uint8_t>(register_address);

    std::uint8_t read_buffer[2]{};

    const esp_err_t result =
        i2c_master_transmit_receive(
            device_handle_,
            &pointer,
            sizeof(pointer),
            read_buffer,
            sizeof(read_buffer),
            DEFAULT_TIMEOUT_MS
        );

    if (result != ESP_OK) {
        return result;
    }

    value =
        (static_cast<std::uint16_t>(read_buffer[0]) << 8)
        | static_cast<std::uint16_t>(read_buffer[1]);

    return ESP_OK;
}