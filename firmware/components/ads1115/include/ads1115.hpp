#pragma once

#include <cstdint>
#include <cstddef>
#include "driver/i2c_master.h"
#include "esp_err.h"

class Ads1115
{
public:
    //enums
    enum class Mux : std::uint16_t
    {
        Ain0ToGnd = 0b100,
        Ain1ToGnd = 0b101,
        Ain2ToGnd = 0b110,
        Ain3ToGnd = 0b111
    };

    enum class PgaRange : std::uint16_t
    {
        Fsr6_144V = 0b000,
        Fsr4_096V = 0b001,
        Fsr2_048V = 0b010,
        Fsr1_024V = 0b011,
        Fsr0_512V = 0b100,
        Fsr0_256V = 0b101
    };

    enum class OperatingMode : std::uint16_t
    {
        Continuous = 0b0,
        SingleShot = 0b1
    };

    enum class DataRate : std::uint16_t
    {
        Sps8   = 0b000,
        Sps16  = 0b001,
        Sps32  = 0b010,
        Sps64  = 0b011,
        Sps128 = 0b100,
        Sps250 = 0b101,
        Sps475 = 0b110,
        Sps860 = 0b111
    };

    enum class ComparatorQueue : std::uint16_t
    {
        AssertAfterOne  = 0b00,
        AssertAfterTwo  = 0b01,
        AssertAfterFour = 0b10,
        Disabled        = 0b11
    };

    //constants
    static constexpr std::uint8_t DEFAULT_ADDRESS = 0x48;
    static constexpr std::uint32_t DEFAULT_SPEED_HZ = 100000;
    static constexpr int DEFAULT_TIMEOUT_MS = 100;

    //constructor and destructor
    explicit Ads1115(
        std::uint8_t address = DEFAULT_ADDRESS
    );

    ~Ads1115();

    //delete copy constructor and assignment operator
    Ads1115(const Ads1115&) = delete;
    Ads1115& operator=(const Ads1115&) = delete;

    //functions
    esp_err_t initialize(
        i2c_master_bus_handle_t bus_handle
    );

    esp_err_t probe(
    int timeout_ms = DEFAULT_TIMEOUT_MS
    ) const;

    std::uint8_t address() const;

    static std::uint16_t build_configuration(
    Mux mux,
    PgaRange pga_range,
    OperatingMode operating_mode,
    DataRate data_rate,
    ComparatorQueue comparator_queue
    ) noexcept;

    esp_err_t start_single_conversion(
    Mux mux = Mux::Ain0ToGnd,
    PgaRange pga_range = PgaRange::Fsr4_096V,
    DataRate data_rate = DataRate::Sps8
    );

    esp_err_t conversion_ready(
    bool& ready
    ) const;

    esp_err_t read_raw(
    std::int16_t& raw_value
    ) const;

    static float raw_to_voltage(
    std::int16_t raw_value,
    PgaRange pga_range
    ) noexcept;

    //Read Voltage from the ADC
    esp_err_t read_voltage(
    Mux mux,
    PgaRange pga_range,
    DataRate data_rate,
    float& voltage
    );

    // Read Average Voltage from the ADC
    esp_err_t read_average_voltage(
    Mux mux,
    PgaRange pga_range,
    DataRate data_rate,
    std::size_t sample_count,
    float& average_voltage
    );

    // Enable the ALERT/RDY pin to indicate when a conversion is ready
    esp_err_t enable_conversion_ready_pin();
private:
    
    //enums
    enum class Register : std::uint8_t
    {
        Conversion = 0x00,
        Config = 0x01,
        LoThresh = 0x02,
        HiThresh = 0x03
    };

    //constants
    std::uint8_t address_;
    i2c_master_dev_handle_t device_handle_{nullptr};
    i2c_master_bus_handle_t bus_handle_{nullptr};

    //functions
    esp_err_t write_register(
    Register register_address,
    std::uint16_t value
    );

    esp_err_t read_register(
    Register register_address,
    std::uint16_t& value
    ) const;

    bool conversion_ready_enabled_{false};

    
};