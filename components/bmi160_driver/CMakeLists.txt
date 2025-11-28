idf_component_register(SRCS "bmi160_driver.c" "bmi160_spi.c"
                    INCLUDE_DIRS "include"
                    REQUIRES config spi_driver app_trace esp_driver_gpio)
