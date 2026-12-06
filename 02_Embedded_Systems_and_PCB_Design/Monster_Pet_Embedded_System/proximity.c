// proximity.c
#include "proximity.h"
#include "stm32f4xx.h"

volatile static uint8_t  prox_echo_ready  = 0;
volatile static uint32_t prox_time_ticks  = 0;
volatile static float    prox_distance_in = -1.0f;

/* --- GPIO + Timer setup (based on your lab) --- */

static void Proximity_GPIO_Init(void)
{
    // Enable GPIOA and GPIOB
    RCC->AHB1ENR |= (1U << 0);   // GPIOA
    RCC->AHB1ENR |= (1U << 1);   // GPIOB

    /* PB2 as alternate function TIM2 CH4 (trigger) */
    GPIOB->MODER  &= ~(0x3U << (2 * 2));  // clear mode
    GPIOB->MODER  |=  (0x2U << (2 * 2));  // AF mode
    GPIOB->AFR[0] &= ~(0xFU << (2 * 4));  // clear AF
    GPIOB->AFR[0] |=  (0x1U << (2 * 4));  // AF1 (TIM2_CH4)

    /* PA6 as alternate function TIM3 CH1 (echo) */
    GPIOA->MODER  &= ~(0x3U << (6 * 2));
    GPIOA->MODER  |=  (0x2U << (6 * 2));  // AF mode
    GPIOA->AFR[0] &= ~(0xFU << (6 * 4));
    GPIOA->AFR[0] |=  (0x2U << (6 * 4));  // AF2 (TIM3_CH1)
}

static void Proximity_Timer_Init(void)
{
    /* TIM2: generate ~10 탎 trigger pulses on CH4 (PB2) periodically */
    RCC->APB1ENR |= (1U << 0);        // TIM2 clock enable

    TIM2->PSC   = 16 - 1;             // 16 MHz / 16 = 1 MHz (1 탎 per tick)
    TIM2->ARR   = 60000;              // period ~60 ms
    TIM2->CCR4  = 10 - 1;             // 10 탎 high pulse

    // PWM-style on CH4
    TIM2->CCMR2 &= ~(0xFFU << 8);
    TIM2->CCMR2 |=  (0x7U << 12);     // OC4M = 111
    TIM2->CCMR2 |=  (1U << 11);       // OC4PE

    TIM2->CCER  |=  (1U << 12);       // CC4E enable
    TIM2->CR1   |=  (1U << 7);        // ARPE
    TIM2->EGR   |=  (1U << 0);        // UG
    TIM2->CR1   |=  (1U << 0);        // CEN

    /* TIM3: input capture on CH1 (PA6) for echo */
    RCC->APB1ENR |= (1U << 1);        // TIM3 clock enable

    TIM3->PSC   = 16 - 1;             // 1 MHz (1 탎 per tick)

    // CC1 mapped to TI1
    TIM3->CCMR1 &= ~(0xFFU << 0);
    TIM3->CCMR1 |=  (0x1U << 0);      // CC1S = 01

    // Capture rising + falling edges: CC1E=1, CC1P=1, CC1NP=0 => 0x000B
    TIM3->CCER  &= ~(0xFU << 0);
    TIM3->CCER  |=  0x0BU;

    TIM3->DIER  |= (1U << 1);         // CC1 interrupt enable
    TIM3->SR     = 0;                 // clear flags
    TIM3->CR1   |= (1U << 0);         // enable TIM3

    NVIC_EnableIRQ(TIM3_IRQn);
}

/* --- Public API --- */

void Proximity_Init(void)
{
    Proximity_GPIO_Init();
    Proximity_Timer_Init();

    prox_echo_ready  = 0;
    prox_time_ticks  = 0;
    prox_distance_in = -1.0f;
}

/* TIM3 interrupt: measure echo pulse width */
void TIM3_IRQHandler(void)
{
    static uint32_t last = 0;

    if (TIM3->SR & TIM_SR_CC1IF)    // capture event
    {
        TIM3->SR &= ~TIM_SR_CC1IF;  // clear flag

        if (GPIOA->IDR & (1U << 6))
        {
            // Rising edge: store start time
            last = TIM3->CCR1;
        }
        else
        {
            // Falling edge: compute pulse width
            uint32_t now = TIM3->CCR1;
            prox_time_ticks = (now >= last) ? (now - last)
                                            : (0xFFFF - last + now);

            // 1 tick = 1 탎, speed of sound: ~148 탎 per inch
            prox_distance_in = (float)prox_time_ticks / 148.0f;
            prox_echo_ready  = 1;
        }
    }
}

float Proximity_GetDistanceInches(void)
{
    if (!prox_echo_ready)
    {
        return prox_distance_in;   // may still be -1.0f at startup
    }

    prox_echo_ready = 0;
    return prox_distance_in;
}
