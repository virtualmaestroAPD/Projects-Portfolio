#include "stm32f4xx.h"
#include "ILI9341.h"
#include "RccConfig.h"
#include "font_ubuntu_mono_24.h"
#include "my_photos.h"
#include "spi.h"
#include "Watchdog.h"
#include <stdlib.h>
#include <stm32f446xx.h>



// ===============================
// Global Variables
// ===============================
volatile uint8_t seconds = 7;
volatile uint8_t refresh = 0;



// ===============================
// GPIO Initialization
// PB7 -> Button (input w/ pull-up, interrupt)
// PB9 -> LED (output)
// ===============================
static void GPIO_Init_W(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;

    // ---- PB7 (Button) ----
    GPIOB->MODER &= ~(3U << (7 * 2));
    GPIOB->PUPDR &= ~(3U << (7 * 2));
    GPIOB->PUPDR |= (1U << (7 * 2));  // Pull-up

    // ---- PB9 (LED) ----
    GPIOB->MODER &= ~(3U << (9 * 2));
    GPIOB->MODER |= (1U << (9 * 2));
    GPIOB->OTYPER &= ~(1U << 9);
    GPIOB->OSPEEDR |= (2U << (9 * 2));
    GPIOB->PUPDR &= ~(3U << (9 * 2));

    // ---- EXTI for PB7 ----
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    SYSCFG->EXTICR[1] &= ~(0xF << 12);
    SYSCFG->EXTICR[1] |= (1 << 12); // PB7
    EXTI->IMR |= BIT(7);
    EXTI->FTSR |= BIT(7);           // Falling edge
    NVIC_EnableIRQ(EXTI9_5_IRQn);
}

// ===============================
// Timer2 Initialization (1Hz)
// ===============================
static void TIM2_Init_W(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    TIM2->PSC = 16000 - 1;   // 16 MHz / 16000 = 1 kHz
    TIM2->ARR = 1000 - 1;    // 1 Hz
    TIM2->DIER |= TIM_DIER_UIE;
    TIM2->CR1 |= TIM_CR1_CEN;
    NVIC_EnableIRQ(TIM2_IRQn);
}

// ===============================
// Independent Watchdog Init (~6s timeout)
// ===============================
static void IWDG_Init_W(void)
{
    IWDG->KR = 0x5555;  // Enable access
    IWDG->PR = 4;       // Prescaler /64 -> 500 Hz
    IWDG->RLR = 3000;   // 6s
    IWDG->KR = 0xCCCC;  // Start
    IWDG->KR = 0xAAAA;  // Initial reload
}
/*************
// ===============================
// Countdown Display
// ===============================
void Countdown(uint16_t x, uint16_t y)
{
    char c = '0' + seconds;
    DrawCharS(x, y, c, GREEN, BLACK, 6);
}
****************/
// ===============================
// Interrupt Handlers
// ===============================
void EXTI9_5_IRQHandler(void)
{
    if (EXTI->PR & BIT(7))
    {
        EXTI->PR |= BIT(7);
        refresh = 1;
        IWDG->KR = 0xAAAA;      // Kick watchdog immediately
				
    }
}

void TIM2_IRQHandler(void)
{
    if (TIM2->SR & TIM_SR_UIF)
    {
        TIM2->SR &= ~TIM_SR_UIF;
        if (seconds > 0)
        {
            seconds--;
            //Countdown(105, 115);
        }
				else
        {
            // Countdown reached 0 -> Watchdog will reset soon
            TIM2->CNT = 0;  // Reset timer counter
        }
    }
}
