/* watchdog.c
 * Author: Miguel de Andres and Luis Ojeda
 */

#include "Watchdog.h"

#define HIDDEN_BTN_PORT   GPIOC
#define HIDDEN_BTN_PIN    12u   /* Hidden button pin: PC12 */

static volatile uint8_t s_stop_refresh = 0;

/* -------- Hidden button (PC12) -------- */
void HiddenButton_Init(void)
{
    /* Enable GPIOC clock (if not already enabled) */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;

    /* PC12 input mode */
    HIDDEN_BTN_PORT->MODER &= ~(0x3u << (HIDDEN_BTN_PIN * 2));

    /* Pull-up so button to GND is active-low */
    HIDDEN_BTN_PORT->PUPDR &= ~(0x3u << (HIDDEN_BTN_PIN * 2));
    HIDDEN_BTN_PORT->PUPDR |=  (0x1u << (HIDDEN_BTN_PIN * 2));
}

/* Active-low: returns 1 when button is pressed */
uint8_t HiddenButton_IsPressed(void)
{
    return (HIDDEN_BTN_PORT->IDR & (1u << HIDDEN_BTN_PIN)) == 0u;
}

/* -------- IWDG functions -------- */
void Watchdog_Init(void)
{
    /* Enable LSI clock (IWDG runs from LSI). */
    RCC->CSR |= RCC_CSR_LSION;
    while ((RCC->CSR & RCC_CSR_LSIRDY) == 0) {
        /* wait for LSI ready */
    }

    /* Enable write access to IWDG_PR and IWDG_RLR */
    IWDG->KR = 0x5555;

    /*
     * Timeout ˜ 10 s
     * LSI ~32 kHz
     * Prescaler 256 (PR = 0b110) => tick = 256 / 32000 = 8 ms
     * RLR = 1249 => timeout ˜ (1249 + 1) * 8 ms ˜ 10,000 ms
     */
    IWDG->PR  = 0x06;       // prescaler 256
    IWDG->RLR = 600;       // ~10 s

    /* Reload the counter */
    IWDG->KR = 0xAAAA;

    /* Start the watchdog */
    IWDG->KR = 0xCCCC;
}

void Watchdog_Kick(void)
{
    if (!s_stop_refresh) {
        /* Reload the watchdog counter */
        IWDG->KR = 0xAAAA;
    }
}

void Watchdog_StopRefreshing(void)
{
    s_stop_refresh = 1;
}

uint8_t Watchdog_WasLastResetFromIWDG(void)
{
    uint8_t was_iwdg = (RCC->CSR & RCC_CSR_IWDGRSTF) ? 1u : 0u;

    /* Clear reset flags */
    RCC->CSR |= RCC_CSR_RMVF;

    return was_iwdg;
}
