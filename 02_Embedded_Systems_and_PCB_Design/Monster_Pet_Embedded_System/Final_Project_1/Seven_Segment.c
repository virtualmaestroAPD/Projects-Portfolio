#include "stm32f4xx.h"
#include "stm32f446xx.h"

#include "Seven_Segment.h"

// ===============================
// Global Variables (Default Configuration)
// ===============================
GPIO_TypeDef *CS_PORT    = GPIOA;
uint8_t       CS_PIN     = 4;

GPIO_TypeDef *SCK_PORT   = GPIOB;
uint8_t       SCK_PIN    = 3;

GPIO_TypeDef *MOSI_PORT  = GPIOB;
uint8_t       MOSI_PIN   = 5;

GPIO_TypeDef *BUTTON_PORT = GPIOB;
uint8_t       BUTTON_PIN  = 7;

// ===============================
// Macros
// ===============================
#define BIT(x) (1U << (x))

#define CS_LOW()   (CS_PORT->BSRR = (uint32_t)(BIT(CS_PIN) << 16))  // Drive CS low
#define CS_HIGH()  (CS_PORT->BSRR = BIT(CS_PIN))                    // Drive CS high

#define DEBOUNCE_MS 10

// ===============================
// Segment and Number Encoding
// ===============================
const uint8_t SEGMENTS[] = {
    0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01, 0x80
};

const uint8_t numbers[] = {
    SEGMENTS[0] | SEGMENTS[1] | SEGMENTS[2] | SEGMENTS[3] | SEGMENTS[4] | SEGMENTS[5],      // 0
    SEGMENTS[1] | SEGMENTS[2],                                                                // 1
    SEGMENTS[0] | SEGMENTS[1] | SEGMENTS[3] | SEGMENTS[4] | SEGMENTS[6],                     // 2
    SEGMENTS[0] | SEGMENTS[1] | SEGMENTS[2] | SEGMENTS[3] | SEGMENTS[6],                     // 3
    SEGMENTS[1] | SEGMENTS[2] | SEGMENTS[5] | SEGMENTS[6],                                   // 4
    SEGMENTS[0] | SEGMENTS[2] | SEGMENTS[3] | SEGMENTS[5] | SEGMENTS[6],                     // 5
    SEGMENTS[0] | SEGMENTS[2] | SEGMENTS[3] | SEGMENTS[4] | SEGMENTS[5] | SEGMENTS[6],       // 6
    SEGMENTS[0] | SEGMENTS[1] | SEGMENTS[2],                                                 // 7
    SEGMENTS[0] | SEGMENTS[1] | SEGMENTS[2] | SEGMENTS[3] | SEGMENTS[4] | SEGMENTS[5] | SEGMENTS[6], // 8
    SEGMENTS[0] | SEGMENTS[1] | SEGMENTS[2] | SEGMENTS[3] | SEGMENTS[5] | SEGMENTS[6]        // 9
};

// ===============================
// GPIO Initialization
// ===============================
void GPIO_Init_7S(void)
{
    // Enable Clocks
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;

    // ---- CS (Output) ----
    CS_PORT->MODER &= ~(3U << (CS_PIN * 2));
    CS_PORT->MODER |=  (1U << (CS_PIN * 2));
    CS_PORT->OTYPER &= ~(1U << CS_PIN);
    CS_PORT->OSPEEDR |= (3U << (CS_PIN * 2));
    CS_PORT->PUPDR &= ~(3U << (CS_PIN * 2));
    CS_HIGH();

    // ---- SCK & MOSI (AF5 for SPI1) ----
    SCK_PORT->MODER &= ~(3U << (SCK_PIN * 2));
    SCK_PORT->MODER |=  (2U << (SCK_PIN * 2));
    MOSI_PORT->MODER &= ~(3U << (MOSI_PIN * 2));
    MOSI_PORT->MODER |=  (2U << (MOSI_PIN * 2));

    if (SCK_PIN < 8)
        SCK_PORT->AFR[0] = (SCK_PORT->AFR[0] & ~(0xF << (SCK_PIN * 4))) | (5U << (SCK_PIN * 4));
    else
        SCK_PORT->AFR[1] = (SCK_PORT->AFR[1] & ~(0xF << ((SCK_PIN - 8) * 4))) | (5U << ((SCK_PIN - 8) * 4));

    if (MOSI_PIN < 8)
        MOSI_PORT->AFR[0] = (MOSI_PORT->AFR[0] & ~(0xF << (MOSI_PIN * 4))) | (5U << (MOSI_PIN * 4));
    else
        MOSI_PORT->AFR[1] = (MOSI_PORT->AFR[1] & ~(0xF << ((MOSI_PIN - 8) * 4))) | (5U << ((MOSI_PIN - 8) * 4));

    // ---- BUTTON (Input Pull-up) ----
    BUTTON_PORT->MODER &= ~(3U << (BUTTON_PIN * 2));
    BUTTON_PORT->PUPDR &= ~(3U << (BUTTON_PIN * 2));
    BUTTON_PORT->PUPDR |=  (1U << (BUTTON_PIN * 2)); // Pull-up
}

// ===============================
// SPI1 Initialization
// ===============================
void SPI1_Init_7S(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;

    SPI1->CR1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI;
    SPI1->CR1 |= (2U << SPI_CR1_BR_Pos);   // Baud = fPCLK/8
    SPI1->CR1 &= ~(SPI_CR1_CPOL | SPI_CR1_CPHA);
    SPI1->CR1 |= SPI_CR1_SPE;
}

// ===============================
// MAX7219 Communication
// ===============================
void MAX7219_Send_7S(uint8_t address, uint8_t data)
{
    CS_LOW();
    while (!(SPI1->SR & SPI_SR_TXE));
    *((__IO uint8_t*)&SPI1->DR) = address;

    while (!(SPI1->SR & SPI_SR_TXE));
    *((__IO uint8_t*)&SPI1->DR) = data;

    while (SPI1->SR & SPI_SR_BSY);
    CS_HIGH();
}

// ===============================
// MAX7219 Initialization
// ===============================
void MAX7219_Init_7S(void)
{
    MAX7219_Send_7S(0x09, 0x00);
    MAX7219_Send_7S(0x0A, 0x0F);
    MAX7219_Send_7S(0x0B, 0x07);
    MAX7219_Send_7S(0x0C, 0x01);
    MAX7219_Send_7S(0x0F, 0x00);

    for (int i = 1; i <= 8; i++)
        MAX7219_Send_7S(i, 0x00);
}
