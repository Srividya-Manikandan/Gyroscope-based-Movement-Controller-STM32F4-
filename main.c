#include "stm32f4xx.h"
#include <stdio.h>
#include <stdint.h>

#define LCD_ADDR 0x27
#define MPU_ADDR 0x68

#define LCD_BACKLIGHT 0x08
#define LCD_EN 0x04
#define LCD_RS 0x01

volatile int16_t ax, ay, az;

// ---------------- Delay ----------------
void delay_ms(uint32_t ms){
    for(uint32_t i=0;i<ms*8000;i++) __NOP();
}

// ---------------- I2C Timeout helpers ----------------
int I2C_WaitFlagSet(I2C_TypeDef *I2Cx, uint32_t flag){
    uint32_t timeout = 100000;
    while(!(I2Cx->SR1 & flag) && timeout--) __NOP();
    return (timeout != 0);
}

// ---------------- I2C1 for LCD ----------------
void I2C1_Init(void){
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    GPIOB->MODER &= ~((3U<<(6*2))|(3U<<(7*2)));
    GPIOB->MODER |=  ((2U<<(6*2))|(2U<<(7*2)));
    GPIOB->OTYPER |= (1U<<6)|(1U<<7);
    GPIOB->AFR[0] |= (4U<<(6*4))|(4U<<(7*4));

    I2C1->CR2 = 42;
    I2C1->CCR = 210;
    I2C1->TRISE = 43;
    I2C1->CR1 |= I2C_CR1_PE;
}

// ---------------- I2C2 for MPU6050 ----------------
void I2C2_Init(void){
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C2EN;

    // PB10 AF4 SCL, PB3 AF9 SDA
    GPIOB->MODER &= ~((3U<<(10*2))|(3U<<(3*2)));
    GPIOB->MODER |=  ((2U<<(10*2))|(2U<<(3*2)));
    GPIOB->OTYPER |= (1U<<10)|(1U<<3);
    GPIOB->AFR[1] |= (4U<<((10-8)*4));
    GPIOB->AFR[0] |= (9U<<(3*4));

    I2C2->CR2 = 42;
    I2C2->CCR = 210;
    I2C2->TRISE = 43;
    I2C2->CR1 |= I2C_CR1_PE;
}

// ---------------- I2C Low-Level ----------------
int I2C_Start(I2C_TypeDef *I2Cx, uint8_t addr, uint8_t dir){
    I2Cx->CR1 |= I2C_CR1_START;
    if(!I2C_WaitFlagSet(I2Cx, I2C_SR1_SB)) return 0;
    I2Cx->DR = (addr<<1)|dir;
    if(!I2C_WaitFlagSet(I2Cx, I2C_SR1_ADDR)) return 0;
    (void)I2Cx->SR2;
    return 1;
}

void I2C_Stop(I2C_TypeDef *I2Cx){
    I2Cx->CR1 |= I2C_CR1_STOP;
}

int I2C_Write(I2C_TypeDef *I2Cx, uint8_t data){
    I2Cx->DR = data;
    if(!I2C_WaitFlagSet(I2Cx, I2C_SR1_TXE)) return 0;
    if(!I2C_WaitFlagSet(I2Cx, I2C_SR1_BTF)) return 0;
    return 1;
}

uint8_t I2C_Read(I2C_TypeDef *I2Cx, int ack){
    if(ack) I2Cx->CR1 |= I2C_CR1_ACK;
    else I2Cx->CR1 &= ~I2C_CR1_ACK;
    if(!I2C_WaitFlagSet(I2Cx, I2C_SR1_RXNE)) return 0xFF;
    return I2Cx->DR;
}

// ---------------- LCD ----------------
void LCD_Send(uint8_t data){
    I2C_Start(I2C1, LCD_ADDR, 0);
    I2C_Write(I2C1, data|LCD_BACKLIGHT);
    I2C_Stop(I2C1);
}

void LCD_data(uint8_t data){
    uint8_t high=data &0xF0;
    uint8_t low=(data<<4)&0xF0;
    LCD_Send(high|LCD_EN);
    LCD_Send(high);
    LCD_Send(low|LCD_EN);
    LCD_Send(low);
    delay_ms(2);
}

void LCD_Data(uint8_t data){
    uint8_t high=data &0xF0;
    uint8_t low=(data<<4)&0xF0;
    LCD_Send(high|LCD_RS|LCD_EN);
    LCD_Send(high|LCD_RS);
    LCD_Send(low|LCD_RS|LCD_EN);
    LCD_Send(low|LCD_RS);
}

void LCD_Init(void){
    delay_ms(50);
    LCD_data(0x33);
    LCD_data(0x32);
    LCD_data(0x28);
    LCD_data(0x0C);
    LCD_data(0x06);
    LCD_data(0x01);
    delay_ms(5);
}

void LCD_Print(char *str){
    while(*str) LCD_Data(*str++);
}

void LCD_SetCursor(uint8_t row,uint8_t col){
    uint8_t addr=(row==0)?0x80+col:0xC0+col;
    LCD_data(addr);
}

