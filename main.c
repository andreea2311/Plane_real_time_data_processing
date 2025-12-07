#include <stdio.h>
#include "mpu.h"
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "lcd_i2c.h"
// Assuming lcd_i2c.h contains the prototypes for the driver we wrote earlier
// If you don't have a header file, you need to paste the driver functions above main()

// --- CONFIGURATION ---
// LCD is on I2C0 (Pins 4, 5)
#define LCD_PORT i2c0
#define LCD_SDA_PIN 4
#define LCD_SCL_PIN 5
#define LCD_ADDR 0x27

// MPU6050 is on I2C1 (Pins 6, 7)
#define SENSOR_PORT i2c1
#define SENSOR_SDA_PIN 6 
#define SENSOR_SCL_PIN 7
#define MPU6050_ADDR 0x68

#define RAD_TO_DEG 57.295779513082320876798154814105

//void citire_date_accelerometru(){};

//void citire_date_giroscop(){};

//void procesare_viteza(){};

//void procesare_(){};

int main() {
    stdio_init_all();

    // 1. Initialize LCD I2C Bus (I2C0)
    i2c_init(LCD_PORT, 100 * 1000);
    gpio_set_function(LCD_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(LCD_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(LCD_SDA_PIN);
    gpio_pull_up(LCD_SCL_PIN);

    // 2. Initialize Sensor I2C Bus (I2C1)
    i2c_init(SENSOR_PORT, 400 * 1000); // Sensors can usually handle 400kHz
    gpio_set_function(SENSOR_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(SENSOR_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(SENSOR_SDA_PIN);
    gpio_pull_up(SENSOR_SCL_PIN);

    // 3. Start LCD
    printf("Initializing LCD...\n");
    lcd_init(); 
    lcd_clear();
    lcd_set_cursor(0,0);
    lcd_string("System Ready...");
    sleep_ms(1000);

    mpu6050_reset();

    int16_t accel[3], gyro[3];
    char display_buffer[16];

    // Startup Screen
    lcd_clear();
    lcd_set_cursor(0, 0);
    lcd_string("MPU6050 Active");
    sleep_ms(1000);

    while (1) {
        // --- READ DATA ---
        mpu6050_read_raw(accel, gyro);

        // Convert raw accel to g's
        float ax = accel[0] / 16384.0;
        float ay = accel[1] / 16384.0;
        float az = accel[2] / 16384.0;

        // --- CALCULATE ANGLES (Simple Accel Method) ---
        // This calculates angle purely from gravity (good for non-moving tilt)
        float pitch = atan2(ay, az) * RAD_TO_DEG;
        float roll = atan2(-ax, sqrt(ay*ay + az*az)) * RAD_TO_DEG;

        // --- DISPLAY ON LCD ---
        
        // Line 1: Pitch
        // Note: We use "P:%.1f" to fit it on the small screen
        lcd_set_cursor(0, 0);
        sprintf(display_buffer, "Pitch: %6.1f", pitch);
        lcd_string(display_buffer);

        // Line 2: Roll
        lcd_set_cursor(1, 0);
        sprintf(display_buffer, "Roll : %6.1f", roll);
        lcd_string(display_buffer);

        // Refresh rate (don't go too fast or LCD blurs)
        sleep_ms(200);
    }

    return 0;
}