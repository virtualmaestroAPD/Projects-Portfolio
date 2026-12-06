/*
 * Author: Miguel de Andres and Luis Ojeda
 * Module: pet_display.c
 * Description: High-level display API for the virtual pet.
 */

#include "ILI9341.h"
#include "RccConfig.h"
#include "pet_display.h"
#include "my_photos.h"   // relaxedimg, contentoimg, tristeimg, dormidoimg, hungryimg

void PetDisplay_Init(void)
{
    // Assume SysClockConfig() and SysTick_Init() are called in main()
    Display_Init();
    Rotate_Display(2);        // portrait controller for pet
    Fill_Screen(BLACK);
}

void PetDisplay_Clear(uint16_t color)
{
    Fill_Screen(color);
}

void PetDisplay_ShowRelaxed(void)
{
    Fill_Screen(BLACK);
    Draw_Bitmap_Fullscreen_Rot(&relaxedimg, 3);
}

void PetDisplay_ShowHappy(void)
{
    Fill_Screen(BLACK);
    Draw_Bitmap_Fullscreen_Rot(&contentoimg, 3);
}

void PetDisplay_ShowHungry(void)
{
    Fill_Screen(BLACK);
    Draw_Bitmap_Fullscreen_Rot(&hungryimg, 3);
}

void PetDisplay_ShowSad(void)
{
    Fill_Screen(BLACK);
    Draw_Bitmap_Fullscreen_Rot(&tristeimg, 3);
}

void PetDisplay_ShowAsleep(void)
{
    Fill_Screen(BLACK);
    Draw_Bitmap_Fullscreen_Rot(&dormidoimg, 3);
}

void PetDisplay_ShowEmotion(PetEmotion_t emo)
{
    switch (emo)
    {
    case PET_EMO_RELAXED: PetDisplay_ShowRelaxed(); break;
    case PET_EMO_HAPPY:   PetDisplay_ShowHappy();   break;
    case PET_EMO_HUNGRY:  PetDisplay_ShowHungry();  break;
    case PET_EMO_SAD:     PetDisplay_ShowSad();     break;
    case PET_EMO_ASLEEP:  PetDisplay_ShowAsleep();  break;
    default:              PetDisplay_ShowRelaxed(); break;
    }
}
