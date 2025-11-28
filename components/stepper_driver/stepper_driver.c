// Used for vTaskDelay idk why it shows as unused
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
#include "freertos/idf_additions.h"
#include "freertos/projdefs.h"
#include "include/stepper_driver.h"
#include "portmacro.h"
#include "soc/gpio_num.h"
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define ACTIVATION_INTERVAL_OFFSET 1
#define DEBUG_FREQUENCY 1
#define MIN(a, b) (a >= b ? a : b)
#define TAG "STEPPER Driver"

// Conditional logging macros based on menuconfig
#if CONFIG_STEPPER_DRIVER_VERBOSE
    #define STEPPER_LOG_V(...) ESP_LOGV(TAG, __VA_ARGS__)
    #define STEPPER_LOG_D(...) ESP_LOGD(TAG, __VA_ARGS__)
    #define STEPPER_LOG_I(...) ESP_LOGI(TAG, __VA_ARGS__)
#else
    #define STEPPER_LOG_V(...)
    #define STEPPER_LOG_D(...)
    #define STEPPER_LOG_I(...)
#endif

// Critical logs (always enabled)
#define STEPPER_LOG_W(...) ESP_LOGW(TAG, __VA_ARGS__)
#define STEPPER_LOG_E(...) ESP_LOGE(TAG, __VA_ARGS__)

// NOTE: Do not change in threads. Not volatile because motor should not change
// his own frequency during work, but with rtos I'm not so sure anymore...
struct motor_connection {
  gpio_num_t left_driver_pin;
  gpio_num_t right_driver_pin;
  gpio_num_t left_direction_pin;
  gpio_num_t right_direction_pin;
  gpio_num_t enable_pin;
  uint16_t left_frequency;
  uint16_t right_frequency;
};

static const TickType_t low_motor_actiovation_interval =
    pdMS_TO_TICKS(ACTIVATION_INTERVAL_OFFSET);

// Do not change after motor tasks initialized
static volatile struct motor_connection connection = {0};

error_t current_error = 0;

static QueueHandle_t *left_queue;
static QueueHandle_t *right_queue;

void advance_motor_task(void *params) {
  enum stepper_motors motor_selector = *((enum stepper_motors *)params);
  int16_t rotation_angle = 0;
  bool is_negative = false;
  uint16_t steps = 0;
  TickType_t activation_interval;
  struct queue_item item = {};

  STEPPER_LOG_D("Motor task started, motor selected: %d", motor_selector);

  struct {
    uint16_t frequency;
    gpio_num_t gpio;
    gpio_num_t dir;
    QueueHandle_t *queue;
  } activation_connection;

  if (motor_selector == left) {
    activation_connection.frequency = connection.left_frequency;
    activation_connection.gpio = connection.left_driver_pin;
    activation_connection.dir = connection.left_direction_pin;
    activation_connection.queue = left_queue;
  } else {
    activation_connection.frequency = connection.right_frequency;
    activation_connection.gpio = connection.right_driver_pin;
    activation_connection.dir = connection.right_direction_pin;
    activation_connection.queue = right_queue;
  }

#if CONFIG_STEPPER_DRIVER_VERBOSE && DEBUG_FREQUENCY == 1
  assert((1000 / activation_connection.frequency) >
         ACTIVATION_INTERVAL_OFFSET + 1);
  STEPPER_LOG_D("Queue: %p", activation_connection.queue);
#endif

  if (!connection.enable_pin || !activation_connection.frequency) {
    current_error = STEPPER_MOTOR_ERROR_INVALID_CONNECTION;
    STEPPER_LOG_E("Invalid motor connection. Enable pin:%d, frequency:%d",
                  connection.enable_pin, activation_connection.frequency);
    vTaskDelete(NULL);
  }

  if (activation_connection.queue == NULL) {
    STEPPER_LOG_E("Queue is NULL! Cannot proceed.");
    vTaskDelete(NULL);
  }

  if (*activation_connection.queue == NULL) {
    STEPPER_LOG_E("ERROR: Queue handle is NULL for motor %d!", motor_selector);
    vTaskDelete(NULL);
    return;
  }

  for (;;) {

    if (xQueuePeek(*activation_connection.queue, &item, portMAX_DELAY) ==
        pdFALSE) {
      STEPPER_LOG_E("Fail received from queue");
      vTaskDelete(NULL);
      continue;
    }

    rotation_angle = item.angle;
    is_negative = rotation_angle < 0;

    if (is_negative) {
      rotation_angle *= -1;
    }

    steps = (STEPPER_MOTOR_TURNS_PER_ROTATION * rotation_angle) / 360;
    activation_interval = pdMS_TO_TICKS(
        (1000 / activation_connection.frequency) - ACTIVATION_INTERVAL_OFFSET);

#if CONFIG_STEPPER_DRIVER_VERBOSE && DEBUG_FREQUENCY == 1
    STEPPER_LOG_D("Start of steps: %d, with interval: %d", steps,
                  activation_interval);
    int steps_taken = 0;
#endif

    if (is_negative) {
      gpio_set_level(activation_connection.dir, 1);
    }

    for (; steps > 0; steps--) {
      gpio_set_level(activation_connection.gpio, 1);
      vTaskDelay(activation_interval);

      gpio_set_level(activation_connection.gpio, 0);
      vTaskDelay(low_motor_actiovation_interval);
#if CONFIG_STEPPER_DRIVER_VERBOSE && DEBUG_FREQUENCY == 1
      steps_taken++;
#endif
    }
    gpio_set_level(activation_connection.dir, 0);
    xQueueReset(*activation_connection.queue);

#if CONFIG_STEPPER_DRIVER_VERBOSE && DEBUG_FREQUENCY == 1
    STEPPER_LOG_D("End of steps, steps taken: %d", steps_taken);
#endif

    xTaskNotifyGive(item.callback_handle);
  }
}

