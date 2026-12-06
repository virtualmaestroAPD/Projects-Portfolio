/* watchdog.h
 * Author: Miguel de Andres and Luis Ojeda
 */

#ifndef WATCHDOG_H
#define WATCHDOG_H

#include "stm32f4xx.h"
#include <stdint.h>

/* Initialize IWDG (independent watchdog) for ~10 s timeout. */
void Watchdog_Init(void);

/* Reload (“kick”) watchdog, if still allowed. */
void Watchdog_Kick(void);

/* After calling this, Watchdog_Kick() stops reloading the IWDG.
   The MCU will reset when the timeout expires (~6 s). */
void Watchdog_StopRefreshing(void);

/* Optional: check if last reset was caused by IWDG. Clears the flag. */
uint8_t Watchdog_WasLastResetFromIWDG(void);

/* Hidden button on PC12 to intentionally stop refreshing the watchdog. */
void    HiddenButton_Init(void);
/* Active-low: returns 1 when the button is pressed. */
uint8_t HiddenButton_IsPressed(void);

#endif
