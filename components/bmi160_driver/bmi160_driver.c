#include "bmi160_driver.h"
#include "bmi160_spi.h"
#include "config.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_log.h"
#include "registers.h"
#include "spi_driver.h"
#include <math.h>
#include <stdbool.h>

#define TAG "BMI160 Driver"

static bool is_initialized = false;
static spi_device_handle_t bmi_handle = NULL;

esp_err_t bmi160_init(spi_device_handle_t spi) {
  esp_err_t ret;
  uint8_t chip_id = 0;

  ESP_LOGI(TAG, "Initializing BMI160 gyroscope...");

  // Small delay for sensor to be ready
  vTaskDelay(pdMS_TO_TICKS(100));

  // Perform dummy read to switch to SPI mode
  bmi160_spi_read_reg(&spi, 0x7F, &chip_id, 1);
  vTaskDelay(pdMS_TO_TICKS(2));

  // Read and verify chip ID
  ret = bmi160_spi_read_reg(&spi, BMI160_CHIP_ID_ADDR, &chip_id, 1);
  ESP_LOGI(TAG, "Chip ID read result: 0x%02X (ret: %d)", chip_id, ret);

  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to read chip ID");
    return ret;
  }

  if (chip_id != BMI160_CHIP_ID) {
    ESP_LOGE(TAG, "Invalid chip ID: 0x%02X (expected 0x%02X)", chip_id,
             BMI160_CHIP_ID);
    vTaskDelay(pdMS_TO_TICKS(100));
    return ESP_ERR_INVALID_VERSION;
  }
  ESP_LOGI(TAG, "Chip ID verified: 0x%02X", chip_id);

  // Soft reset
  ret = bmi160_spi_write_reg(&spi, BMI160_CMD_ADDR, BMI160_SOFT_RESET_CMD);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Soft reset failed");
    return ret;
  }
  vTaskDelay(pdMS_TO_TICKS(10));
  ESP_LOGI(TAG, "Soft reset complete");

  // Set gyroscope to normal mode
  ret = bmi160_spi_write_reg(&spi, BMI160_CMD_ADDR, BMI160_GYRO_NORMAL_MODE);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to set gyro normal mode");
    return ret;
  }
  vTaskDelay(pdMS_TO_TICKS(80)); // Gyro startup time
  ESP_LOGI(TAG, "Gyroscope in normal mode");

  // Set gyroscope range to ±2000°/s
  ret = bmi160_spi_write_reg(&spi, BMI160_GYR_RANGE_ADDR,
                             BMI160_GYRO_RANGE_2000_DPS);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to set gyro range");
    return ret;
  }
  ESP_LOGI(TAG, "Gyroscope range set to ±2000°/s");

  // Configure gyroscope: 100 Hz ODR, normal mode
  // 0x28 = 0b00101000 = Normal bandwidth (0b10) + 100Hz ODR (0b1000)
  ret = bmi160_spi_write_reg(&spi, BMI160_GYR_CONF_ADDR, 0x28);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to configure gyro");
    return ret;
  }
  ESP_LOGI(TAG, "Gyroscope configured: 100 Hz ODR");

  // Set accelerometer to normal mode
  ret = bmi160_spi_write_reg(&spi, BMI160_CMD_ADDR, BMI160_ACC_NORMAL_MODE);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to configure accelerometer");
    return ret;
  }

  ret =
      bmi160_spi_write_reg(&spi, BMI160_ACC_SENS, ACCEL_SENSITIVITY_REG_VALUE);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to accelerometer sensitivity");
    return ret;
  }

  // Verify power mode
  uint8_t pmu_status;
  ret = bmi160_spi_read_reg(&spi, BMI160_PMU_STATUS_ADDR, &pmu_status, 1);
  if (ret == ESP_OK) {
    uint8_t gyro_pmu = (pmu_status >> 2) & 0x03;
    ESP_LOGI(TAG, "PMU Status: 0x%02X, Gyro PMU: 0x%02X", pmu_status, gyro_pmu);
  }

  ESP_LOGI(TAG, "BMI160 initialization complete!");
  return ESP_OK;
}

