#include "encoder.h"
#include "delay.h"
#include "uart.h"

volatile uint8_t mode = 0;
volatile uint8_t hundredths = 0;
volatile uint8_t seconds = 0;
volatile uint8_t minutes = 0;

void Encoder_Init(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

    // PA0 = A, PA1 = B, PA2 = Button
    GPIOA->MODER &= ~(0x3F);
    GPIOA->PUPDR &= ~(0x3F);
    GPIOA->PUPDR |= 0x15; // pull-ups

    UART2_SendString("Encoder Initialized ?\r\n");
}

void display_time(void) {
    char buffer[32];
    sprintf(buffer, "Time: %02d:%02d.%02d\r\n", minutes, seconds, hundredths);
    UART2_SendString(buffer);
}

void Encoder_Update(uint8_t *last_A, uint8_t *last_button) {
    uint8_t current_A = (GPIOA->IDR & 1);
    uint8_t current_B = (GPIOA->IDR & 2) >> 1;
    uint8_t current_button = (GPIOA->IDR & 4) >> 2;

    // Encoder movement
    if (*last_A == 0 && current_A == 1) {
        delay_ms(1);
        current_A = (GPIOA->IDR & 1);
        current_B = (GPIOA->IDR & 2) >> 1;

        if (current_A == 1) {
            if (current_B == 0) {
                switch (mode) {
                    case 0: hundredths = (hundredths + 1) % 100; break;
                    case 1: seconds = (seconds + 1) % 60; break;
                    case 2: minutes = (minutes + 1) % 60; break;
                }
            } else {
                switch (mode) {
                    case 0: hundredths = (hundredths == 0) ? 99 : hundredths - 1; break;
                    case 1: seconds = (seconds == 0) ? 59 : seconds - 1; break;
                    case 2: minutes = (minutes == 0) ? 59 : minutes - 1; break;
                }
            }
            display_time();
            while ((GPIOA->IDR & 1) != 0);
        }
    }

    // Button (mode switch)
    if (*last_button == 1 && current_button == 0) {
        delay_ms(50);
        mode = (mode + 1) % 3;
        UART2_SendString("Mode changed ? ");
        switch (mode) {
            case 0: UART2_SendString("Hundredths\r\n"); break;
            case 1: UART2_SendString("Seconds\r\n"); break;
            case 2: UART2_SendString("Minutes\r\n"); break;
        }
    }

    *last_A = current_A;
    *last_button = current_button;
}
