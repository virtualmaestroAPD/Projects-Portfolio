#include "gpio.h"
#include "menu.h"
#include "rtc.h"
#include "delay.h"

extern volatile uint8_t  g_in_pet_mode;
extern volatile uint32_t g_menu_idle_ms;

/* current_state, current_field, hours, minutes, seconds, day, month, year
 * are defined in menu.c and declared in menu.h
 */

/*
 * PA8 = encoder A (TIM1_CH1, AF1)
 * PA9 = encoder B (TIM1_CH2, AF1)
 * PA7 = encoder pushbutton (active-low, EXTI7)
 */
void GPIO_Init_RE(void)
{
    /* Enable GPIOA clock */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    (void)RCC->AHB1ENR;  // small delay to let clock start

    /* ---- PA8, PA9 as TIM1 encoder inputs (AF1) with pull-ups ---- */
    GPIOA->MODER &= ~((3u << (8 * 2)) | (3u << (9 * 2)));     // clear mode
    GPIOA->MODER |=  ((2u << (8 * 2)) | (2u << (9 * 2)));     // 10 = AF

    GPIOA->PUPDR &= ~((3u << (8 * 2)) | (3u << (9 * 2)));
    GPIOA->PUPDR |=  ((1u << (8 * 2)) | (1u << (9 * 2)));     // 01 = pull-up

    /* AFR[1]: pins 8..15, 4 bits per pin */
    GPIOA->AFR[1] &= ~((0xFu << ((8 - 8) * 4)) |
                       (0xFu << ((9 - 8) * 4)));
    GPIOA->AFR[1] |=  ((1u   << ((8 - 8) * 4)) |   // AF1 = TIM1_CH1
                       (1u   << ((9 - 8) * 4)));   // AF1 = TIM1_CH2

    /* ---- PA7 input with pull-up (button) ---- */
    GPIOA->MODER &= ~(3u << (7 * 2));            // input mode
    GPIOA->PUPDR &= ~(3u << (7 * 2));
    GPIOA->PUPDR |=  (1u << (7 * 2));            // 01 = pull-up

    /* ---- EXTI7 -> PA7 ---- */
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    (void)RCC->APB2ENR;

    /* EXTICR[1] controls EXTI4..7, bits 12..15 = EXTI7 */
    SYSCFG->EXTICR[1] &= ~(0xFu << 12);
    SYSCFG->EXTICR[1] |=  (0x0u << 12);          // 0000 = PA

    /* Unmask line 7 and select falling edge */
    EXTI->IMR  |=  (1u << 7);
    EXTI->RTSR &= ~(1u << 7);
    EXTI->FTSR |=  (1u << 7);

    /* Clear any pending flag just in case */
    EXTI->PR = (1u << 7);

    /* Enable EXTI9_5 interrupt in NVIC */
    NVIC_EnableIRQ(EXTI9_5_IRQn);
}

/*
 * TIM1 encoder mode on PA8 (CH1) and PA9 (CH2)
 */
void Encoder_Timer_Init(void)
{
    /* Enable TIM1 clock (on APB2) */
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    (void)RCC->APB2ENR;

    /* Reset configuration */
    TIM1->CR1   = 0;
    TIM1->SMCR  = 0;
    TIM1->CCMR1 = 0;
    TIM1->CCER  = 0;

    /* Time base: full 16-bit range, no prescaler */
    TIM1->ARR = 0xFFFF;
    TIM1->PSC = 0;

    /* Start in middle so we avoid negative wrap headaches */
    TIM1->CNT = 0x8000;

    /* -------- Encoder interface configuration --------
     * SMS = 011: encoder mode 3 (counts edges on both channels)
     */
    TIM1->SMCR |= (TIM_SMCR_SMS_0 | TIM_SMCR_SMS_1);  // SMS = 0b011

    /* CC1 and CC2 as inputs mapped to TI1 and TI2 */
    TIM1->CCMR1 |= (TIM_CCMR1_CC1S_0 | TIM_CCMR1_CC2S_0);

    /* Optional digital filters on both inputs (helps with bounce) */
    TIM1->CCMR1 |= (0xF << TIM_CCMR1_IC1F_Pos) |
                   (0xF << TIM_CCMR1_IC2F_Pos);

    /* Enable capture on both channels, non-inverted */
    TIM1->CCER |= TIM_CCER_CC1E | TIM_CCER_CC2E;

    /* Enable counter */
    TIM1->CR1 |= TIM_CR1_CEN;
}

/* Encoder pushbutton interrupt on PA7 */
void EXTI9_5_IRQHandler(void)
{
    if (EXTI->PR & (1u << 7))
    {
        EXTI->PR |= (1u << 7);   // clear pending
        delay_ms(20);            // debounce

        if ((GPIOA->IDR & (1u << 7)) == 0u)
        {
            g_menu_idle_ms = 0;

            if (current_state == MAIN_MENU ||
                current_state == TIME_SET  ||
                current_state == DATE_SET)
            {
                /* Start full edit flow: load current RTC time + date */
                (void)RTC_GetTime((uint8_t *)&hours,
                                  (uint8_t *)&minutes,
                                  (uint8_t *)&seconds);
                (void)RTC_GetDate((uint8_t *)&day,
                                  (uint8_t *)&month,
                                  (uint8_t *)&year);

                current_state = SET_TIME;
                current_field = FIELD_SECONDS;
                Menu_DisplaySetTime();
            }
            else if (current_state == SET_TIME)
            {
                /* Step through SECONDS -> MINUTES -> HOURS -> then SET_DATE */
                if (current_field == FIELD_SECONDS)
                {
                    current_field = FIELD_MINUTES;
                }
                else if (current_field == FIELD_MINUTES)
                {
                    current_field = FIELD_HOURS;
                }
                else  /* FIELD_HOURS done -> commit time and move to date menu */
                {
                    (void)RTC_SetTime(hours, minutes, seconds);

                    current_state = SET_DATE;
                    current_field = FIELD_DAY;
                    Menu_DisplaySetDate();
                }

                Menu_UpdateEditBanner();
            }
            else if (current_state == SET_DATE)
            {
                /* Step through DAY -> MONTH -> YEAR -> then back to main */
                if (current_field == FIELD_DAY)
                {
                    current_field = FIELD_MONTH;
                }
                else if (current_field == FIELD_MONTH)
                {
                    current_field = FIELD_YEAR;
                }
                else  /* FIELD_YEAR done -> commit date and return to main */
                {
                    (void)RTC_SetDate(day, month, year);

                    current_field = FIELD_NONE;
                    current_state = DATE_SET;
                    Menu_DisplayMain();
                }

                Menu_UpdateEditBanner();
            }

            /* Wait until button is released */
            while ((GPIOA->IDR & (1u << 7)) == 0u) {
                /* spin */
            }
        }
    }
}
