#ifndef SEVEN_SEGMENT_H
#define SEVEN_SEGMENT_H

#include "stm32f4xx.h"
#include "stm32f446xx.h"
#include <stdint.h>
#include "pet_logic.h"   // for pet_state_t

/* Public API */
void SevenSeg_Init_7S(void);              // init GPIO + MAX7219, start at 60
void SevenSeg_Show2Digits_7S(uint8_t v);  // show seconds (0–99) on digits 1–2
uint8_t SevenSeg_ButtonPressed_7S(void);  // PB0 feed button, 1 = new press

/* Show RLXD / HPPY / HNGR / SAD on digits 3–6
 *  - hp <= 1           -> SAD
 *  - hp == 5           -> HNGR
 *  - state == PET_HAPPY-> HPPY
 *  - else              -> RLXD
 */
void SevenSeg_ShowStatus_7S(uint8_t hp, pet_state_t state);

#endif
