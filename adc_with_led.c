/**
 * main.c - Potentiometer ADC to LED Control
 * For STM32F401CCU6 (Black Pill)
 *
 * Reads analog value from PA0 (Potentiometer) and controls
 * two LEDs on PC13 (inverse logic) and PC14 (standard logic).
 */

#include "stm32f4xx.h"
#include <stdint.h>

/* --- Global variable for the debugger to watch --- */
volatile uint16_t pot_value;


/* --- Driver Function Prototypes --- */
void delay_ms(uint32_t ms);
void LED_Init(void);
void LED_ON(uint8_t pin);
void LED_OFF(uint8_t pin);
void ADC1_Init(void);
uint16_t ADC_Read(void);


/* --- LED Driver Functions (GPIOC) --- */
void LED_Init(void) {
    // 1. Enable GPIOC clock
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;

    // 2. Configure PC13 and PC14 as General Purpose Output Mode (01)
    GPIOC->MODER &= ~((3U << (13 * 2)) | (3U << (14 * 2))); // Clear bits
    GPIOC->MODER |= (1U << (13 * 2)) | (1U << (14 * 2));   // Set as Output (01)
}

/** Sets the specified pin HIGH (turns standard LED OFF/inverse LED ON) */
void LED_ON(uint8_t pin) {
    // BSRR bit set register: writing 1 to the low half (bits 0-15) sets the pin HIGH.
    GPIOC->BSRR = (1U << pin);
}

/** Sets the specified pin LOW (turns standard LED ON/inverse LED OFF) */
void LED_OFF(uint8_t pin) {
    // BSRR bit reset register: writing 1 to the high half (bits 16-31) resets the pin LOW.
    GPIOC->BSRR = (1U << (pin + 16));
}


/* --- ADC Driver Functions (GPIOA) --- */
void ADC1_Init(void) {
    // 1. Enable clocks for GPIOA and ADC1
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    // 2. Configure PA0 in analog mode (11)
    GPIOA->MODER |= (3U << 0);

    // 3. Configure ADC settings
    ADC1->SQR3 = 0;          // Select channel 0 (PA0) as the 1st conversion
    ADC1->SQR1 = 0;          // Set sequence length to 1
    ADC1->CR2 |= ADC_CR2_ADON; // Turn on the ADC
    delay_ms(10);
}

uint16_t ADC_Read(void) {
    // Start conversion
    ADC1->CR2 |= ADC_CR2_SWSTART;

    // Wait for EOC (End of Conversion)
    while (!(ADC1->SR & ADC_SR_EOC));

    // Read and return the 12-bit result
    return (uint16_t)ADC1->DR;
}


/* --- Utility Function --- */
void delay_ms(uint32_t ms) {
    // Basic busy-wait delay
    for(uint32_t i = 0; i < ms * 8000; i++) { __NOP(); }
}


/* --- Main Program --- */
int main(void) {
    // 1. Initialize all peripherals
    LED_Init();
    ADC1_Init();

    while (1) {
        // Read the analog value (0-4095)
        pot_value = ADC_Read();

        // --- Conditional Logic ---
        if (pot_value > 1200) {
            // High Potentiometer Value (> 1200)

            // PC13 (Inverse Logic) should glow -> Set pin LOW
            LED_OFF(13);

            // PC14 (Standard Logic) should be OFF
            LED_OFF(14);


        } else {
            // Low Potentiometer Value (<= 1200)

            // PC13 (Inverse Logic) should be OFF -> Set pin HIGH
            LED_ON(13);

            // PC14 (Standard Logic) should glow -> Set pin LOW
            LED_ON(14);
        }

        // This delay is needed to slow the loop down and make the visual effect clear
        delay_ms(100);
    }
}
