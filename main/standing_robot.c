#include "bmi160_driver.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
#include "pid_driver.h"
#include "stepper_driver.h"
#include <stdbool.h>
#include <string.h>

#define MAX_DIGIT_DECIMAL 10
#define DISPLAY_DIGIT_COUT 3

static volatile bool diode_toggle = false;

void button_press_isr(void *args) { diode_toggle = true; }

void app_main(void) {
  ESP_LOGI("Main", "Main initialized");
  struct stepper_driver_configuration steppers_configuration = {};

  // Stepper pins
  initialize_output_pins();
  enable_driver(&steppers_configuration);

  // SPI for BMI160
  register_on_spi_and_init();
  calibrate_bmi160();

  for (;;) {
    int16_t roll = 0;
    get_roll(&roll);

    ESP_LOGI("MAIN", "Rol: %d", roll);

    vTaskDelay(pdMS_TO_TICKS(500));
    balance_roll_with_stepper(&steppers_configuration);
  }
}
