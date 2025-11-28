#pragma once

#include "freertos/idf_additions.h"
#include <stdint.h>

/* NOTE
- Driver is expected to drive two stepper motors left and right
- Every motor is driven in separate task with separate activation queue
- Motors wait for queue message and executes given activation_parameter
- It's not possible to override current activation paramet after activation
with another activation parameter
*/

#define STEPPER_MOTOR_TURNS_PER_ROTATION 200

#define STEPPER_MOTOR_LEFT_DIR   17
#define STEPPER_MOTOR_LEFT_STEP  18

#define STEPPER_MOTOR_RIGHT_DIR  16
#define STEPPER_MOTOR_RIGHT_STEP 19

#define STEPPER_MOTOR_ENABLE     19

// #define STEPPER_MOTOR_LEFT_FQC 90
// #define STEPPER_MOTOR_RIGHT_FQC 90

// #define STEPPER_MOTOR_PRIORITY 2

#define STEPPER_MOTOR_ERROR_INVALID_CONNECTION 0x01


enum stepper_motors {
  right = 0,
  left = 1,
};

struct activation_parameter {
  int16_t rotation_angle;
  enum stepper_motors motor_selector;
};

struct stepper_driver_configuration {
  QueueHandle_t left_queue;
  QueueHandle_t right_queue;

  TaskHandle_t left_motor_task;
  TaskHandle_t right_motor_task;
};

struct queue_item{
  int16_t angle;
  TaskHandle_t callback_handle;
};

/**
* @brief Initialize pins for STEP and DIR1, DIR2
* @return 0 if everything is ok (at least in this function)
*/
int initialize_output_pins();

// Populate configuration and enable hardware drivers
// NOTE: Queue is int16_t type with len 1
// NOTE2: Should be run after initialize_output_pins.
//  Yes it's time dependency but it is what it is, life isn't dry and solid
int enable_driver(struct stepper_driver_configuration *configuration);
