#include <stdint.h>

int register_on_spi_and_init();
void display_x_y_acceleration();
int calibrate_bmi160();
int get_roll(int16_t *roll);

#define BMI160_SPI_CS_GPIO 5
#define ACCEL_SENSITIVITY 4096.0
#define ACCEL_SENSITIVITY_REG_VALUE 0x08
