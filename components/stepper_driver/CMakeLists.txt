idf_component_register(SRCS "stepper_driver.c"
                       INCLUDE_DIRS "include"
                       REQUIRES app_trace esp_driver_gpio)
