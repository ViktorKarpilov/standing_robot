#include "driver/spi_master.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/idf_additions.h"
#include "portmacro.h"
#include <string.h>

#define TAG "BMI160 SPI"

// Conditional logging macros based on menuconfig
#if CONFIG_BMI160_DRIVER_VERBOSE
    #define BMI_LOG_V(...) ESP_LOGV(TAG, __VA_ARGS__)
    #define BMI_LOG_D(...) ESP_LOGD(TAG, __VA_ARGS__)
    #define BMI_LOG_I(...) ESP_LOGI(TAG, __VA_ARGS__)
#else
    #define BMI_LOG_V(...)
    #define BMI_LOG_D(...)
    #define BMI_LOG_I(...)
#endif

// Critical logs (always enabled)
#define BMI_LOG_W(...) ESP_LOGW(TAG, __VA_ARGS__)
#define BMI_LOG_E(...) ESP_LOGE(TAG, __VA_ARGS__)

static SemaphoreHandle_t spi_mutex = NULL;

// In register_on_spi_and_init(), after successful init:
esp_err_t bmi160_spi_read_reg(spi_device_handle_t *spi, uint8_t reg_addr,
                              uint8_t *data, size_t len) {
  if (spi_mutex == NULL) {
    spi_mutex = xSemaphoreCreateMutex();
  }
  xSemaphoreTake(spi_mutex, portMAX_DELAY);

  uint8_t tx_buf[1 + len]; // Address byte + dummy/data bytes
  uint8_t rx_buf[1 + len];
  memset(tx_buf, 0, sizeof(tx_buf));
  memset(rx_buf, 0, sizeof(rx_buf));
  tx_buf[0] = reg_addr | 0x80;

  spi_transaction_t trans = {.length = (1 + len) * 8,
                             .rxlength = (1 + len) * 8,
                             .tx_buffer = tx_buf,
                             .rx_buffer = rx_buf};

  BMI_LOG_D("Transaction config:");
  BMI_LOG_D("  length=%lu", trans.length);
  BMI_LOG_D("  rxlength=%lu", trans.rxlength);
  BMI_LOG_D("  tx_buffer=%p", trans.tx_buffer);
  BMI_LOG_D("  rx_buffer=%p", trans.rx_buffer);
  BMI_LOG_D("  flags=0x%lx", trans.flags);
  BMI_LOG_D("  cmd=%u", trans.cmd);
  BMI_LOG_D("  addr=%lu", trans.addr);

  esp_err_t ret = spi_device_transmit(*spi, &trans);
  if (ret == ESP_OK) {
    // Skip first dummy byte
    memcpy(data, &rx_buf[1], len);
    BMI_LOG_D("Read successful: reg=0x%02X, len=%u", reg_addr, len);
  } else {
    BMI_LOG_E("Read failed: reg=0x%02X, error=%d", reg_addr, ret);
  }
  
  xSemaphoreGive(spi_mutex);
  return ret;
}

// SPI write function
esp_err_t bmi160_spi_write_reg(spi_device_handle_t *spi, uint8_t reg_addr,
                               uint8_t data) {
  uint8_t tx_buf[2];
  // Clear MSB for write operation
  tx_buf[0] = reg_addr & 0x7F;
  tx_buf[1] = data;

  BMI_LOG_D("Writing reg=0x%02X, data=0x%02X", reg_addr, data);

  spi_transaction_t trans = {.length = 16, // 2 bytes = 16 bits
                             .tx_buffer = tx_buf,
                             .rx_buffer = NULL};

  esp_err_t ret = spi_device_transmit(*spi, &trans);
  
  if (ret != ESP_OK) {
    BMI_LOG_E("Write failed: reg=0x%02X, data=0x%02X, error=%d", reg_addr, data, ret);
  }

  // BMI160 requires delay after write (2us normal, 450us in suspend)
  vTaskDelay(pdMS_TO_TICKS(1)); // 1ms to be safe

  return ret;
}
