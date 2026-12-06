#ifndef MENU_H
#define MENU_H

#include <stdint.h>
#include "gpio.h"

extern const uint8_t ENC_A_PIN;
extern const uint8_t ENC_B_PIN;
extern const uint8_t BTN_PIN_E;
/* High-level menu states */
typedef enum {
    MAIN_MENU = 0,
    SET_TIME,
    SET_DATE,
    TIME_SET,
    DATE_SET
} MenuState;

/* What field we are currently editing */
typedef enum {
    FIELD_NONE = 0,
    FIELD_SECONDS,
    FIELD_MINUTES,
    FIELD_HOURS,
    FIELD_DAY,
    FIELD_MONTH,
    FIELD_YEAR
} EditField;

/* Global editable time/date values (used by menu + EXTI ISR) */
extern volatile MenuState current_state;
extern volatile EditField current_field;

extern volatile uint8_t hours;
extern volatile uint8_t minutes;
extern volatile uint8_t seconds;
extern volatile uint8_t day;
extern volatile uint8_t month;
extern volatile uint8_t year;

/* API */
void Menu_Init(void);
void Menu_DisplayMain(void);
void Menu_DisplaySetTime(void);
void Menu_DisplaySetDate(void);
void Menu_Update(void);          // poll encoder A/B
void Menu_OneSecondTick(void);   // called every 1 s from main
void Menu_UpdateEditBanner(void);

#endif
