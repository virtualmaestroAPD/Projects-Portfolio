#ifndef WATCHDOG_H
#define WATCHDOG_H

#include "stm32f4xx.h"
#include <stdint.h>

#define BIT(x) (1U << (x))

// ===============================
// Function Prototypes
// ===============================
static void GPIO_Init_W(void);
static void TIM2_Init_W(void);
static void IWDG_Init_W(void);
void EXTI9_5_IRQHandler(void);
void TIM2_IRQHandler(void);
//void Countdown(uint16_t x, uint16_t y);


#endif
