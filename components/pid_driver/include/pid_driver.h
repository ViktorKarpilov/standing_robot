#include "stepper_driver.h"

void proportional(void *params);

int balance_roll_with_stepper(
    struct stepper_driver_configuration *stepper_configuration);

// Error up to degree is ignored
#define PID_DEGREE_SENSETIVITY 5
#define PID_MAX_CYCLE_COUNT 1000
#define PID_MAX_STEPPER_ACTIVATION_MS 2000

#define PID_UNABLE_TO_READ_ROLL_ERROR 0x01
#define PID_OVERCYCLE_ERROR 0x02