int register_on_spi_and_init() {
  if (intialize_spi_bus()) {
    return 1;
  }

  spi_device_interface_config_t devcfg = {
      .clock_speed_hz = 1 * 1000 * 1000,
      .mode = 0,
      .spics_io_num = BMI160_SPI_CS_GPIO,
      .queue_size = 7,
      .flags = 0,            // ← No special flags
      .command_bits = 0,     // ← No command phase
      .address_bits = 0,     // ← No address phase
      .dummy_bits = 0,       // ← NO DUMMY! ✅
      .cs_ena_pretrans = 0,  // ← No extra CS cycles
      .cs_ena_posttrans = 0, // ← No extra CS cycles
      .input_delay_ns = 0,   // ← No input delay
      .pre_cb = NULL,        // ← No callbacks
      .post_cb = NULL,       // ← No callbacks
  };
  // spi_device_interface_config_t devcfg = {
  //       .clock_speed_hz = 1 * 1000 * 1000,
  //       .mode = 0,
  //       .spics_io_num = BMI160_SPI_CS_GPIO,
  //       .queue_size = 7,
  //       .flags = 0,
  //       .command_bits = 0,
  //       .address_bits = 0,
  //       .dummy_bits = 0,
  //       .cs_ena_pretrans = 0,
  //       .cs_ena_posttrans = 0,
  //   };

  const gpio_config_t diode_gpio_config = {
      (1 << BMI160_SPI_CS_GPIO), GPIO_MODE_OUTPUT, GPIO_PULLUP_DISABLE,
      GPIO_PULLDOWN_ENABLE, GPIO_INTR_DISABLE};
  gpio_config(&diode_gpio_config);

  int return_status = register_device(&devcfg, &bmi_handle);

  if (!return_status) {
    return_status = bmi160_init(bmi_handle);
  }

  ESP_LOGI(TAG, "Register on spi return code:%d", return_status);

  if (return_status) {
    ESP_LOGE(TAG, "Error during driver registration and initialization");
    spi_bus_remove_device(bmi_handle);
  }

  is_initialized = !return_status;

  return return_status;
}

int calibrate_bmi160() {
  if (!is_initialized) {
    ESP_LOGE(TAG, "Need to initialize before calibration");
    return 1;
  }

  ESP_LOGI(TAG, "BMI160 calibration ....");

  int ret = bmi160_spi_write_reg(&bmi_handle, BMI160_CMD_ADDR,
                                 BMI160_FAST_OFFSET_CALLBR);

  // Calibration duration
  vTaskDelay(pdMS_TO_TICKS(250));

  ESP_LOGI(TAG, "BMI160 end of calibration");
  return ret;
}

int get_roll(int16_t *roll) {
  if (!is_initialized) {
    ESP_LOGE(TAG, "Wtf are you doing? Trying to burn bmi? You need to "
                  "initialize it first...");
    return 1;
  }

  uint8_t data[6] = {0};
  bmi160_spi_read_reg(&bmi_handle, BMI160_ACC_X_Y, data, 6);

  int16_t raw_x = (int16_t)((data[1] << 8) | data[0]);
  int16_t raw_z = (int16_t)((data[5] << 8) | data[4]);

  float ax_g = (float)raw_x / ACCEL_SENSITIVITY;
  float az_g = (float)raw_z / ACCEL_SENSITIVITY;

  *roll = atan2(-ax_g, az_g) * 180.0 / M_PI;
  return 0;
}

void display_x_y_acceleration() {
  if (!is_initialized) {
    ESP_LOGE(TAG, "Wtf are you doing? Trying to burn bmi? You need to "
                  "initialize it first...");
    return;
  }

  uint8_t data[2] = {0};
  bmi160_spi_read_reg(&bmi_handle, BMI160_ACC_X_Y, data, 2);

  int16_t raw_x = (int16_t)((data[1] << 8) | data[0]);
  // int16_t raw_y = (int16_t)((data[3] << 8) | data[2]);
  // int16_t raw_z = (int16_t)((data[5] << 8) | data[4]);

  // float ax_g = (float)raw_x / ACCEL_SENSITIVITY;
  // float ay_g = (float)raw_y / ACCEL_SENSITIVITY;
  // float az_g = (float)raw_z / ACCEL_SENSITIVITY;

  // float pitch = atan2(ay_g, sqrt(ax_g * ax_g + az_g * az_g)) * 180.0 / M_PI;
  // float roll = atan2(-ax_g, az_g) * 180.0 / M_PI;

  ESP_LOGI(TAG, "Raw: X=%d ", raw_x);
  // ESP_LOGI(TAG, "G values: X=%.3f Y=%.3f Z=%.3f", ax_g, ay_g, az_g);
  // ESP_LOGI(TAG, "Pitch: %.2f°  Roll: %.2f°", pitch, roll);
}
