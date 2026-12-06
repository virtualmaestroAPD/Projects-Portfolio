#ifndef GPIO_H
#define GPIO_H

#include "stm32f4xx.h"
#include "uart.h"


void GPIO_Init_RE(void);
void EXTI9_5_IRQHandler(void);

#endif
