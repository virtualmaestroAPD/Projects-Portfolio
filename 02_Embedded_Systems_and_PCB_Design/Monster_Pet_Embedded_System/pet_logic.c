/*
 * Author: Miguel de Andres and Luis Ojeda
 * Description: Simple pet state machine that drives the LCD display.
 */

#include "pet_logic.h"
#include "pet_display.h"
#include "photoresistor.h"
#include "hall_sensor.h"

void PetLogic_Init(pet_ctx_t *pet)
{
    if (pet == 0) return;

    pet->state             = PET_RELAXED;
    pet->base_state        = PET_RELAXED;
    pet->sleeping_override = 0;
    pet->hp                = 10;      // start fully healthy

    PetDisplay_ShowRelaxed();
}

void PetLogic_ForceSleep(pet_ctx_t *pet)
{
    if (pet == 0) return;

    if (pet->sleeping_override)
        return;

    pet->sleeping_override = 1;
    pet->state = PET_ASLEEP;
    PetDisplay_ShowAsleep();
}

void PetLogic_WakeFromSleep(pet_ctx_t *pet)
{
    if (pet == 0) return;

    if (!pet->sleeping_override)
        return;

    pet->sleeping_override = 0;
    pet->state = pet->base_state;

    switch (pet->state) {
    case PET_RELAXED:
        PetDisplay_ShowRelaxed(); break;
    case PET_HAPPY:
        PetDisplay_ShowHappy();   break;
    case PET_HUNGRY:
        PetDisplay_ShowHungry();  break;
    case PET_SAD:
        PetDisplay_ShowSad();     break;
    case PET_ASLEEP:
        PetDisplay_ShowAsleep();  break;
    default:
        PetDisplay_ShowRelaxed(); break;
    }
}

void PetLogic_Step(pet_ctx_t *pet)
{
    if (pet == 0) return;

    // 1) Light-based sleep
    if (PhotoResistor_IsDark())
    {
        if (pet->state != PET_ASLEEP)
        {
            pet->state = PET_ASLEEP;
            PetDisplay_ShowAsleep();
        }
        return;
    }
    else
    {
        if (pet->state == PET_ASLEEP)
        {
            pet->state      = PET_RELAXED;
            pet->base_state = PET_RELAXED;
            PetDisplay_ShowRelaxed();
        }
    }

    // 2) Hall effect logic – petting -> relaxed
    if (HallSensor_IsDetected())
    {
        if (pet->state != PET_RELAXED)
        {
            pet->state      = PET_RELAXED;
            pet->base_state = PET_RELAXED;
            PetDisplay_ShowRelaxed();
        }
    }

    // 3) Proximity / HP / hungry logic is handled in main for now.
}
