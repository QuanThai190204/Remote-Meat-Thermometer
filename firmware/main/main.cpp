#include "ads1115.hpp"
#include "ntc_thermistor.hpp"

#include "driver/i2c_master.h"
#include "esp_err.h"
#include "esp_log.h"

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"

namespace {

// Log tags
constexpr char TAG[] = "MAIN";
constexpr char SENSOR_TAG[] = "SENSOR";
constexpr char MONITOR_TAG[] = "MONITOR";
constexpr char ALARM_TAG[] = "ALARM";

// I2C configuration
constexpr gpio_num_t I2C_SDA = GPIO_NUM_8;
constexpr gpio_num_t I2C_SCL = GPIO_NUM_9;

constexpr Ads1115::Mux INPUT =
    Ads1115::Mux::Ain0ToGnd;

constexpr Ads1115::PgaRange PGA_RANGE =
    Ads1115::PgaRange::Fsr4_096V;

constexpr Ads1115::DataRate DATA_RATE =
    Ads1115::DataRate::Sps8;

// Temperature measurement configuration
constexpr std::size_t SAMPLE_COUNT = 8;

struct TemperatureReading {
    float voltage;
    float resistance_ohms;
    float temperature_celsius;

    NtcThermistor::ProbeStatus probe_status;

    esp_err_t conversion_result;
};

// Task configuration
constexpr uint32_t SENSOR_TASK_STACK_SIZE = 2560;
constexpr uint32_t MONITOR_TASK_STACK_SIZE = 2048;
constexpr uint32_t ALARM_TASK_STACK_SIZE = 2048;

constexpr UBaseType_t SENSOR_TASK_PRIORITY = 5;
constexpr UBaseType_t MONITOR_TASK_PRIORITY = 2;
constexpr UBaseType_t ALARM_TASK_PRIORITY = 4;

// System-state configuration 
constexpr EventBits_t PROBE_FAULT_BIT =
    BIT0;

constexpr EventBits_t TARGET_REACHED_BIT =
    BIT1;

constexpr float TARGET_TEMPERATURE_CELSIUS =
    30.0f; // Approximately 160°F

struct ApplicationContext {
    QueueHandle_t monitor_queue;
    QueueHandle_t alarm_queue;
    EventGroupHandle_t system_events;
};

ApplicationContext application_context{};

// Task functions
void sensor_task(void* parameter)
{
    auto* context =
        static_cast<ApplicationContext*>(parameter);

    configASSERT(context != nullptr);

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

    //High-water mark for the task stack usage
    uint32_t measurement_count = 0;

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

                xEventGroupClearBits(
                    context->system_events,
                    PROBE_FAULT_BIT
                );
            } else {
                xEventGroupSetBits(
                    context->system_events,
                    PROBE_FAULT_BIT
                );
            }
        }

        const BaseType_t monitor_queue_result =
        xQueueOverwrite(
            context->monitor_queue,
            &reading
        );

        const BaseType_t alarm_queue_result =
            xQueueOverwrite(
                context->alarm_queue,
                &reading
            );

        if (monitor_queue_result != pdPASS ||
            alarm_queue_result != pdPASS) {

            ESP_LOGE(
                SENSOR_TAG,
                "Failed to update measurement queue"
            );
}

        //High-water mark for the task stack usage
        ++measurement_count;

        if (measurement_count % 30 == 0) {
            const UBaseType_t remaining_stack =
                uxTaskGetStackHighWaterMark(nullptr);

            ESP_LOGI(
                SENSOR_TAG,
                "Minimum remaining stack: %u bytes",
                static_cast<unsigned>(remaining_stack)
            );
        }

        // Only read the sensor every 2 seconds to avoid excessive I2C bus traffic
        xTaskDelayUntil(
            &last_wake_time,
            measurement_period
        );
    }
}