// ---------------- MPU6050 ----------------
int MPU_Write(uint8_t reg,uint8_t data){
    if(!I2C_Start(I2C2, MPU_ADDR, 0)) return 0;
    if(!I2C_Write(I2C2, reg)) { I2C_Stop(I2C2); return 0; }
    if(!I2C_Write(I2C2, data)) { I2C_Stop(I2C2); return 0; }
    I2C_Stop(I2C2);
    return 1;
}

int MPU_ReadMulti(uint8_t reg,uint8_t *data,uint8_t len){
    if(!I2C_Start(I2C2, MPU_ADDR, 0)) return 0;
    if(!I2C_Write(I2C2, reg)) { I2C_Stop(I2C2); return 0; }
    if(!I2C_Start(I2C2, MPU_ADDR, 1)) return 0;
    for(uint8_t i=0;i<len;i++){
        data[i]=I2C_Read(I2C2,i<(len-1));
    }
    I2C_Stop(I2C2);
    return 1;
}

void MPU_Init(void){
    MPU_Write(0x6B,0x00); // Wake up
    delay_ms(50);
}

// ---------------- ADC (Potentiometer) ----------------
volatile uint16_t adcData;

void ADC1_Init(void){
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    // PA0 analog mode
    GPIOA->MODER &= ~(3U << 0);
    GPIOA->MODER |=  (3U << 0);

    // ADC prescaler
    ADC->CCR &= ~(0x3 <<16); 

    // reset CR1/CR2
    ADC1->CR1 = 0;
    ADC1->CR2 = 0;

    ADC1->SQR3 &= ~(0x1F<<0); // channel 0
    ADC1->SQR1 &= ~(0xF<<20); // 1 conversion

    ADC1->CR2 |= 1;            // ADC ON
    while(!(ADC1->CR2 & 1)){}  // wait ready
}

uint16_t ADC_Read(void){
    ADC1->CR2 |= (1<<30);       // start conversion
    while(!(ADC1->SR & (1<<1))){} // wait EOC
    adcData = ADC1->DR & 0x0FFF;  // 12-bit result
    return adcData;
}
		
		


// ---------------- GPIO for LEDs ----------------
void LED_Init(void){
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    GPIOC->MODER |= (1U<<(13*2)) | (1U<<(14*2)); // PC13, PC14 output
}

void LED_ON(uint8_t pin){ GPIOC->BSRR = (1U<<pin); }
void LED_OFF(uint8_t pin){ GPIOC->BSRR = (1U<<(pin+16)); }


// ---------------- MAIN ----------------
int main(void){
    char buf[16];
    uint8_t raw[6];
  //  uint16_t pot_val;
    float ax_g;
	float ay_g;

    I2C1_Init();
    I2C2_Init();
    ADC1_Init();
    LED_Init();
    LCD_Init();

    LCD_Print("LCD Ready");
    delay_ms(500);

    MPU_Init();
    LCD_data(0x01);
    LCD_Print("MPU Ready");
    delay_ms(500);

    while(1){
   // pot_val = ADC_Read();

    if(MPU_ReadMulti(0x3B, raw, 6)){
        ax = (raw[0]<<8)|raw[1];
        ay = (raw[2]<<8)|raw[3];
        az = (raw[4]<<8)|raw[5];
        ax_g = ax / 1638.0f;
        ay_g = ay / 1638.0f;

        LCD_data(0x01);
        sprintf(buf,"X:%d Y:%d",ax/1638,ay/1638);
        LCD_SetCursor(0,0);
        LCD_Print(buf);

        sprintf(buf,"Z:%d",az/1638);
        LCD_SetCursor(1,0);
        LCD_Print(buf);

        // ---- Main Logic ----
        if(ADC_Read() > 1200){
            // LED2 (PC14) is active
            if(ax_g > 5) LED_ON(14);
            else if(ax_g < -5) LED_OFF(14);

            // Blink based on Y-axis
            if(ay_g > 7){           // Blink fast
                LED_ON(14);
               delay_ms(50);
                LED_OFF(14);
							 delay_ms(50);
                
            } 
            else if(ay_g < -7){     // Blink slow
                LED_ON(14);
               delay_ms(200);
                LED_OFF(14);
                delay_ms(200);
            }

            LED_ON(13);  // ensure PC13 off
        } 
        else {
            // LED1 (PC13) is active (reverse logic)
            if(ax_g > 5) GPIOC->BSRR = (1U<<(13+16));   // ON -> LOW
            else if(ax_g < -5) GPIOC->BSRR = (1U<<13);  // OFF -> HIGH

            // Blink based on Y-axis
            if(ay_g > 7){           // Blink fast
                GPIOC->BSRR = (1U<<(13+16)); // ON
                delay_ms(50);
                GPIOC->BSRR = (1U<<13);      // OFF
               delay_ms(50);
            } 
            else if(ay_g < -7){     // Blink slow
                GPIOC->BSRR = (1U<<(13+16)); // ON
                delay_ms(200);
                GPIOC->BSRR = (1U<<13);      // OFF
                delay_ms(200);
            }

            LED_OFF(14);
        }
    } else {
        LCD_data(0x01);
        LCD_Print("MPU Error");
    }

    delay_ms(100);
}
}