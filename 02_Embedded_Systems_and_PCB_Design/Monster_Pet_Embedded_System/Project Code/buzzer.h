#ifndef BUZZER_H
#define BUZZER_H

#include "stm32f4xx.h"

// PB6, TIM4_CH1, AF2
#define BUZZER_PORT GPIOB
#define BUZZER_PIN  6
#define BUZZER_AF   2

void Buzzer_Init(void);
void Buzzer_Tone(uint16_t freq);
void Buzzer_Off(void);
void Buzzer_Happy(void);
void Buzzer_Sad(void);
void Buzzer_Pet(void);    

#endif
