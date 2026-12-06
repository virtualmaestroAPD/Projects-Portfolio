// hall_sensor.c
#include "hall_sensor.h"
#include "stm32f4xx.h"

#define HALL_GPIO   GPIOB
#define HALL_PIN    1U   // PB1

void HallSensor_Init(void)
{
    // Enable GPIOB clock
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;

    // PB1 input mode (00)
    HALL_GPIO->MODER &= ~(3U << (HALL_PIN * 2));

    // Pull-up (01) so idle = HIGH
    HALL_GPIO->PUPDR &= ~(3U << (HALL_PIN * 2));
    HALL_GPIO->PUPDR |=  (1U << (HALL_PIN * 2));
}

// Return 1 if magnet detected (active-LOW), 0 otherwise
bool HallSensor_IsDetected(void)
{
    // Sensor output goes LOW when magnet present
    return ((HALL_GPIO->IDR & (1U << HALL_PIN)) == 0U);
}
