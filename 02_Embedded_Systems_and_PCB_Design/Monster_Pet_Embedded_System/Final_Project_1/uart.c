#include "uart.h"

/* ---------------- UART2 ---------------- */
void UART2_Init(void){
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

    // PA2 = TX, PA3 = RX
    GPIOA->MODER &= ~(0xF << 4);
    GPIOA->MODER |=  (0xA << 4);        // alternate function
    GPIOA->AFR[0] |= (0x77 << 8);       // AF7

    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;

    USART2->BRR = 0x0683;               // 9600 baud @16MHz
    USART2->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void UART2_SendChar(char c){
    while(!(USART2->SR & USART_SR_TXE));
    USART2->DR = c;
}

void UART2_SendString(char *str){
    while(*str) UART2_SendChar(*str++);
}