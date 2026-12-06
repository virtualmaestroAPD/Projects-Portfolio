#ifndef GPIO_H
#define GPIO_H

#include "stm32f4xx.h"

/* Initialise rotary encoder GPIO + pushbutton (PA8/PA9/PA7 + EXTI7) */
void GPIO_Init_RE(void);

/* Configure TIM1 in encoder mode on PA8 (CH1) / PA9 (CH2) */
void Encoder_Timer_Init(void);

#endif
