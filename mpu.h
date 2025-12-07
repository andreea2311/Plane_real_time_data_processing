#include <stdio.h>
#include <math.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"

#define SENSOR_PORT i2c1
#define SENSOR_SDA_PIN 6 
#define SENSOR_SCL_PIN 7
#define MPU6050_ADDR 0x68

// Math Constants
#define RAD_TO_DEG 57.295779513082320876798154814105

void mpu6050_reset() {
    // Wake up the device (it sleeps by default)
    uint8_t buf[] = {0x6B, 0x00};
    i2c_write_blocking(SENSOR_PORT, MPU6050_ADDR, buf, 2, false);
}

void mpu6050_read_raw(int16_t accel[3], int16_t gyro[3]) {
    uint8_t buffer[6];

    // Read Accelerometer (Starting at register 0x3B)
    uint8_t val = 0x3B;
    i2c_write_blocking(SENSOR_PORT, MPU6050_ADDR, &val, 1, true);
    i2c_read_blocking(SENSOR_PORT, MPU6050_ADDR, buffer, 6, false);

    for (int i = 0; i < 3; i++) {
        accel[i] = (buffer[i * 2] << 8 | buffer[(i * 2) + 1]);
    }

    // Read Gyro (Starting at register 0x43)
    val = 0x43;
    i2c_write_blocking(SENSOR_PORT, MPU6050_ADDR, &val, 1, true);
    i2c_read_blocking(SENSOR_PORT, MPU6050_ADDR, buffer, 6, false);

    for (int i = 0; i < 3; i++) {
        gyro[i] = (buffer[i * 2] << 8 | buffer[(i * 2) + 1]);
    }
}