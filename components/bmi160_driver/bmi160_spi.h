#include "driver/spi_master.h"
#include "esp_err.h"

esp_err_t bmi160_spi_read_reg(spi_device_handle_t *spi, uint8_t reg_addr, uint8_t *data, size_t len);
esp_err_t bmi160_spi_write_reg(spi_device_handle_t *spi, uint8_t reg_addr, uint8_t data);
