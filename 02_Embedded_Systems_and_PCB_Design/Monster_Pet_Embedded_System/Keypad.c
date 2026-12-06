#include "Keypad.h"
#include "delay.h"
#include <stdlib.h>
#include <stdio.h>

// ===============================
// Global GPIO Configuration (Defaults)
// ===============================
GPIO_TypeDef *KEYPAD_PORT = GPIOC;
uint8_t ROW_START_PIN = 2;
uint8_t ROW_END_PIN   = 5;
uint8_t COL_START_PIN = 6;
uint8_t COL_END_PIN   = 8;

GPIO_TypeDef *I2C1_PORT = GPIOB;
uint8_t I2C1_SCL_PIN = 8;
uint8_t I2C1_SDA_PIN = 9;

// ===============================
// Keypad Layout (1–9, *, 0, #)
// ===============================
char keypad[] = {'1','2','3','4','5','6','7','8','9','*','0','#'};
uint8_t last_key = 0;

// ===============================
// Keypad Initialization
// ===============================
void Keypad_Init(void)
{
    // Enable clock for keypad port
    if (KEYPAD_PORT == GPIOA) RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    else if (KEYPAD_PORT == GPIOB) RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    else if (KEYPAD_PORT == GPIOC) RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    else if (KEYPAD_PORT == GPIOD) RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;

    // ---- ROWS: Inputs with Pull-ups ----
    for (uint8_t pin = ROW_START_PIN; pin <= ROW_END_PIN; pin++) {
        KEYPAD_PORT->MODER &= ~(3U << (pin * 2));
        KEYPAD_PORT->PUPDR &= ~(3U << (pin * 2));
        KEYPAD_PORT->PUPDR |=  (1U << (pin * 2)); // Pull-up
    }

    // ---- COLUMNS: Outputs Open-Drain ----
    for (uint8_t pin = COL_START_PIN; pin <= COL_END_PIN; pin++) {
        KEYPAD_PORT->MODER &= ~(3U << (pin * 2));
        KEYPAD_PORT->MODER |=  (1U << (pin * 2)); // Output
        KEYPAD_PORT->OTYPER |=  (1U << pin);      // Open-drain
        KEYPAD_PORT->ODR    |=  (1U << pin);      // Default high
    }
}

// ===============================
// Keypad Scan Function
// ===============================
uint8_t Keypad_Scan(void)
{
    uint8_t col, row, num = 0;

    for (col = 0; col < 3; col++) {
        // Set all columns high, then pull one low
        for (uint8_t pin = COL_START_PIN; pin <= COL_END_PIN; pin++)
            KEYPAD_PORT->ODR |= (1U << pin);

        KEYPAD_PORT->ODR &= ~(1U << (COL_START_PIN + col));
        delay_ms(1);

        // Read rows
        row = (KEYPAD_PORT->IDR >> ROW_START_PIN) & 0x0F;
        if (row != 0x0F) {
            delay_ms(2);
            row = (KEYPAD_PORT->IDR >> ROW_START_PIN) & 0x0F;
            if (row != 0x0F) {
                if (row == 0b1110) num = col + 1;
                if (row == 0b1101) num = col + 4;
                if (row == 0b1011) num = col + 7;
                if (row == 0b0111) num = col + 10;
            }
        }
    }

    return num;
}

// ===============================
// I2C1 Setup
// ===============================
void I2C1_setup_KP(void)
{
    // Enable Clocks
    if (I2C1_PORT == GPIOA) RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    else if (I2C1_PORT == GPIOB) RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    else if (I2C1_PORT == GPIOC) RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;

    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    // Configure Alternate Function (AF4)
    I2C1_PORT->MODER &= ~((3U << (I2C1_SCL_PIN * 2)) | (3U << (I2C1_SDA_PIN * 2)));
    I2C1_PORT->MODER |=  (2U << (I2C1_SCL_PIN * 2)) | (2U << (I2C1_SDA_PIN * 2));
    I2C1_PORT->OTYPER |= (1U << I2C1_SCL_PIN) | (1U << I2C1_SDA_PIN);
    I2C1_PORT->PUPDR &= ~((3U << (I2C1_SCL_PIN * 2)) | (3U << (I2C1_SDA_PIN * 2)));

    if (I2C1_SCL_PIN < 8)
        I2C1_PORT->AFR[0] |= (4U << (I2C1_SCL_PIN * 4));
    else
        I2C1_PORT->AFR[1] |= (4U << ((I2C1_SCL_PIN - 8) * 4));

    if (I2C1_SDA_PIN < 8)
        I2C1_PORT->AFR[0] |= (4U << (I2C1_SDA_PIN * 4));
    else
        I2C1_PORT->AFR[1] |= (4U << ((I2C1_SDA_PIN - 8) * 4));

    // I2C Config
    I2C1->CR1 = I2C_CR1_SWRST;
    I2C1->CR1 = 0;
    I2C1->CR2 = 16;
    I2C1->CCR = 80;
    I2C1->TRISE = 17;
    I2C1->CR1 |= I2C_CR1_PE;
}

// ===============================
// I2C Write / Read Functions
// ===============================
int I2C1_bytewrite_KP(char saddr, char maddr, char data)
{
    volatile int tmp;
    I2C_WAIT(!(I2C1->SR2 & I2C_SR2_BUSY));
    I2C1->CR1 |= I2C_CR1_START; I2C_WAIT(I2C1->SR1 & I2C_SR1_SB);
    I2C1->DR = saddr << 1; I2C_WAIT(I2C1->SR1 & I2C_SR1_ADDR); tmp = I2C1->SR2;
    I2C_WAIT(I2C1->SR1 & I2C_SR1_TXE); I2C1->DR = maddr;
    I2C_WAIT(I2C1->SR1 & I2C_SR1_TXE); I2C1->DR = data;
    I2C_WAIT(I2C1->SR1 & I2C_SR1_BTF); I2C1->CR1 |= I2C_CR1_STOP;
    return 0;
}

int I2C1_byteRead_KP(char saddr, char maddr, char *data)
{
    volatile int tmp;

    I2C1->CR1 |= I2C_CR1_START; I2C_WAIT(I2C1->SR1 & I2C_SR1_SB);
    I2C1->DR = saddr << 1; I2C_WAIT(I2C1->SR1 & I2C_SR1_ADDR); tmp = I2C1->SR2;
    I2C1->DR = maddr; I2C_WAIT(I2C1->SR1 & I2C_SR1_TXE);

    I2C1->CR1 |= I2C_CR1_START; I2C_WAIT(I2C1->SR1 & I2C_SR1_SB);
    I2C1->DR = (saddr << 1) | 1; I2C_WAIT(I2C1->SR1 & I2C_SR1_ADDR); tmp = I2C1->SR2;

    I2C1->CR1 &= ~I2C_CR1_ACK;
    I2C1->CR1 |= I2C_CR1_STOP;

    while(!(I2C1->SR1 & I2C_SR1_RXNE));
    *data = I2C1->DR;

    return 0;
}
