#ifndef SEVEN_SEGMENT_H
#define SEVEN_SEGMENT_H

#include "stm32f4xx.h"
#include "stm32f446xx.h"

#include <stdint.h>

// ===============================
// Global Pin and Port Configuration
// ===============================
extern GPIO_TypeDef *CS_PORT;   // Chip Select Port
extern uint8_t CS_PIN;          // Chip Select Pin Number

extern GPIO_TypeDef *SCK_PORT;  // SPI Clock Port
extern uint8_t SCK_PIN;         // SPI Clock Pin Number

extern GPIO_TypeDef *MOSI_PORT; // SPI MOSI Port
extern uint8_t MOSI_PIN;        // SPI MOSI Pin Number

extern GPIO_TypeDef *BUTTON_PORT; // Button Port
extern uint8_t BUTTON_PIN;        // Button Pin Number

// ===============================
// Function Prototypes
// ===============================
void SPI1_Init_7S(void);
void GPIO_Init_7S(void);

void MAX7219_Send_7S(uint8_t address, uint8_t data);
void MAX7219_Init_7S(void);

#endif
