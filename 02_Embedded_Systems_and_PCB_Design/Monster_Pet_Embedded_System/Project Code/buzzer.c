#include "buzzer.h"
#include "delay.h"

// ---------- Buzzer Initialization ----------
void Buzzer_Init(void)
{
    // Enable clocks
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;   // GPIOB
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;    // TIM4

    // PB6 as AF2 (TIM4_CH1)
    BUZZER_PORT->MODER &= ~(3u << (BUZZER_PIN * 2));
    BUZZER_PORT->MODER |=  (2u << (BUZZER_PIN * 2));     // Alternate function

    if (BUZZER_PIN < 8) {
        BUZZER_PORT->AFR[0] &= ~(0xFu << (BUZZER_PIN * 4));
        BUZZER_PORT->AFR[0] |=  (BUZZER_AF << (BUZZER_PIN * 4));
    } else {
        BUZZER_PORT->AFR[1] &= ~(0xFu << ((BUZZER_PIN - 8) * 4));
        BUZZER_PORT->AFR[1] |=  (BUZZER_AF << ((BUZZER_PIN - 8) * 4));
    }

    // TIM4 base: 16 MHz / 16 = 1 MHz timer clock
    TIM4->PSC  = 15;
    TIM4->ARR  = 1000;        // default 1 kHz
    TIM4->CCR1 = 0;           // start with 0% duty

    // PWM mode 1 on CH1
    TIM4->CCMR1 &= ~(7u << 4);
    TIM4->CCMR1 |=  (6u << 4);

    // Keep output OFF at startup
    TIM4->CCER &= ~TIM_CCER_CC1E;

    // Enable timer
    TIM4->CR1 |= TIM_CR1_CEN;

    Buzzer_Off();
}

// ---------- Tone Control ----------
void Buzzer_Tone(uint16_t freq)
{
    if (freq == 0) {
        Buzzer_Off();
        return;
    }

    uint32_t period = 1000000u / freq;  // 1 MHz / freq
    TIM4->ARR  = period;
    TIM4->CCR1 = period / 2u;

    TIM4->EGR  |= TIM_EGR_UG;
    TIM4->CCER |= TIM_CCER_CC1E;
}

void Buzzer_Off(void)
{
    TIM4->CCER &= ~TIM_CCER_CC1E;
}

// ---------- Melodies ----------
void Buzzer_Happy(void)
{
    // Cheerful ascending pattern
    uint16_t notes[]     = { 262, 330, 392, 523, 659 };    // C4–E4–G4–C5–E5
    uint16_t durations[] = { 150, 150, 150, 200, 300 };
    uint8_t len = sizeof(notes) / sizeof(notes[0]);

    for (uint8_t i = 0; i < len; i++) {
        Buzzer_Tone(notes[i]);
        delay_ms(durations[i]);
        Buzzer_Off();
        delay_ms(50);
    }
}

void Buzzer_Sad(void)
{
    // Retro-style descending sad pattern (Hz)
    uint16_t notes[] = {
        622,  
        523,  
        415,  
        349,  
        311   
    };

    uint16_t durations[] = {
        120, 140, 160, 200, 260
    };

    uint8_t len = sizeof(notes) / sizeof(notes[0]);

    for (uint8_t i = 0; i < len; i++) {
        Buzzer_Tone(notes[i]);
        delay_ms(durations[i]);
        Buzzer_Off();
        delay_ms(60);
    }
}


/* Short “petting” sound for hall sensor / relaxed state */
void Buzzer_Pet(void)
{
    // Two quick beeps at 1 kHz
    for (int i = 0; i < 2; i++) {
        Buzzer_Tone(1000);
        delay_ms(80);
        Buzzer_Off();
        delay_ms(60);
    }
}
