idf_component_register(SRCS "main.cpp"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES 
                                    ads1115
                                    esp_driver_i2c
                                    esp_driver_gpio
                                    log
                                    esp_common
                                    esp_hw_support
                                    esp_timer
                                    freertos
                                    ntc_thermistor)
