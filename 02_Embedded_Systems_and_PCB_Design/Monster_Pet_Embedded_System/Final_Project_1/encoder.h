#ifndef ENCODER_H
#define ENCODER_H

#include "stm32f4xx.h"
#include <stdio.h>
#include <stdint.h>

extern volatile uint8_t mode;
extern volatile uint8_t hundredths;
extern volatile uint8_t seconds;
extern volatile uint8_t minutes;

void Encoder_Init(void);
void Encoder_Update(uint8_t *last_A, uint8_t *last_button);
void display_time(void);

#endif
