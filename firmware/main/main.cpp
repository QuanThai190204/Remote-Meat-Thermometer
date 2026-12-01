#include "ads1115.hpp"
#include "ntc_thermistor.hpp"

#include "driver/i2c_master.h"
#include "esp_err.h"
#include "esp_log.h"

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

namespace {

constexpr char TAG[] = "MAIN";
constexpr char SENSOR_TAG[] = "SENSOR";
constexpr char MONITOR_TAG[] = "MONITOR";

constexpr gpio_num_t I2C_SDA = GPIO_NUM_8;
constexpr gpio_num_t I2C_SCL = GPIO_NUM_9;

constexpr Ads1115::Mux INPUT =
    Ads1115::Mux::Ain0ToGnd;

constexpr Ads1115::PgaRange PGA_RANGE =
    Ads1115::PgaRange::Fsr4_096V;

constexpr Ads1115::DataRate DATA_RATE =
    Ads1115::DataRate::Sps8;

constexpr std::size_t SAMPLE_COUNT = 8;

constexpr uint32_t SENSOR_TASK_STACK_SIZE = 4096;
constexpr uint32_t MONITOR_TASK_STACK_SIZE = 3072;

constexpr UBaseType_t SENSOR_TASK_PRIORITY = 5;
constexpr UBaseType_t MONITOR_TASK_PRIORITY = 2;

struct TemperatureReading {
    float voltage;
    float resistance_ohms;
    float temperature_celsius;

    NtcThermistor::ProbeStatus probe_status;

    esp_err_t conversion_result;
};

void sensor_task(void* parameter)
{
    auto reading_queue =
        static_cast<QueueHandle_t>(parameter);

    configASSERT(reading_queue != nullptr);

    // This task owns the I2C bus.
    i2c_master_bus_config_t bus_config{};

    bus_config.clk_source =
        I2C_CLK_SRC_DEFAULT;

    bus_config.i2c_port =
        I2C_NUM_0;

    bus_config.sda_io_num =
        I2C_SDA;

    bus_config.scl_io_num =
        I2C_SCL;

    bus_config.glitch_ignore_cnt = 7;

    bus_config.flags.enable_internal_pullup =
        true;

    i2c_master_bus_handle_t bus_handle =
        nullptr;

    ESP_ERROR_CHECK(
        i2c_new_master_bus(
            &bus_config,
            &bus_handle
        )
    );

    Ads1115 adc;

    ESP_ERROR_CHECK(
        adc.initialize(bus_handle)
    );

    ESP_ERROR_CHECK(
        adc.probe()
    );

    ESP_LOGI(
        SENSOR_TAG,
        "ADS1115 detected at address 0x%02X",
        static_cast<unsigned>(adc.address())
    );

    NtcThermistor ntc;

    const TickType_t measurement_period =
        pdMS_TO_TICKS(2000);

    TickType_t last_wake_time =
        xTaskGetTickCount();

    while (true) {
        TemperatureReading reading{};

        reading.probe_status =
            NtcThermistor::ProbeStatus::InvalidReading;

        reading.conversion_result =
            adc.read_average_voltage(
                INPUT,
                PGA_RANGE,
                DATA_RATE,
                SAMPLE_COUNT,
                reading.voltage
            );

        if (reading.conversion_result == ESP_OK) {
            reading.probe_status =
                ntc.detect_probe_status(
                    reading.voltage
                );

            if (reading.probe_status ==
                NtcThermistor::ProbeStatus::Normal) {

                reading.conversion_result =
                    ntc.voltage_to_resistance(
                        reading.voltage,
                        reading.resistance_ohms
                    );

                if (reading.conversion_result == ESP_OK) {
                    reading.conversion_result =
                        ntc.resistance_to_temperature(
                            reading.resistance_ohms,
                            reading.temperature_celsius
                        );
                }
            }
        }

        if (xQueueOverwrite(
                reading_queue,
                &reading
            ) != pdPASS) {

            ESP_LOGE(
                SENSOR_TAG,
                "Failed to update measurement queue"
            );
        }

        xTaskDelayUntil(
            &last_wake_time,
            measurement_period
        );
    }
}

void monitor_task(void* parameter)
{
    auto reading_queue =
        static_cast<QueueHandle_t>(parameter);

    configASSERT(reading_queue != nullptr);

    TemperatureReading reading{};

    while (true) {
        const BaseType_t receive_result =
            xQueueReceive(
                reading_queue,
                &reading,
                portMAX_DELAY
            );

        if (receive_result != pdTRUE) {
            continue;
        }

        if (reading.conversion_result != ESP_OK) {
            ESP_LOGE(
                MONITOR_TAG,
                "Measurement failed: %s",
                esp_err_to_name(
                    reading.conversion_result
                )
            );

            continue;
        }

        switch (reading.probe_status) {
        case NtcThermistor::ProbeStatus::Normal: {
            const float temperature_fahrenheit =
                reading.temperature_celsius *
                9.0f / 5.0f + 32.0f;

            ESP_LOGI(
                MONITOR_TAG,
                "Voltage: %.6f V, "
                "Resistance: %.2f ohms, "
                "Temperature: %.2f C / %.2f F",
                static_cast<double>(
                    reading.voltage
                ),
                static_cast<double>(
                    reading.resistance_ohms
                ),
                static_cast<double>(
                    reading.temperature_celsius
                ),
                static_cast<double>(
                    temperature_fahrenheit
                )
            );

            break;
        }

        case NtcThermistor::ProbeStatus::ShortCircuit:
            ESP_LOGW(
                MONITOR_TAG,
                "Probe short circuit"
            );
            break;

        case NtcThermistor::ProbeStatus::OpenCircuit:
            ESP_LOGW(
                MONITOR_TAG,
                "Probe disconnected"
            );
            break;

        case NtcThermistor::ProbeStatus::InvalidReading:
            ESP_LOGW(
                MONITOR_TAG,
                "Invalid probe reading"
            );
            break;
        }
    }
}

} // namespace

extern "C" void app_main()
{
    QueueHandle_t reading_queue =
        xQueueCreate(
            1,
            sizeof(TemperatureReading)
        );

    if (reading_queue == nullptr) {
        ESP_LOGE(
            TAG,
            "Failed to create reading queue"
        );

        return;
    }

    TaskHandle_t monitor_task_handle =
        nullptr;

    const BaseType_t monitor_created =
        xTaskCreate(
            monitor_task,
            "monitor_task",
            MONITOR_TASK_STACK_SIZE,
            reading_queue,
            MONITOR_TASK_PRIORITY,
            &monitor_task_handle
        );

    if (monitor_created != pdPASS) {
        ESP_LOGE(
            TAG,
            "Failed to create monitor task"
        );

        vQueueDelete(reading_queue);
        return;
    }

    const BaseType_t sensor_created =
        xTaskCreate(
            sensor_task,
            "sensor_task",
            SENSOR_TASK_STACK_SIZE,
            reading_queue,
            SENSOR_TASK_PRIORITY,
            nullptr
        );

    if (sensor_created != pdPASS) {
        ESP_LOGE(
            TAG,
            "Failed to create sensor task"
        );

        vTaskDelete(monitor_task_handle);
        vQueueDelete(reading_queue);
        return;
    }

    ESP_LOGI(
        TAG,
        "Sensor and monitor tasks created"
    );
}