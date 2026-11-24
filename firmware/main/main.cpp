#include "ads1115.hpp"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_err.h"
#include "esp_sleep.h"
#include "esp_timer.h"

namespace {

constexpr char TAG[] = "MAIN";

constexpr gpio_num_t I2C_SDA = GPIO_NUM_8;
constexpr gpio_num_t I2C_SCL = GPIO_NUM_9;

}

extern "C" void app_main()
{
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
        Ads1115 adc;

        ESP_ERROR_CHECK(
            adc.initialize(bus_handle)
        );

        ESP_LOGI(
            TAG,
            "ADS1115 device registered at address 0x%02X",
            static_cast<unsigned>(adc.address())
        );
        
        //while (true) {
            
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

            ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup(250000));
            ESP_ERROR_CHECK(esp_light_sleep_start());

            ESP_ERROR_CHECK(
                adc.start_single_conversion()
            );
        //}
        

        
    }   

    ESP_ERROR_CHECK(
        i2c_del_master_bus(bus_handle)
    );

    ESP_LOGI(TAG, "I2C test resources released");
}