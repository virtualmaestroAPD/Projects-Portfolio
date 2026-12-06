/*
 * Author: Miguel de Andres and Luis Ojeda Bosch
 * Lab 12 – Light Sense with the A/D Converter
 *
 * Uses a photoresistor + 10k divider on PA0 (ADC1_IN0) to measure
 * ambient light and control an external LED on PA6 via TIM3 PWM.
 * Shows light intensity 1–10 on the ILI9341 LCD.
 */

#include "ILI9341.h"
#include "RccConfig.h"
#include "font_ubuntu_mono_24.h"
#include "spi.h"

#include <stm32f446xx.h>
#include <stdlib.h>
#include <stdio.h>

/* ===================== Auto-calibrated mapping ====================== */
/* We learn min/max ADC at runtime and stretch that range to 1..10.     */
/* dark (raw small)  -> level 10 (max LED)                              */
/* bright (raw large)-> level 1 (min LED)                               */

static uint16_t adc_min_seen = 4095;
static uint16_t adc_max_seen = 0;

/* ======================== Function prototypes ========================= */
static void ADC1_PA0_Init(void);
static uint16_t ADC1_Read(void);

static void LED_PWM_Init_PA6(void);
static void LED_Set_Intensity(uint8_t level);

static void LCD_Show_Level(uint8_t level);

/* ===================================================================== */
/*                                main                                   */
/* ===================================================================== */
int main(void)
{
    SysClockConfig();      /* your clock config for SPI/timers */
    SysTick_Init();        /* for delayMS() */
    Display_Init();        /* init LCD driver */

    delayMS(10);
    Fill_Screen(BLACK);
    Rotate_Display(0);     /* portrait */
    Fill_Screen(BLACK);

    /* Lab 12 peripherals */
    LED_PWM_Init_PA6();    /* LED on PA6 (TIM3_CH1) */
    ADC1_PA0_Init();       /* Photocell divider on PA0 */

    while (1)
    {
        /* ---- 1) Read ADC ---- */
        uint16_t raw = ADC1_Read();

        /* ---- 2) Update auto-calibration ---- */
        if (raw < adc_min_seen) adc_min_seen = raw;
        if (raw > adc_max_seen) adc_max_seen = raw;

        /* ---- 3) Map observed range to level 1..10 -------------------
         * We want:
         *   raw = adc_max_seen (bright) -> level = 1
         *   raw = adc_min_seen (dark)   -> level = 10
         */
        uint8_t level = 1;

        if (adc_max_seen > adc_min_seen)
        {
            uint32_t span     = (uint32_t)(adc_max_seen - adc_min_seen);
            uint32_t from_top = (uint32_t)(adc_max_seen - raw);  /* 0..span */
            uint8_t  step     = (uint8_t)((from_top * 9u) / span); /* 0..9 */
            level             = (uint8_t)(step + 1u);               /* 1..10 */
        }
        else
        {
            /* If we haven't seen any variation yet, just use mid-level. */
            level = 5;
        }

        /* ---- 4) Drive LED brightness (full 0–100% PWM range) ---- */
        LED_Set_Intensity(level);

        /* ---- 5) Show light level on LCD ---- */
        LCD_Show_Level(level);

        delayMS(100);   /* ~10 updates per second */
    }
}

/* ===================================================================== */
/*                       ADC1 on PA0 (channel 0)                         */
/* ===================================================================== */
static void ADC1_PA0_Init(void)
{
    /* PA0 as analog */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    GPIOA->MODER |=  (3u << (0 * 2));  /* analog mode */
    GPIOA->PUPDR &= ~(3u << (0 * 2));  /* no pull-up/down */

    /* ADC1 clock */
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    /* Single conversion, channel 0 */
    ADC1->CR1   = 0;
    ADC1->CR2   = 0;
    ADC1->SMPR2 |= (7u << 0);          /* longest sample time (ch0) */
    ADC1->SQR1  = 0;                   /* 1 conversion */
    ADC1->SQR3  = 0;                   /* first conversion = channel 0 */

    ADC1->CR2 |= ADC_CR2_ADON;         /* enable ADC */
}

static uint16_t ADC1_Read(void)
{
    ADC1->CR2 |= ADC_CR2_SWSTART;          /* start conversion */
    while ((ADC1->SR & ADC_SR_EOC) == 0);  /* wait until done */
    return (uint16_t)ADC1->DR;
}

/* ===================================================================== */
/*                PWM on PA6 using TIM3 channel 1                        */
/* ===================================================================== */
static void LED_PWM_Init_PA6(void)
{
    /* GPIOA clock */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

    /* PA6 as AF2 (TIM3_CH1) */
    GPIOA->MODER  &= ~(3u << (6 * 2));
    GPIOA->MODER  |=  (2u << (6 * 2));         /* alternate function */
    GPIOA->OTYPER &= ~(1u << 6);
    GPIOA->OSPEEDR |= (3u << (6 * 2));         /* high speed */
    GPIOA->PUPDR  &= ~(3u << (6 * 2));
    GPIOA->AFR[0] &= ~(0xFu << (6 * 4));
    GPIOA->AFR[0] |=  (2u << (6 * 4));         /* AF2 = TIM3 */

    /* TIM3 clock */
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    /* Assume core 84 MHz.
     * f_pwm = 84 MHz / (PSC+1) / (ARR+1)
     * PSC=83, ARR=999 => 1000 Hz PWM
     */
    TIM3->PSC  = 83;
    TIM3->ARR  = 999;
    TIM3->CCR1 = 0;

    /* PWM mode 1 on CH1 */
    TIM3->CCMR1 &= ~TIM_CCMR1_OC1M;
    TIM3->CCMR1 |=  (6u << TIM_CCMR1_OC1M_Pos);  /* PWM mode 1 */
    TIM3->CCMR1 |=  TIM_CCMR1_OC1PE;             /* preload enable */

    TIM3->CCER  |=  TIM_CCER_CC1E;               /* enable CH1 output */

    TIM3->CR1   |=  TIM_CR1_ARPE;                /* auto-reload preload */
    TIM3->EGR   |=  TIM_EGR_UG;                  /* update registers */
    TIM3->CR1   |=  TIM_CR1_CEN;                 /* enable timer */
}

/* level = 1..10 (1 = LED off, 10 = full brightness) */
static void LED_Set_Intensity(uint8_t level)
{
    if (level < 1u)  level = 1u;
    if (level > 10u) level = 10u;

    uint32_t top = TIM3->ARR;

    /* Map:
     *   level 1 -> 0% duty
     *   level 10 -> 100% duty
     * so, duty = (level-1)/9
     */
    uint32_t num  = (uint32_t)(level - 1u);
    uint32_t duty = (top * num) / 9u;

    TIM3->CCR1 = duty;
}

/* ===================================================================== */
/*                      LCD display of light level                       */
/* ===================================================================== */
static void LCD_Show_Level(uint8_t level)
{
    char line2[32];

    /* Clear a small bar at the top for text */
    Fill_Rect(0, 0, TFT_WIDTH, 60, BLACK);

    /* Intensity 1–10 */
    snprintf(line2, sizeof(line2), "Light: %2u / 10", (unsigned)level);
    Draw_String_BG(10, 30, line2, WHITE, BLACK, &font_ubuntu_mono_24);
}
