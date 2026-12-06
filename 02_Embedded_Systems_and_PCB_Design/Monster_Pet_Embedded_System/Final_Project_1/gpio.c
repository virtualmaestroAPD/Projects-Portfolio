#include "gpio.h"
#include "stm32f4xx.h"
#include "delay.h"


void GPIO_Init_RE(void) {
	
		/* Enable GPIOA clock */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

    /* Configure PA0 (A) and PA1 (B) as input with pull-up (rotary encoder) */
    GPIOA->MODER &= ~((3<<0) | (3<<2));
    GPIOA->PUPDR &= ~((3<<0) | (3<<2));
    GPIOA->PUPDR |= ((1<<0) | (1<<2)); // pull-up

    /* Configure PA7 as input with pull-up (pushbutton) */
    GPIOA->MODER &= ~(3<<14);
    GPIOA->PUPDR &= ~(3<<14);
    GPIOA->PUPDR |= (1<<14); // pull-up

    /* Configure EXTI for PA7 */
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;     // enable SYSCFG
    SYSCFG->EXTICR[1] &= ~(0xF << 12);        // EXTI7 mapped to PA7
    SYSCFG->EXTICR[1] |=  (0x0 << 12);

    EXTI->IMR  |= (1<<7);    // unmask line 7
    EXTI->FTSR |= (1<<7);    // falling edge trigger
    NVIC_EnableIRQ(EXTI9_5_IRQn); // enable EXTI 5?9 interrupt


}


