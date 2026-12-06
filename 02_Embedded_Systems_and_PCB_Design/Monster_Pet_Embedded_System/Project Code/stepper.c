// stepper.c
#include "stm32f4xx.h"
#include "stepper.h"
#include "ILI9341.h"   // for delayMS() that you already use

/* -------------------- User wiring (GPIOC) -------------------- */
#define STEP_GPIO       GPIOC
#define STEP_GPIO_ENR   RCC_AHB1ENR_GPIOCEN

#define STEP_P0         0U      /* Coil A -> ULN2003 IN1 (PC0) */
#define STEP_P1         1U      /* Coil B -> IN2 (PC1) */
#define STEP_P2         2U      /* Coil C -> IN3 (PC2) */
#define STEP_P3         3U      /* Coil D -> IN4 (PC3) */

/* One full revolution (wave drive) for 28BYJ-48:
   - try 512 steps first; if it under/over-rotates, tweak this number. */
#define STEPS_PER_REV   300

/* ---- Init GPIO ---- */
void Stepper_Init(void)
{
    /* Enable GPIOC clock */
    RCC->AHB1ENR |= STEP_GPIO_ENR;

    /* PC0..PC3 as outputs */
    STEP_GPIO->MODER &= ~((0x3U<<(STEP_P0*2)) | (0x3U<<(STEP_P1*2)) |
                          (0x3U<<(STEP_P2*2)) | (0x3U<<(STEP_P3*2)));
    STEP_GPIO->MODER |=  ((0x1U<<(STEP_P0*2)) | (0x1U<<(STEP_P1*2)) |
                          (0x1U<<(STEP_P2*2)) | (0x1U<<(STEP_P3*2)));

    STEP_GPIO->OTYPER  &= ~((1U<<STEP_P0)|(1U<<STEP_P1)|(1U<<STEP_P2)|(1U<<STEP_P3));
    STEP_GPIO->OSPEEDR &= ~((0x3U<<(STEP_P0*2)) | (0x3U<<(STEP_P1*2)) |
                            (0x3U<<(STEP_P2*2)) | (0x3U<<(STEP_P3*2)));
    STEP_GPIO->PUPDR   &= ~((0x3U<<(STEP_P0*2)) | (0x3U<<(STEP_P1*2)) |
                            (0x3U<<(STEP_P2*2)) | (0x3U<<(STEP_P3*2)));

    /* All coils off */
    STEP_GPIO->BSRR = ( (1U<<(STEP_P0+16)) | (1U<<(STEP_P1+16)) |
                        (1U<<(STEP_P2+16)) | (1U<<(STEP_P3+16)) );
}

/* ---- Internal helpers ---- */

/* Write the 4 coil bits (b0->PC0, b1->PC1, b2->PC2, b3->PC3) */
static void Coils_Write(uint8_t bits)
{
    /* Clear PC0..PC3 */
    STEP_GPIO->BSRR = (1U<<(STEP_P0+16)) | (1U<<(STEP_P1+16)) |
                      (1U<<(STEP_P2+16)) | (1U<<(STEP_P3+16));

    /* Set requested bits */
    if (bits & 0x01) STEP_GPIO->BSRR = (1U<<STEP_P0);
    if (bits & 0x02) STEP_GPIO->BSRR = (1U<<STEP_P1);
    if (bits & 0x04) STEP_GPIO->BSRR = (1U<<STEP_P2);
    if (bits & 0x08) STEP_GPIO->BSRR = (1U<<STEP_P3);
}

/* One forward wave step: IN4->IN3->IN2->IN1.
   Reverse the seq array to change direction if needed. */
static void Step_Forward_Wave(void)
{
    static uint8_t idx = 0;
    static const uint8_t seq[4] = { 0x08, 0x04, 0x02, 0x01 }; // 1000,0100,0010,0001
    Coils_Write(seq[idx]);
    idx = (uint8_t)((idx + 1) & 0x03);
}

/* ---- Public: one full 360° rotation ---- */
void Stepper_FullTurn(void)
{
    for (uint16_t i = 0; i < STEPS_PER_REV; ++i)
    {
        Step_Forward_Wave();
        delayMS(5);   // speed: smaller = faster. Try 3..10 ms.
    }

    /* De-energize coils when done (less heat) */
    Coils_Write(0x00);
}
