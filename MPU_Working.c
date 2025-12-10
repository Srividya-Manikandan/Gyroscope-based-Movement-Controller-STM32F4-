/**
 * main.c - MPU6050 Test for Debugger Watch
 * For STM32F401CCU6 (Black Pill)
 *
 * Reads raw accelerometer data (X, Y, Z) from the MPU6050
 * and stores them in global variables for live viewing in a debugger.
 *
 * Connections:
 * - STM32 PB6 -> MPU6050 SCL
 * - STM32 PB7 -> MPU6050 SDA
 * - STM32 5V  -> MPU6050 VCC
 * - STM32 GND -> MPU6050 GND
 */

#include "stm32f4xx.h"
#include <stdint.h>

/* I2C Addresses & Registers */
#define MPU6050_ADDR      0xD0 // 8-bit write address (0x68 << 1)
#define MPU_PWR_MGMT1_REG 0x6B
#define MPU_ACCEL_XOUT_H  0x3B

/* --- Global variables for the debugger to watch --- */
// 'volatile' tells the compiler not to optimize these variables away
volatile int16_t ax_raw, ay_raw, az_raw;


/* --- Required Driver Functions --- */

void delay_ms(uint32_t ms) {
    for(uint32_t i = 0; i < ms * 8000; i++) { __NOP(); }
}

void I2C1_Init(void) {
    RCC->AHB1ENR |= (1<<1);
    RCC->APB1ENR |= (1<<21);
    GPIOB->MODER &= ~((3U<<12)|(3U<<14));
    GPIOB->MODER |= ((2U<<12)|(2U<<14));
    GPIOB->OTYPER |= ((1U<<6)|(1U<<7));
    GPIOB->OSPEEDR |= ((3U<<12)|(3U<<14));
    GPIOB->PUPDR |= ((1U<<12)|(1U<<14));
    GPIOB->AFR[0] |= ((4U<<24) | (4U<<28));
    I2C1->CR1 |= (1<<15);
    I2C1->CR1 &= ~(1<<15);
    I2C1->CR2 = 16;
    I2C1->CCR = 80;
    I2C1->TRISE = 17;
    I2C1->CR1 |= (1<<0);
}

void I2C1_Write(uint8_t addr, uint8_t reg, uint8_t data) {
    while(I2C1->SR2 & (1<<1));
    I2C1->CR1 |= (1<<8);
    while(!(I2C1->SR1 & (1<<0)));
    I2C1->DR = addr;
    while(!(I2C1->SR1 & (1<<1)));
    (void)I2C1->SR2;
    while(!(I2C1->SR1 & (1<<7)));
    I2C1->DR = reg;
    while(!(I2C1->SR1 & (1<<7)));
    I2C1->DR = data;
    while(!(I2C1->SR1 & (1<<2)));
    I2C1->CR1 |= (1<<9);
}

void I2C1_Read_Multi(uint8_t dev_addr, uint8_t reg_addr, uint8_t* buffer, uint8_t count) {
    while (I2C1->SR2 & I2C_SR2_BUSY);
    I2C1->CR1 |= I2C_CR1_START;
    while (!(I2C1->SR1 & I2C_SR1_SB));
    I2C1->DR = dev_addr;
    while (!(I2C1->SR1 & I2C_SR1_ADDR));
    (void)I2C1->SR2;
    I2C1->DR = reg_addr;
    while (!(I2C1->SR1 & I2C_SR1_TXE));
    I2C1->CR1 |= I2C_CR1_START;
    while (!(I2C1->SR1 & I2C_SR1_SB));
    I2C1->DR = dev_addr | 1;
    while (!(I2C1->SR1 & I2C_SR1_ADDR));
    (void)I2C1->SR2;
    I2C1->CR1 |= I2C_CR1_ACK;
    for (uint8_t i = 0; i < count; i++) {
        if (i == count - 1) {
            I2C1->CR1 &= ~I2C_CR1_ACK;
        }
        while (!(I2C1->SR1 & I2C_SR1_RXNE));
        buffer[i] = I2C1->DR;
    }
    I2C1->CR1 |= I2C_CR1_STOP;
}

void MPU6050_Init(void) {
    delay_ms(100);
    // Wake up the MPU6050 by writing 0 to the Power Management register
    I2C1_Write(MPU6050_ADDR, MPU_PWR_MGMT1_REG, 0x00);
}


/* --- Main Program --- */
int main(void) {
    uint8_t data_buf[6];

    // 1. Initialize I2C and MPU6050
    I2C1_Init();
    MPU6050_Init();

    while (1) {
        // 2. Read 6 bytes of accelerometer data
        I2C1_Read_Multi(MPU6050_ADDR, MPU_ACCEL_XOUT_H, data_buf, 6);

        // 3. Combine bytes and update global variables for the debugger
        ax_raw = (int16_t)((data_buf[0] << 8) | data_buf[1]);
        ay_raw = (int16_t)((data_buf[2] << 8) | data_buf[3]);
        az_raw = (int16_t)((data_buf[4] << 8) | data_buf[5]);

        delay_ms(100); // Loop delay
    }
}
MPU working