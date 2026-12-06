#ifndef KEYPAD_H
#define KEYPAD_H

#include "stm32f446xx.h"   // or stm32f4xx.h if using a generic header
#include <stdint.h>

// ===============================
// Global GPIO Configuration
// ===============================

// Keypad ports and pin ranges
extern GPIO_TypeDef *KEYPAD_PORT;   // Default: GPIOC
extern uint8_t ROW_START_PIN;       // Default: 2
extern uint8_t ROW_END_PIN;         // Default: 5
extern uint8_t COL_START_PIN;       // Default: 6
extern uint8_t COL_END_PIN;         // Default: 8

// I2C1 configuration (SCL/SDA)
extern GPIO_TypeDef *I2C1_PORT;     // Default: GPIOB
extern uint8_t I2C1_SCL_PIN;        // Default: 8
extern uint8_t I2C1_SDA_PIN;        // Default: 9

// ===============================
// I2C Helper Macros
// ===============================
#define I2C_TIMEOUT 100000
#define I2C_WAIT(cond) \
    do { int __timeout = I2C_TIMEOUT; while(!(cond)) { if(--__timeout == 0) return -1; } } while(0)
#define DS3231_ADDR 0x68

// ===============================
// Function Prototypes
// ===============================
void Keypad_Init(void);
uint8_t Keypad_Scan(void);
uint8_t Keypad_ReadNumber(uint8_t maxDigits);

// I2C (for DS3231 RTC)
void I2C1_setup_KP(void);
int I2C1_byteRead_KP(char saddr, char maddr, char *data);
int I2C1_bytewrite_KP(char saddr, char maddr, char data);

// Decimal <-> BCD conversion
static inline uint8_t dec2bcd(uint8_t val) { return ((val / 10) << 4) | (val % 10); }
static inline uint8_t bcd2dec(uint8_t val) { return ((val >> 4) * 10) + (val & 0x0F); }

#endif
