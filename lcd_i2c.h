#include "pico/stdlib.h"
#include <stdio.h>
#include "hardware/i2c.h"

#define LCD_ADDR 0x27 // or 0x3F if its not working

// CORRECTED BIT MAPPING for PCF8574
#define LCD_RS   0x01  // P0 - Register Select (1=data, 0=command)
#define LCD_RW   0x02  // P1 - Read/Write (1=read, 0=write)
#define LCD_E    0x04  // P2 - Enable
#define LCD_BL   0x08  // P3 - Backlight
#define LCD_D4   0x10  // P4
#define LCD_D5   0x20  // P5
#define LCD_D6   0x40  // P6
#define LCD_D7   0x80  // P7

// HD44780 Commands
#define LCD_CLEARDISPLAY 0x01
#define LCD_RETURNHOME 0x02
#define LCD_ENTRYMODESET 0x04
#define LCD_DISPLAYCONTROL 0x08
#define LCD_CURSORSHIFT 0x10
#define LCD_FUNCTIONSET 0x20
#define LCD_SETCGRAMADDR 0x40
#define LCD_SETDDRAMADDR 0x80

// Flags for display entry mode
#define LCD_ENTRYRIGHT 0x00
#define LCD_ENTRYLEFT 0x02
#define LCD_ENTRYSHIFTINCREMENT 0x01
#define LCD_ENTRYSHIFTDECREMENT 0x00

// Flags for display on/off control
#define LCD_DISPLAYON 0x04
#define LCD_DISPLAYOFF 0x00
#define LCD_CURSORON 0x02
#define LCD_CURSOROFF 0x00
#define LCD_BLINKON 0x01
#define LCD_BLINKOFF 0x00

// Flags for display/cursor shift
#define LCD_DISPLAYMOVE 0x08
#define LCD_CURSORMOVE 0x00
#define LCD_MOVERIGHT 0x04
#define LCD_MOVELEFT 0x00

// Flags for function set
#define LCD_8BITMODE 0x10
#define LCD_4BITMODE 0x00
#define LCD_2LINE 0x08
#define LCD_1LINE 0x00
#define LCD_5x10DOTS 0x04
#define LCD_5x8DOTS 0x00

void debug_i2c_write_byte(uint8_t val) {
    printf("Sending: 0x%02X (Binary: 0b", val);
    for(int i=7; i>=0; i--) {
        printf("%d", (val >> i) & 1);
        if(i == 4) printf(" ");
    }
    printf(")\n");
    
    i2c_write_blocking(i2c0, LCD_ADDR, &val, 1, false);
}

// Write a single byte to the I2C bus
void i2c_write_byte(uint8_t val) {
    // Uncomment for debugging:
    // debug_i2c_write_byte(val);
    i2c_write_blocking(i2c0, LCD_ADDR, &val, 1, false);
}

// NEW: Send a nibble (4 bits) to the LCD
void lcd_send_nibble(uint8_t nibble, uint8_t mode) {
    uint8_t data = LCD_BL;  // Start with backlight on
    
    // Add Register Select bit
    if (mode) data |= LCD_RS;
    
    // Add the 4 data bits in correct positions (P4-P7)
    if (nibble & 0x01) data |= LCD_D4;
    if (nibble & 0x02) data |= LCD_D5;
    if (nibble & 0x04) data |= LCD_D6;
    if (nibble & 0x08) data |= LCD_D7;
    
    // Pulse Enable pin
    i2c_write_byte(data | LCD_E);
    sleep_us(1);
    i2c_write_byte(data & ~LCD_E);
    sleep_us(50);
}

// CORRECTED: Send byte (two nibbles)
void lcd_send_byte(uint8_t byte, uint8_t mode) {
    uint8_t high_nibble = (byte >> 4) & 0x0F;
    uint8_t low_nibble = byte & 0x0F;
    
    lcd_send_nibble(high_nibble, mode);
    lcd_send_nibble(low_nibble, mode);
}