void monitor_task(void* parameter)
{
    auto* context =
        static_cast<ApplicationContext*>(parameter);

    configASSERT(context != nullptr);

    TemperatureReading reading{};

    uint32_t received_count = 0;
    while (true) {
        const BaseType_t receive_result =
            xQueueReceive(
                context->monitor_queue,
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

        ++received_count;

        if (received_count % 30 == 0) {
            const UBaseType_t remaining_stack =
                uxTaskGetStackHighWaterMark(nullptr);

            ESP_LOGI(
                MONITOR_TAG,
                "Minimum remaining stack: %u bytes",
                static_cast<unsigned>(remaining_stack)
            );
        }
    }
}


void alarm_task(void* parameter)
{
    auto* context =
        static_cast<ApplicationContext*>(parameter);

    configASSERT(context != nullptr);

    TemperatureReading reading{};
    bool alarm_was_active = false;

    uint32_t alarmed_count = 0;

    while (true) {
        const BaseType_t received =
            xQueueReceive(
                context->alarm_queue,
                &reading,
                portMAX_DELAY
            );

        if (received != pdTRUE) {
            continue;
        }

        const bool target_reached =
            reading.conversion_result == ESP_OK &&
            reading.probe_status ==
                NtcThermistor::ProbeStatus::Normal &&
            reading.temperature_celsius >=
                TARGET_TEMPERATURE_CELSIUS;

        if (target_reached) {
            xEventGroupSetBits(
                context->system_events,
                TARGET_REACHED_BIT
            );

            if (!alarm_was_active) {
                ESP_LOGW(
                    ALARM_TAG,
                    "Target reached: %.2f C",
                    static_cast<double>(
                        reading.temperature_celsius
                    )
                );
            }
        } else {
            xEventGroupClearBits(
                context->system_events,
                TARGET_REACHED_BIT
            );
        }

        alarm_was_active = target_reached;

        ++alarmed_count;

        if (alarmed_count % 30 == 0) {
            const UBaseType_t remaining_stack =
                uxTaskGetStackHighWaterMark(nullptr);

            ESP_LOGI(
                ALARM_TAG,
                "Minimum remaining stack: %u bytes",
                static_cast<unsigned>(remaining_stack)
            );
        }
    }
}

} // namespace

extern "C" void app_main()
{
    application_context.monitor_queue =
        xQueueCreate(
            1,
            sizeof(TemperatureReading)
        );

    application_context.alarm_queue =
        xQueueCreate(
            1,
            sizeof(TemperatureReading)
        );

    application_context.system_events =
        xEventGroupCreate();

    if (application_context.monitor_queue == nullptr ||
        application_context.alarm_queue == nullptr ||
        application_context.system_events == nullptr) {

        ESP_LOGE(
            TAG,
            "Failed to create FreeRTOS resources"
        );

        if (application_context.monitor_queue != nullptr) {
            vQueueDelete(
                application_context.monitor_queue
            );
        }

        if (application_context.alarm_queue != nullptr) {
            vQueueDelete(
                application_context.alarm_queue
            );
        }

        if (application_context.system_events != nullptr) {
            vEventGroupDelete(
                application_context.system_events
            );
        }

        return;
    }

    TaskHandle_t monitor_task_handle =
        nullptr;

    TaskHandle_t alarm_task_handle =
        nullptr;

    const BaseType_t monitor_created =
        xTaskCreate(
            monitor_task,
            "monitor_task",
            MONITOR_TASK_STACK_SIZE,
            &application_context,
            MONITOR_TASK_PRIORITY,
            &monitor_task_handle
        );

    if (monitor_created != pdPASS) {
        ESP_LOGE(
            TAG,
            "Failed to create monitor task"
        );

        vQueueDelete(
            application_context.monitor_queue
        );

        vQueueDelete(
            application_context.alarm_queue
        );

        vEventGroupDelete(
            application_context.system_events
        );

        return;
    }

    const BaseType_t alarm_created =
        xTaskCreate(
            alarm_task,
            "alarm_task",
            ALARM_TASK_STACK_SIZE,
            &application_context,
            ALARM_TASK_PRIORITY,
            &alarm_task_handle
        );

    if (alarm_created != pdPASS) {
        ESP_LOGE(
            TAG,
            "Failed to create alarm task"
        );

        vTaskDelete(monitor_task_handle);

        vQueueDelete(
            application_context.monitor_queue
        );

        vQueueDelete(
            application_context.alarm_queue
        );

        vEventGroupDelete(
            application_context.system_events
        );

        return;
    }

    const BaseType_t sensor_created =
        xTaskCreate(
            sensor_task,
            "sensor_task",
            SENSOR_TASK_STACK_SIZE,
            &application_context,
            SENSOR_TASK_PRIORITY,
            nullptr
        );

    if (sensor_created != pdPASS) {
        ESP_LOGE(
            TAG,
            "Failed to create sensor task"
        );

        vTaskDelete(alarm_task_handle);
        vTaskDelete(monitor_task_handle);

        vQueueDelete(
            application_context.monitor_queue
        );

        vQueueDelete(
            application_context.alarm_queue
        );

        vEventGroupDelete(
            application_context.system_events
        );

        return;
    }

    ESP_LOGI(
        TAG,
        "Sensor, alarm and monitor tasks created"
    );
}