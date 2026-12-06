// photoresistor.c
#include "photoresistor.h"
#include "stm32f4xx.h"

void PhotoResistor_Init(void)
{
    // Enable GPIOA and ADC1 clocks
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    // PA0 in analog mode
    GPIOA->MODER |= (3U << (0 * 2));   // 11b = analog

    // Basic single-conversion on channel 0 (PA0)
    ADC1->CR2 = 0;
    ADC1->SQR3 = 0;                    // first conversion = channel 0
    ADC1->SMPR2 |= (3U << 0);          // sampling time for channel 0
    ADC1->CR2 |= ADC_CR2_ADON;         // enable ADC1
}

uint16_t PhotoResistor_ReadRaw(void)
{
    ADC1->CR2 |= ADC_CR2_SWSTART;      // start conversion
    while (!(ADC1->SR & ADC_SR_EOC)) { }
    return (uint16_t)ADC1->DR;
}


static bool pr_is_dark = false;  // internal hysteresis state

bool PhotoResistor_IsDark(void)
{
    uint16_t val = PhotoResistor_ReadRaw();

    if (!pr_is_dark)
    {
        // We are currently "bright": only enter dark if below lower threshold
        if (val < PR_DARK_ENTER)
            pr_is_dark = true;
    }
    else
    {
        // We are currently "dark": only leave dark if above upper threshold
        if (val > PR_DARK_LEAVE)
            pr_is_dark = false;
    }

    return pr_is_dark;
}
