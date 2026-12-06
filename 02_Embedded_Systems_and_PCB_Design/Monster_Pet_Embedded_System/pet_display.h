/*
 * Author: Miguel de Andres and Luis Ojeda
 * Module: pet_display.h
 * Description: High-level display API for the virtual pet.
 */

#ifndef _PET_DISPLAY_H_
#define _PET_DISPLAY_H_

#include <stdint.h>

// Pet emotion enum (now includes HUNGRY)
typedef enum {
    PET_EMO_RELAXED = 0,
    PET_EMO_HAPPY,
    PET_EMO_HUNGRY,
    PET_EMO_SAD,
    PET_EMO_ASLEEP
} PetEmotion_t;

void PetDisplay_Init(void);

void PetDisplay_ShowRelaxed(void);
void PetDisplay_ShowHappy(void);
void PetDisplay_ShowHungry(void);
void PetDisplay_ShowSad(void);
void PetDisplay_ShowAsleep(void);

void PetDisplay_Clear(uint16_t color);
void PetDisplay_ShowEmotion(PetEmotion_t emo);

#endif
