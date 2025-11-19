// Used for vTaskDelay idk why it shows as unused
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
#include "include/stepper_driver.h"
#include "freertos/projdefs.h"
#include "portmacro.h"
#include "soc/gpio_num.h"
#include <stdint.h>
#include <stdio.h>

#define ACTIVATION_INTERVAL_OFFSET 100
#define DEBUG_FREQUENCY 1
#define MIN(a, b) (a >= b ? a : b)

// NOTE: Do not change in threads. Not volatile because motor should not change
// his own frequency during work
struct motor_connection {
  gpio_num_t left_driver_pin;
  gpio_num_t right_driver_pin;
  gpio_num_t enable_pin;
  uint16_t left_frequency;
  uint16_t right_frequency;
};

static const TickType_t low_motor_actiovation_interval = pdMS_TO_TICKS(ACTIVATION_INTERVAL_OFFSET);
static struct motor_connection connection = {0};

int enable_driver(){
#if CONFIG_LOG_DEFAULT_LEVEL >= ESP_LOG_DEBUG
  ESP_LOGI("ENABLE in stepper", "driver enabled. Pin:%d", connection.enable_pin);
#endif

    gpio_set_level(connection.enable_pin, 1);
    
    return 0;
}

/*
  @param rotation_angle target angle to rotate
  @param motor_selector 0-right 1-left
  @error codes
  1 - no enable pin
  2 - frequencies set to 0
*/
int advance_motor(uint16_t rotation_angle, uint16_t motor_selector) {

#if CONFIG_LOG_DEFAULT_LEVEL >= ESP_LOG_DEBUG
  ESP_LOGI("STEP in stepper", "motor selected:%d", motor_selector);
  assert(motor_selector == 1 || motor_selector == 0);
#endif

  if (!connection.enable_pin) {
    return 1;
  }

  struct {
    uint16_t frequency;
    gpio_num_t gpio;
  } activation_connection;

  activation_connection.frequency =
      motor_selector ? connection.left_frequency : connection.right_frequency;
  activation_connection.gpio =
      motor_selector ? connection.left_driver_pin : connection.right_driver_pin;

  if (!activation_connection.frequency) {
    return 2;
  }

#if CONFIG_LOG_DEFAULT_LEVEL >= ESP_LOG_DEBUG && DEBUG_FREQUENCY == 1
  assert((1000 / activation_connection.frequency) >
         ACTIVATION_INTERVAL_OFFSET + 1);
#endif

  uint16_t steps = (STEPPER_MOTOR_TURNS_PER_ROTATION * rotation_angle) / 360;
  TickType_t activation_interval = pdMS_TO_TICKS((1000 / activation_connection.frequency) -
               ACTIVATION_INTERVAL_OFFSET);
  
#if CONFIG_LOG_DEFAULT_LEVEL >= ESP_LOG_DEBUG && DEBUG_FREQUENCY == 1
  ESP_LOGI("STEP in stepper", "Start of steps: %d, with interval: %d", steps, activation_interval);
#endif

  for (; steps > 0; steps--) {
    gpio_set_level(activation_connection.gpio, 1);
    vTaskDelay(activation_interval);

    gpio_set_level(activation_connection.gpio, 0);
    vTaskDelay(low_motor_actiovation_interval);
  }

  return 0;
}

int initialize_output_pins(uint32_t pins) {
#if CONFIG_LOG_DEFAULT_LEVEL >= ESP_LOG_DEBUG
  int sum = __builtin_popcount(pins);
  ESP_LOGD("Stepper driver", "Sum of bytes: %d", sum);
  assert(sum == 3);

  gpio_dump_io_configuration(stdout, pins);
  uint32_t pins_copy = pins;
#endif

  const gpio_config_t diode_gpio_config = {
      pins, GPIO_MODE_OUTPUT, GPIO_PULLUP_DISABLE, GPIO_PULLDOWN_ENABLE,
      GPIO_INTR_DISABLE};
  gpio_config(&diode_gpio_config);

  gpio_num_t *pins_numbers_config[] = {&connection.left_driver_pin,
                                       &connection.right_driver_pin,
                                       &connection.enable_pin};
  int8_t pin_to_set = 0;

  for (int i = 0; i < (sizeof(pins) * 8) && pins != 0; i++) {
    if (pins & 1) {
      *pins_numbers_config[pin_to_set++] = i;
    }
    pins >>= 1;
  }

#if CONFIG_LOG_DEFAULT_LEVEL >= ESP_LOG_DEBUG
  // NOTE: Pin 0 shouldn't be used for motor driving anyway
  assert(connection.enable_pin != 0);
  assert(connection.left_driver_pin != 0);
  assert(connection.right_driver_pin != 0);

  // 3 pins should be set and afterincrement after last
  assert(pin_to_set == 3);
  
  gpio_dump_io_configuration(stdout, pins_copy);
#endif

  connection.left_frequency = 1;
  connection.right_frequency = 1;

  return 0;
}
