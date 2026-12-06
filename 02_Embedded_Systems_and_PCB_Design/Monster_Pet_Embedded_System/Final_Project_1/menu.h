#ifndef MENU_H
#define MENU_H

#include "stm32f4xx.h"
#include <stdio.h>
#include <stdint.h>

typedef enum {
    MAIN_MENU,
    SET_TIME,
		TIME_SET
} MenuState;

typedef enum {
    FIELD_NONE,
    FIELD_SECONDS,
    FIELD_MINUTES,
    FIELD_HOURS
} TimeField;

extern volatile MenuState current_state;
extern volatile TimeField current_field;
extern volatile uint8_t hundredths, seconds, minutes, hours;

void Menu_Init(void);
void Menu_Update(void);
void Menu_DisplayMain(void);
void Menu_DisplaySetTime(void);
void display_time(void);
void adjust_time(int8_t dir);
void Menu_GetTime(uint8_t *h, uint8_t *m, uint8_t *s);


#endif