// Clear the screen
void lcd_clear() {
    lcd_send_byte(LCD_CLEARDISPLAY, 0);
    sleep_ms(2);
}

// Return home
void lcd_home() {
    lcd_send_byte(LCD_RETURNHOME, 0);
    sleep_ms(2);
}

// Move cursor to a specific spot (Line 0 or 1)
void lcd_set_cursor(uint8_t line, uint8_t position) {
    uint8_t addr = position & 0x3F;
    if (line == 1) addr |= 0x40;  // Second line starts at 0x40
    lcd_send_byte(LCD_SETDDRAMADDR | addr, 0);
}

// Print a single character
void lcd_char(char val) {
    lcd_send_byte(val, 1);
}

// Print a full text string
void lcd_string(const char *s) {
    while (*s) {
        lcd_char(*s++);
    }
}

// Turn display on/off
void lcd_display(uint8_t state) {
    uint8_t cmd = LCD_DISPLAYCONTROL | (state ? LCD_DISPLAYON : LCD_DISPLAYOFF);
    lcd_send_byte(cmd, 0);
}

// Turn backlight on/off
void lcd_backlight(uint8_t state) {
    // This would need to track state, but most modules just keep it on
    // For now, backlight is always on in our implementation
}

// Scan I2C bus
void i2c_scanner() {
    printf("\nI2C Scanner\n");
    printf("===========\n");
    
    for(int addr = 0x08; addr <= 0x77; addr++) {
        uint8_t data = 0;
        int result = i2c_write_blocking(i2c0, addr, &data, 0, false);
        
        if(result >= 0) {
            printf("Found device at: 0x%02X\n", addr);
        }
    }
    printf("Scan complete.\n\n");
}

// Initialize the LCD
void lcd_init() {
    // Wait for LCD to power up
    sleep_ms(50);
    
    // Initialization sequence for 4-bit mode
    printf("Starting LCD initialization...\n");
    
    // Step 1: Send 0x03 three times (as per HD44780 datasheet)
    lcd_send_nibble(0x03, 0);
    sleep_ms(5);
    lcd_send_nibble(0x03, 0);
    sleep_us(150);
    lcd_send_nibble(0x03, 0);
    sleep_us(150);
    
    // Step 2: Switch to 4-bit mode
    lcd_send_nibble(0x02, 0);
    sleep_us(150);
    
    // Step 3: Function set: 4-bit, 2 lines, 5x8 font
    lcd_send_byte(LCD_FUNCTIONSET | LCD_4BITMODE | LCD_2LINE | LCD_5x8DOTS, 0);
    sleep_us(50);
    
    // Step 4: Display off
    lcd_send_byte(LCD_DISPLAYCONTROL | LCD_DISPLAYOFF, 0);
    sleep_us(50);
    
    // Step 5: Clear display
    lcd_send_byte(LCD_CLEARDISPLAY, 0);
    sleep_ms(2);
    
    // Step 6: Entry mode set: increment, no shift
    lcd_send_byte(LCD_ENTRYMODESET | LCD_ENTRYLEFT, 0);
    sleep_us(50);
    
    // Step 7: Display on, cursor off, blink off
    lcd_send_byte(LCD_DISPLAYCONTROL | LCD_DISPLAYON | LCD_CURSOROFF | LCD_BLINKOFF, 0);
    sleep_us(50);
    
    printf("LCD initialization complete.\n");
}

// Alternative simple initialization (if above doesn't work)
void lcd_init_simple() {
    sleep_ms(50);
    
    // Send initialization commands directly
    uint8_t init_sequence[] = {
        0x33,  // Initialize
        0x32,  // Set to 4-bit mode
        0x28,  // 2 line, 5x8 matrix
        0x0C,  // Display on, cursor off
        0x06,  // Increment cursor
        0x01   // Clear display
    };
    
    for (int i = 0; i < sizeof(init_sequence); i++) {
        lcd_send_byte(init_sequence[i], 0);
        if (i == 5) sleep_ms(2);  // Extra delay for clear
        else sleep_us(50);
    }
}