#include "ads1115.hpp"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_err.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "ntc_thermistor.hpp"

namespace {

    // I2C configuration parameters
    constexpr char TAG[] = "MAIN";

    constexpr gpio_num_t I2C_SDA = GPIO_NUM_8;
    constexpr gpio_num_t I2C_SCL = GPIO_NUM_9;

    //Configuration register parameters for ADS1115
    constexpr Ads1115::Mux input =
    Ads1115::Mux::Ain0ToGnd;

    constexpr Ads1115::PgaRange pga_range =
    Ads1115::PgaRange::Fsr4_096V;

    constexpr Ads1115::DataRate data_rate =
    Ads1115::DataRate::Sps8;

    // Average voltage measurement parameters
    constexpr std::size_t sample_count = 8;

    const TickType_t measurement_period =
    pdMS_TO_TICKS(2000);

    TickType_t last_wake_time =
    xTaskGetTickCount();

    // Resistance to Voltage conversion parameters
    constexpr float supply_voltage = 3.404125f;
    constexpr float fixed_resistance = 22190.0f;


    extern "C" void app_main()
    {
        // Master bus configuration
        i2c_master_bus_config_t bus_config{};

        bus_config.clk_source = I2C_CLK_SRC_DEFAULT;
        bus_config.i2c_port = I2C_NUM_0;
        bus_config.sda_io_num = I2C_SDA;
        bus_config.scl_io_num = I2C_SCL;
        bus_config.glitch_ignore_cnt = 7;
        bus_config.flags.enable_internal_pullup = true;

        i2c_master_bus_handle_t bus_handle = nullptr;

        ESP_ERROR_CHECK(
            i2c_new_master_bus(&bus_config, &bus_handle)
        );

        ESP_LOGI(TAG, "I2C master initialized");

        {
            // Create an instance of the ADS1115 class
            Ads1115 adc;

            ESP_ERROR_CHECK(
                adc.initialize(bus_handle)
            );

            ESP_LOGI(
                TAG,
                "ADS1115 device registered at address 0x%02X",
                static_cast<unsigned>(adc.address())
            );
            
            // Testing if the device is present on the I2C bus
            const esp_err_t probe_result = adc.probe();
            if (probe_result == ESP_OK) {
            ESP_LOGI(
                TAG,
                "ADS1115 detected at address 0x%02X",
                static_cast<unsigned>(adc.address())
            );
            }
            else if (probe_result == ESP_ERR_NOT_FOUND) {
                ESP_LOGW(
                    TAG,
                    "No device answered at address 0x%02X",
                    static_cast<unsigned>(adc.address())
                );
            }
            else {
                ESP_LOGE(
                    TAG,
                    "I2C probe failed: %s",
                    esp_err_to_name(probe_result)
                );
            }
            
            // Getting average voltage reading from the ADC
            while (true){ 
                float average_voltage = 0.0f;

                const esp_err_t resultAvgVol = adc.read_average_voltage(
                    input,
                    pga_range,
                    data_rate,
                    sample_count,
                    average_voltage
                );

                if (resultAvgVol == ESP_OK) {
                    ESP_LOGI(
                        TAG,
                        "Average of %u samples: %.6f V",
                        static_cast<unsigned int>(sample_count),
                        static_cast<double>(average_voltage)
                    );
                } else {
                    ESP_LOGE(
                        TAG,
                        "Failed to read average voltage: %s",
                        esp_err_to_name(resultAvgVol)
                    );
                }

                //NTC Thermistor object
                NtcThermistor ntc;

                // Probe-fault detection
                const auto probe_status =
                    ntc.detect_probe_status(average_voltage);

                if (probe_status == NtcThermistor::ProbeStatus::Normal)
                {
                    float resistance = 0.0f;

                    // Convert average voltage to resistance
                    const esp_err_t resultResistance = ntc.voltage_to_resistance(
                        average_voltage,
                        resistance
                    );

                    if (resultResistance == ESP_OK) {
                        ESP_LOGI(
                            TAG,
                            "Calculated resistance: %.2f ohms",
                            static_cast<double>(resistance)
                        );
                        
                        // Convert resistance to temperature
                        float temperature_celsius = 0.0f;

                        const esp_err_t resultTemp = ntc.resistance_to_temperature(
                            resistance,
                            temperature_celsius
                        );

                        if (resultTemp == ESP_OK) {
                            ESP_LOGI(
                                TAG,
                                "Calculated temperature: %.2f °C",
                                static_cast<double>(temperature_celsius)
                            );
                        } else {
                            ESP_LOGE(
                                TAG,
                                "Failed to convert resistance to temperature: %s",
                                esp_err_to_name(resultTemp)
                            );
                        }
                    }
                }  else {
                    ESP_LOGW(
                        TAG,
                        "Probe status: %s",
                        (probe_status == NtcThermistor::ProbeStatus::ShortCircuit) ? "Short Circuit" :
                        (probe_status == NtcThermistor::ProbeStatus::OpenCircuit) ? "Open Circuit" :
                        (probe_status == NtcThermistor::ProbeStatus::InvalidReading) ? "Invalid Reading" : "Unknown"
                    );
                }

                xTaskDelayUntil(
                    &last_wake_time,
                    measurement_period
                );
            } // End of while loop
            
            
        }   

        ESP_ERROR_CHECK(
            i2c_del_master_bus(bus_handle)
        );

        ESP_LOGI(TAG, "I2C test resources released");
    }

}