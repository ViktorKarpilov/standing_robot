#include "spi_driver.h"
#include "driver/spi_common.h"
#include "esp_dma_utils.h"
#include "esp_log.h"
#include "hal/spi_types.h"
#include "config.h"
#include <stdbool.h>

#define TAG "SPI Driver"

static bool is_initialized = false;

esp_err_t test_spi_loopback(spi_device_handle_t spi_handle) {
    ESP_LOGI(TAG, "=== SPI Loopback Test ===");
    ESP_LOGI(TAG, "Temporarily connect MOSI (IO14) to MISO (IO13) with a jumper wire");
    vTaskDelay(pdMS_TO_TICKS(5000)); // 5 sec to connect wire
    
    uint8_t tx_data[4] = {0xAA, 0x55, 0xF0, 0x0F};
    uint8_t rx_data[4] = {0};
    
    spi_transaction_t trans = {
        .length = 32,  // 4 bytes
        .tx_buffer = tx_data,
        .rx_buffer = rx_data
    };
    
    // Use the spi_handle you created
    esp_err_t ret = spi_device_transmit(spi_handle, &trans);
    
    ESP_LOGI(TAG, "Sent: %02X %02X %02X %02X", tx_data[0], tx_data[1], tx_data[2], tx_data[3]);
    ESP_LOGI(TAG, "Recv: %02X %02X %02X %02X", rx_data[0], rx_data[1], rx_data[2], rx_data[3]);
    
    if (memcmp(tx_data, rx_data, 4) == 0) {
        ESP_LOGI(TAG, "✓ SPI bus is working!");
        return ESP_OK;
    } else {
        ESP_LOGE(TAG, "✗ SPI bus NOT working!");
        return ESP_FAIL;
    }
}

int intialize_spi_bus() {
  if(is_initialized){
    return 0;
  }
  
  spi_bus_config_t buscfg = {.mosi_io_num = SPI_MOSI_GPIO,
                             .miso_io_num = SPI_MISO_GPIO,
                             .sclk_io_num = SPI_SCLK_GPIO,
                             .quadwp_io_num = -1,
                             .quadhd_io_num = -1,
                             .max_transfer_sz = 32,
                            .flags = SPICOMMON_BUSFLAG_MASTER | SPICOMMON_BUSFLAG_GPIO_PINS };
  int return_code = spi_bus_initialize(SPI3_HOST, &buscfg, ESP_DMA_BUF_LOCATION_AUTO);
  is_initialized = !return_code;

  ESP_LOGI("SPI Driver", "Return code:%d", return_code);

  return return_code;
}

int register_device(spi_device_interface_config_t *device, spi_device_handle_t *handle){
  return spi_bus_add_device(SPI3_HOST, device, handle); 
}

void func(void) {}
