/*
 * Author: Miguel de Andres and Luis Ojeda
 * Description: Pet state + simple logic layer.
 */

#ifndef PET_LOGIC_H
#define PET_LOGIC_H

#include <stdint.h>

typedef enum {
    PET_RELAXED = 0,
    PET_HAPPY,
    PET_HUNGRY,
    PET_SAD,
    PET_ASLEEP
} pet_state_t;

typedef struct {
    pet_state_t state;        // what is currently shown
    pet_state_t base_state;   // last “normal” mood
    uint8_t hp;               // 0–10 health
    uint8_t sleeping_override;// 1 when photoresistor forces sleep
} pet_ctx_t;

void PetLogic_Init(pet_ctx_t *pet);
void PetLogic_NextState(pet_ctx_t *pet);   // (unused right now, ok)
void PetLogic_ForceSleep(pet_ctx_t *pet);
void PetLogic_WakeFromSleep(pet_ctx_t *pet);
void PetLogic_Step(pet_ctx_t *pet);

#endif // PET_LOGIC_H
