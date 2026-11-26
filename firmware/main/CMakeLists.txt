idf_component_register(SRCS "main.cpp"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES 
                                    ads1115
                                    esp_driver_i2c
                                    log
                                    esp_common
                                    esp_hw_support
                                    esp_timer
                                    freertos
                                    ntc_thermistor)
