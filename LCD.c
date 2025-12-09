/**
 * main.c - Minimal I2C LCD Test (Class Syntax)
 * For STM32F401CCU6 (Black Pill)
 *
 * IMPORTANT: This code uses the I2C pins specified in your class example.
 *
 * Connections:
 * - STM32 PB6 -> LCD SCL
 * - STM32 PB7 -> LCD SDA
 * - STM32 5V  -> LCD VCC
 * - STM32 GND -> LCD GND
 */

#include "stm32f4xx.h"

// I2C address of PCF8574 (8-bit write address: 0x27 << 1 = 0x4E)
#define PCF8574_ADDR 0x4E

// --------------------------------------------------------------------
// Simple delay (software busy-wait)
// --------------------------------------------------------------------
void delay_ms(uint32_t ms) {
    for(uint32_t i = 0; i < ms * 8000; i++) {
        __NOP();
    }
}

// --------------------------------------------------------------------
// I2C1 Initialization (PB6 = SCL, PB7 = SDA)
// --------------------------------------------------------------------
void I2C1_Init(void) {
    RCC->AHB1ENR |= (1<<1);   // Enable GPIOB clock
    RCC->APB1ENR |= (1<<21);  // Enable I2C1 clock

    // Configure PB6, PB7 as AF4 (I2C1), open-drain, high speed, pull-up
    GPIOB->MODER &= ~((3U<<12)|(3U<<14));
    GPIOB->MODER |=  ((2U<<12)|(2U<<14));
    GPIOB->OTYPER |= ((1U<<6)|(1U<<7));
    GPIOB->OSPEEDR |= ((3U<<12)|(3U<<14));
    GPIOB->PUPDR   |= ((1U<<12)|(1U<<14));
    GPIOB->AFR[0]  |= ((4U<<24) | (4U<<28));

    // Reset I2C1
    I2C1->CR1 |= (1<<15);
    I2C1->CR1 &= ~(1<<15);

    // Configure I2C timing for PCLK1 = 16 MHz, Standard Mode (100 kHz)
    I2C1->CR2   = 16;   // APB1 clock = 16 MHz
    I2C1->CCR   = 80;   // 100 kHz SCL
    I2C1->TRISE = 17;   // Max rise time

    I2C1->CR1 |= (1<<0); // Enable I2C1
}

// --------------------------------------------------------------------
// I2C Write: send one data byte to given 8-bit device address
// --------------------------------------------------------------------
void I2C1_Write(uint8_t addr, uint8_t data) {
    while(I2C1->SR2 & (1<<1));     // Wait until bus not busy
    I2C1->CR1 |= (1<<8);           // Generate START
    while(!(I2C1->SR1 & (1<<0)));  // Wait for SB flag

    I2C1->DR = addr;               // Send address (with write bit)
    while(!(I2C1->SR1 & (1<<1)));  // Wait for ADDR flag
    (void)I2C1->SR2;               // Clear ADDR flag

    while(!(I2C1->SR1 & (1<<7)));  // Wait for TXE (Transmit buffer empty)
    I2C1->DR = data;               // Send data

    while(!(I2C1->SR1 & (1<<2)));  // Wait for BTF (Byte transfer finished)
    I2C1->CR1 |= (1<<9);           // Generate STOP
}

// --------------------------------------------------------------------
// LCD driver functions (HD44780 over PCF8574, 4-bit mode)
// --------------------------------------------------------------------
void LCD_SendCmd(uint8_t cmd) {
    uint8_t high = (cmd & 0xF0);
    uint8_t low  = ((cmd << 4) & 0xF0);

    // Send high nibble
    I2C1_Write(PCF8574_ADDR, high | 0x0C); // EN=1, RS=0, Backlight=1
    delay_ms(1);
    I2C1_Write(PCF8574_ADDR, high | 0x08); // EN=0, RS=0, Backlight=1

    // Send low nibble
    I2C1_Write(PCF8574_ADDR, low | 0x0C);  // EN=1, RS=0, Backlight=1
    delay_ms(1);
    I2C1_Write(PCF8574_ADDR, low | 0x08);  // EN=0, RS=0, Backlight=1
}

void LCD_SendData(uint8_t data) {
    uint8_t high = (data & 0xF0);
    uint8_t low  = ((data << 4) & 0xF0);

    // Send high nibble
    I2C1_Write(PCF8574_ADDR, high | 0x0D); // EN=1, RS=1, Backlight=1
    delay_ms(1);
    I2C1_Write(PCF8574_ADDR, high | 0x09); // EN=0, RS=1, Backlight=1

    // Send low nibble
    I2C1_Write(PCF8574_ADDR, low | 0x0D);  // EN=1, RS=1, Backlight=1
    delay_ms(1);
    I2C1_Write(PCF8574_ADDR, low | 0x09);  // EN=0, RS=1, Backlight=1
}

void LCD_Init(void) {
    delay_ms(50);       // LCD power-up delay
    LCD_SendCmd(0x33);  // Initialization sequence
    LCD_SendCmd(0x32);  // Set to 4-bit mode
    LCD_SendCmd(0x28);  // 2-line, 5x7 font
    LCD_SendCmd(0x0C);  // Display ON, cursor OFF
    LCD_SendCmd(0x06);  // Auto-increment cursor
    LCD_SendCmd(0x01);  // Clear display
    delay_ms(5);        // Wait for clear to complete
}

void LCD_SetCursor(uint8_t row, uint8_t col) {
    uint8_t addr = (row == 0 ? 0x80 : 0xC0) + col;
    LCD_SendCmd(addr);
}

void LCD_Print(char *str) {
    while(*str) {
        LCD_SendData(*str++);
    }
}

// --------------------------------------------------------------------
// MAIN PROGRAM
// --------------------------------------------------------------------
int main(void) {
    // 1. Initialize hardware
    I2C1_Init();
    LCD_Init();

    // 2. Print a message to the screen
    LCD_SetCursor(0, 0);
    LCD_Print("Hello World!");

    LCD_SetCursor(1, 0);
    LCD_Print("LCD Test OK");

    // 3. Loop forever
    while (1) {
        // Do nothing
    }
}