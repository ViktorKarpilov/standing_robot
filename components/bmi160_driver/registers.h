// BMI160 Register Addresses
#define BMI160_CHIP_ID_ADDR         0x00
#define BMI160_PMU_STATUS_ADDR      0x03
#define BMI160_GYRO_X_LSB_ADDR      0x0C
#define BMI160_ACC_SENS             0x41
#define BMI160_GYR_CONF_ADDR        0x42
#define BMI160_GYR_RANGE_ADDR       0x43
#define BMI160_CMD_ADDR             0x7E

// Accelerometer addresses
#define BMI160_ACC_X_Y              0x12
#define BMI160_ACC_LEN              3

// BMI160 Commands
#define BMI160_SOFT_RESET_CMD       0xB1

#define BMI160_GYRO_NORMAL_MODE     0x15
#define BMI160_GYRO_SUSPEND_MODE    0x14

#define BMI160_ACC_SUSPEND_MODE     0x10
#define BMI160_ACC_NORMAL_MODE      0x11

#define BMI160_FAST_OFFSET_CALLBR   0x03

// Gyroscope range settings
#define BMI160_GYRO_RANGE_2000_DPS  0x00
#define BMI160_GYRO_RANGE_1000_DPS  0x01
#define BMI160_GYRO_RANGE_500_DPS   0x02
#define BMI160_GYRO_RANGE_250_DPS   0x03
#define BMI160_GYRO_RANGE_125_DPS   0x04

// Expected chip ID
#define BMI160_CHIP_ID              0xD1
