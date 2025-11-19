#pragma once

#include <stdint.h>

/**
* @brief Initialize pins for STEP and DIR1, DIR2
* @param Pins for initialization. Should be 3 in SUM 
* @return 0 if everything is ok (at least in this function)
*/
int initialize_output_pins(uint32_t pins);
int advance_motor(uint16_t rotation_angle, uint16_t motor_selector);
int enable_driver();

#define STEPPER_MOTOR_TURNS_PER_ROTATION 200
