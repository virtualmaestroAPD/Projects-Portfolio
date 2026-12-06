#include "servo.h"
#include "stm32f4xx.h"
#include "delay.h"     // your delay_ms()

/* SERVO CONSTANTS (in microseconds) */
#define SERVO_MIN_US   1000   // 1.0 ms pulse = 0°
#define SERVO_MAX_US   2000   // 2.0 ms pulse = 180°
#define SERVO_STEP_US  3       // smoothness step (increase/decrease)
#define SERVO_DELAY_MS 5       // delay between steps

/*
 PC7 ? TIM8_CH2  [AF3]
 PWM = 50 Hz ? 20 ms period
 1 tick = 1 µs
*/
void Servo_Init(void)
{
    /* ---- GPIO clock ---- */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;

    /* PC7 Alternate Function AF3 for TIM8_CH2 */
    GPIOC->MODER &= ~(3U << (7 * 2));
    GPIOC->MODER |=  (2U << (7 * 2));

    GPIOC->AFR[0] &= ~(0xF << (7 * 4));
    GPIOC->AFR[0] |=  (3U << (7 * 4));   // AF3 = TIM8_CH2

    /* ---- TIM8 clock ---- */
    RCC->APB2ENR |= RCC_APB2ENR_TIM8EN;

    /* TIM8: 168MHz / 168 = 1MHz ? 1µs per tick */
    TIM8->PSC = 168 - 1;
    TIM8->ARR = 20000 - 1;   // 20 ms ? 50 Hz

    /* PWM CH2 setup */
    TIM8->CCMR1 &= ~(7U << 12);
    TIM8->CCMR1 |=  (6U << 12);  // PWM mode 1
    TIM8->CCMR1 |=  (1U << 11);  // preload enable

    TIM8->CCER |= (1U << 4);     // enable CH2 output

    /* main output enable */
    TIM8->BDTR |= TIM_BDTR_MOE;

    /* Start timer */
    TIM8->CR1 |= 1U;

    /* Start centered at 1500us */
    TIM8->CCR2 = 1500;
}

/*
 * Smooth movement:
 * Slowly moves (*current_us) ? target pulse width
 * 1–2ms = 0–180 degrees
 */
void Servo_MoveToAngle(uint16_t *current_us, uint8_t target_angle)
{
    uint16_t target_us =
        SERVO_MIN_US +
        (uint16_t)(((float)(SERVO_MAX_US - SERVO_MIN_US) / 180.0f) * target_angle);

    while (*current_us != target_us)
    {
        if (*current_us < target_us)
        {
            *current_us += SERVO_STEP_US;
            if (*current_us > target_us)
                *current_us = target_us;
        }
        else
        {
            *current_us -= SERVO_STEP_US;
            if (*current_us < target_us)
                *current_us = target_us;
        }

        TIM8->CCR2 = *current_us;
        delay_ms(SERVO_DELAY_MS);
    }
}

