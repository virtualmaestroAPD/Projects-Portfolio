#ifndef I2C_H
#define I2C_H

#include "stm32f4xx.h"
#include <stdint.h>

void I2C1_Init_100k(void);
int  I2C1_ReadReg (uint8_t dev7b, uint8_t reg, uint8_t *data);
int  I2C1_WriteReg(uint8_t dev7b, uint8_t reg, uint8_t data);

#endif
