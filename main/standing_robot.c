#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
// #include "hal/gpio_types.h"
// #include "soc/gpio_num.h"
// #include "hal/gpio_types.h"
// #include "soc/gpio_num.h"
// #include <stdint.h>
#include <stdbool.h>
// #include <stdint.h>
// #include <string.h>
// #include <stdio.h>
#include "stepper_driver.h"

#define MAX_DIGIT_DECIMAL 10
#define DISPLAY_DIGIT_COUT 3

static volatile bool diode_toggle = false;

void button_press_isr(void *args) { diode_toggle = true; }

void app_main(void) {
  // bool diode_state = 0;

  // const gpio_config_t diode_gpio_config = {
  //     (1ULL << 22), GPIO_MODE_OUTPUT, GPIO_PULLUP_DISABLE,
  //     GPIO_PULLDOWN_DISABLE, GPIO_INTR_DISABLE};
  // gpio_config(&diode_gpio_config);

  // const gpio_config_t button_gpio_config = {
  //     (1ULL << 18), GPIO_MODE_INPUT, GPIO_PULLUP_ENABLE,
  //     GPIO_PULLDOWN_DISABLE, GPIO_INTR_POSEDGE};
  // gpio_config(&button_gpio_config);

  // gpio_install_isr_service(0);
  // gpio_isr_handler_add(GPIO_NUM_18, button_press_isr,NULL);
  //
  //
  
  // gpio_set_direction(GPIO_NUM_18, GPIO_MODE_OUTPUT);
  
  // while(1) {
  //     gpio_set_level(GPIO_NUM_18, 1);  // Should light LED
  //     vTaskDelay(pdMS_TO_TICKS(1000));
  //     gpio_set_level(GPIO_NUM_18, 0);  // Should turn off LED
  //     vTaskDelay(pdMS_TO_TICKS(1000));
  // }
  initialize_output_pins((1 << 17) | (1 << 18) | (1 << 16));
  enable_driver();
  advance_motor(20, 1);

  // for (;;) {
  //   int returned = advance_motor(20, 1);
  //   ESP_LOGI("MAIN", "Returned from advanced: %d", returned);
  //   vTaskDelay(pdMS_TO_TICKS(5000));
  // }
  // for(;;){
  //   vTaskDelay(pdMS_TO_TICKS(500));

  //   if(diode_toggle){
  //     diode_state = !diode_state;
  //     gpio_set_level(GPIO_NUM_22, diode_state);
  // vTaskDelay(pdMS_TO_TICKS(10));
  //     diode_toggle = false;
  //   }
  // }
}
