#ifndef RTC_H
#define RTC_H

#include <stdint.h>

/* DS3231 RTC interface */

void RTC_Init(void);

int RTC_GetTime(uint8_t *h, uint8_t *m, uint8_t *s);
int RTC_SetTime(uint8_t h, uint8_t m, uint8_t s);

int RTC_GetDate(uint8_t *day, uint8_t *month, uint8_t *year);
int RTC_SetDate(uint8_t day, uint8_t month, uint8_t year);

#endif
