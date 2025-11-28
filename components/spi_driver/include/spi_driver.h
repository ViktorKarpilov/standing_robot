#include "driver/spi_master.h"

void func(void);
int intialize_spi_bus();
int register_device(spi_device_interface_config_t *device, spi_device_handle_t *handle);
esp_err_t test_spi_loopback(spi_device_handle_t spi_handle);
