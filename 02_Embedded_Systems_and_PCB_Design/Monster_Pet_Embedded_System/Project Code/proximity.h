// proximity.h
#ifndef PROXIMITY_H
#define PROXIMITY_H

#include <stdint.h>

/*
 * Uses:
 *  - PB2 as trigger (TIM2_CH4, AF1)
 *  - PA6 as echo    (TIM3_CH1, AF2)
 * Measures distance in inches (HC-SR04 style).
 */

void Proximity_Init(void);

/**
 * @brief Get last measured distance in inches.
 * @return distance in inches, or -1.0f if no valid echo yet.
 */
float Proximity_GetDistanceInches(void);

#endif