int enable_driver(struct stepper_driver_configuration *configuration) {
  STEPPER_LOG_D("Driver enabled. Pin:%d", connection.enable_pin);

  static enum stepper_motors left_motor = left;
  static enum stepper_motors right_motor = right;

  configuration->left_queue = xQueueCreate(1, sizeof(struct queue_item));
  configuration->right_queue = xQueueCreate(1, sizeof(struct queue_item));

  if (configuration->left_queue == NULL || configuration->right_queue == NULL) {
    STEPPER_LOG_E("Failed to create queues!");
    return -1;
  }

  left_queue = &(configuration->left_queue);
  right_queue = &(configuration->right_queue);

  STEPPER_LOG_I("Left queue ptr: %p -> %p", (void *)left_queue,
                (void *)*left_queue);
  STEPPER_LOG_I("Right queue ptr: %p -> %p", (void *)right_queue,
                (void *)*right_queue);

  xTaskCreate(advance_motor_task, "Left motor activation function", 8192,
              &left_motor, CONFIG_STEPPER_MOTOR_TASK_PRIORITY,
              &configuration->left_motor_task);
  xTaskCreate(advance_motor_task, "Right motor activation function", 8192,
              &right_motor, CONFIG_STEPPER_MOTOR_TASK_PRIORITY,
              &configuration->right_motor_task);

  gpio_set_level(connection.enable_pin, 1);

  return 0;
}

int initialize_output_pins() {
  int pins = (1 << STEPPER_MOTOR_ENABLE) | (1 << STEPPER_MOTOR_LEFT_STEP) |
             (1 << STEPPER_MOTOR_RIGHT_STEP) | (1 << STEPPER_MOTOR_RIGHT_DIR) |
             (1 << STEPPER_MOTOR_LEFT_DIR);

  STEPPER_LOG_D("Initializing GPIO configuration for stepper motors");
  
#if CONFIG_STEPPER_DRIVER_VERBOSE
  gpio_dump_io_configuration(stdout, pins);
#endif

  const gpio_config_t diode_gpio_config = {
      pins, GPIO_MODE_OUTPUT, GPIO_PULLUP_DISABLE, GPIO_PULLDOWN_ENABLE,
      GPIO_INTR_DISABLE};
  gpio_config(&diode_gpio_config);

  connection.enable_pin = STEPPER_MOTOR_ENABLE;

  connection.left_driver_pin = STEPPER_MOTOR_LEFT_STEP;
  connection.right_driver_pin = STEPPER_MOTOR_RIGHT_STEP;

  connection.right_direction_pin = STEPPER_MOTOR_RIGHT_DIR;
  connection.left_direction_pin = STEPPER_MOTOR_LEFT_DIR;

#if CONFIG_STEPPER_DRIVER_VERBOSE
  // NOTE: Pin 0 shouldn't be used for motor driving anyway
  assert(connection.enable_pin != 0);
  assert(connection.left_driver_pin != 0);
  assert(connection.right_driver_pin != 0);

  gpio_dump_io_configuration(stdout, pins);
#endif

  connection.left_frequency = CONFIG_STEPPER_MOTOR_LEFT_FREQUENCY;
  connection.right_frequency = CONFIG_STEPPER_MOTOR_RIGHT_FREQUENCY;

  STEPPER_LOG_I("GPIO pins initialized successfully");
  STEPPER_LOG_I("Left motor: STEP=%d, DIR=%d, FQC=%d", 
                connection.left_driver_pin, connection.left_direction_pin, 
                connection.left_frequency);
  STEPPER_LOG_I("Right motor: STEP=%d, DIR=%d, FQC=%d", 
                connection.right_driver_pin, connection.right_direction_pin,
                connection.right_frequency);

  return 0;
}
