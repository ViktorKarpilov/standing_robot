#include "bmi160_driver.h"
#include "esp_log.h"
#include "freertos/idf_additions.h"
#include "freertos/projdefs.h"
#include "include/pid_driver.h"
#include "portmacro.h"
#include "sdkconfig.h"
#include "stepper_driver.h"
#include <stdint.h>

#define TAG "PID Driver"

// Conditional logging macros based on menuconfig
#if CONFIG_PID_DRIVER_VERBOSE
#define PID_LOG_V(...) ESP_LOGV(TAG, __VA_ARGS__)
#define PID_LOG_D(...) ESP_LOGD(TAG, __VA_ARGS__)
#define PID_LOG_I(...) ESP_LOGI(TAG, __VA_ARGS__)
#else
#define PID_LOG_V(...)
#define PID_LOG_D(...)
#define PID_LOG_I(...) ESP_LOGI(TAG, __VA_ARGS__)
#endif

// Critical logs (always enabled)
#define PID_LOG_W(...) ESP_LOGW(TAG, __VA_ARGS__)
#define PID_LOG_E(...) ESP_LOGE(TAG, __VA_ARGS__)

struct stepper_activation_target {
  int16_t left_degree;
  int16_t right_degree;
  int16_t left_frequency;
  int16_t right_frequency;
};

struct pid_parameters {
  int16_t current;
  int16_t target;
  TaskHandle_t main_handle;
} pid_params = {};

static struct stepper_driver_configuration *stepper_configuration = NULL;

// TODO: Make generic not only for left and right steppers
void proportional(void *params) {
  struct pid_parameters *pid_params = (struct pid_parameters *)params;
  int16_t current = pid_params->current;
  int16_t target = pid_params->target;

  int16_t error = current - target;
  int16_t correction = error;

  PID_LOG_D("P-Controller: target=%d°, current=%d°, error=%d°, correction=%d",
            target, current, error, correction);
  PID_LOG_D("Motors commanded: LEFT=%d, RIGHT=%d", correction, correction);

  if (stepper_configuration == NULL) {
    PID_LOG_E("Proportional activation without stepper configuration");
    taskYIELD();
  }

  struct queue_item correction_parameter = {correction,
                                            xTaskGetCurrentTaskHandle()};

  // TODO: Handle full queue
  BaseType_t leftSend = xQueueGenericSend(stepper_configuration->left_queue,
                                          &correction_parameter, portMAX_DELAY,
                                          queueSEND_TO_BACK);
  BaseType_t rightSend = xQueueGenericSend(stepper_configuration->right_queue,
                                           &correction_parameter, portMAX_DELAY,
                                           queueSEND_TO_BACK);

#if CONFIG_LOG_DEFAULT_LEVEL >= ESP_LOG_DEBUG
  assert((leftSend == rightSend) && (leftSend == pdTRUE));
#endif

  ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
  ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

  xTaskNotifyGive(pid_params->main_handle);

  // TODO Reuse task
  vTaskDelete(NULL);
}

void integral() { PID_LOG_D("Integral term not implemented yet"); }

void derivative() { PID_LOG_D("Derivative term not implemented yet"); }

// It's possible to use only proportional because stepper can hold position
int balance_roll_with_stepper(
    struct stepper_driver_configuration *stepper_configuration_param) {
  int16_t target = 0;
  int16_t current = 255;
  int32_t cycle_count = 0;
  int16_t error = current;
  int16_t error_signed = 0;
  stepper_configuration = stepper_configuration_param;

  ESP_LOGI(TAG, "Target roll: %d°", target);

  PID_LOG_I("=== Starting Roll Balance Control ===");
  PID_LOG_I("Sensitivity threshold: ±%d°", PID_DEGREE_SENSETIVITY);
  PID_LOG_I("Max cycles allowed: %d", PID_MAX_CYCLE_COUNT);

  while (cycle_count < PID_MAX_CYCLE_COUNT) {
    if (get_roll(&current)) {
      PID_LOG_E("Unable to read current roll (cycle %d/%d)", cycle_count,
                PID_MAX_CYCLE_COUNT);
      return PID_UNABLE_TO_READ_ROLL_ERROR;
    }

    error = (current > 0) ? current : -current;
    error_signed = current - target;

    PID_LOG_D("Cycle %d: current=%d°, error=%d°, abs_error=%d°", cycle_count,
              current, error_signed, error);

    if (error < target + PID_DEGREE_SENSETIVITY) {
      // Critical success logs (always visible)
      PID_LOG_I("Balance achieved!");

      ESP_LOGI(TAG, "Final roll: %d° (within ±%d° of target)", current,
               PID_DEGREE_SENSETIVITY);
      ESP_LOGD(TAG, "Cycles used: %d/%d", cycle_count, PID_MAX_CYCLE_COUNT);
      return 0;
    }

    if (cycle_count % 10 == 0) {
      PID_LOG_I("Balancing... cycle %d: roll=%d° (target=%d°, error=%d°)",
                cycle_count, current, target, error_signed);
    }

    pid_params.current = current;
    pid_params.target = target;
    pid_params.main_handle = xTaskGetCurrentTaskHandle();

    TaskHandle_t proportional_handle = NULL;

    xTaskCreate(proportional, "Proportional PID part", 4096,
                (void *)&pid_params, CONFIG_STEPPER_MOTOR_TASK_PRIORITY + 1,
                &proportional_handle);

    uint32_t returned = ulTaskNotifyTake(pdTRUE, PID_MAX_STEPPER_ACTIVATION_MS);

    if (returned != 1) {
      vTaskDelete(proportional_handle);
      PID_LOG_E("motor activation error. RUN FOR YOUR LIFE, IT'S ALIVE");
      assert(false);
    }

    cycle_count++;
  }

  // Critical failure logs (always visible)
  PID_LOG_E("PID OVERCYCLE ERROR!");
  PID_LOG_E("Failed to balance after %d cycles", PID_MAX_CYCLE_COUNT);
  PID_LOG_E("Final roll: %d° (target was %d°)", current, target);

  return PID_OVERCYCLE_ERROR;
}
