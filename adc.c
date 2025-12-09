/**
 * main.c - Potentiometer ADC Test for Debugger Watch
 * For STM32F401CCU6 (Black Pill)
 *
 * Reads the analog value from a potentiometer connected to PA0.
 * The 12-bit digital value (0-4095) is stored in a global
 * variable for live viewing in a debugger.
 *
 * Potentiometer Wiring:
 * - One outer pin -> 3.3V
 * - Middle pin (wiper) -> STM32 PA0
 * - Other outer pin -> GND
 */

#include "stm32f4xx.h"
#include <stdint.h>

/* --- Global variable for the debugger to watch --- */
// 'volatile' prevents the compiler from optimizing this variable away
volatile uint16_t pot_value;


/* --- Required Driver Functions --- */

void delay_ms(uint32_t ms) {
    for(uint32_t i = 0; i < ms * 8000; i++) { __NOP(); }
}

void ADC1_Init(void) {
    // 1. Enable clocks for GPIOA and ADC1
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN; // Enable GPIOA clock
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;  // Enable ADC1 clock

    // 2. Configure PA0 in analog mode
    // Set bits 0 and 1 of GPIOA_MODER to 11 for analog mode
    GPIOA->MODER |= (3U << 0);

    // 3. Configure ADC settings
    ADC1->SQR3 = 0;      // Select channel 0 (PA0) as the first conversion
    ADC1->SQR1 = 0;      // Set sequence length to 1
    ADC1->CR2 |= ADC_CR2_ADON; // Turn on the ADC
    delay_ms(10);        // Wait for ADC to stabilize
}


/* --- Main Program --- */
int main(void) {
    // 1. Initialize the ADC
    ADC1_Init();

    while (1) {
        // 2. Start a new ADC conversion
        ADC1->CR2 |= ADC_CR2_SWSTART;

        // 3. Wait for the conversion to complete
        // The EOC (End of Conversion) flag will be set by hardware
        while (!(ADC1->SR & ADC_SR_EOC));

        // 4. Read the converted value and store it in our global variable
        pot_value = (uint16_t)ADC1->DR;

        delay_ms(100); // A small delay for the loop
    }
}
