#include "i2c.h"

/* Small timeout helper */
#define I2C_WAIT(cond)                          \
    do {                                        \
        int __to = 100000;                      \
        while (!(cond)) {                       \
            if (--__to == 0) return -1;         \
        }                                       \
    } while (0)

/* Local start helper (addr_rw = 8-bit address + R/W bit) */
static int i2c_start(uint8_t addr_rw)
{
    /* Generate START */
    I2C1->CR1 |= I2C_CR1_START;
    I2C_WAIT(I2C1->SR1 & I2C_SR1_SB);
    (void)I2C1->SR1;           /* clear SB */

    /* Send address */
    I2C1->DR = addr_rw;

    while (1) {
        if (I2C1->SR1 & I2C_SR1_ADDR) {
            (void)I2C1->SR1;
            (void)I2C1->SR2;
            return 0;
        }
        if (I2C1->SR1 & I2C_SR1_AF) {
            I2C1->SR1 &= ~I2C_SR1_AF;
            return -1;
        }
    }
}

static void i2c_stop(void)
{
    I2C1->CR1 |= I2C_CR1_STOP;
}

/* PB8/PB9 AF4, standard-mode 100 kHz @ 16 MHz APB1 */
void I2C1_Init_100k(void)
{
    /* GPIOB clocks */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    /* I2C1 clock */
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    /* PB8, PB9 as AF4, open-drain, pull-ups */
    GPIOB->MODER   &= ~((3u << (8*2)) | (3u << (9*2)));
    GPIOB->MODER   |=  ((2u << (8*2)) | (2u << (9*2)));   /* AF */
    GPIOB->OTYPER  |=  (1u << 8) | (1u << 9);             /* open-drain */
    GPIOB->OSPEEDR |=  ((3u << (8*2)) | (3u << (9*2)));   /* high speed */
    GPIOB->PUPDR   &= ~((3u << (8*2)) | (3u << (9*2)));   /* external pull-ups */
    GPIOB->AFR[1]  &= ~((0xFu << 0) | (0xFu << 4));
    GPIOB->AFR[1]  |=  ((4u << 0) | (4u << 4));           /* AF4 */

    /* Reset I2C1 */
    RCC->APB1RSTR |=  RCC_APB1RSTR_I2C1RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_I2C1RST;

    /* Configure I2C1: standard-mode 100 kHz, APB1=16 MHz */
    I2C1->CR1 = 0;
    I2C1->CR2   = 16u;      /* APB1 freq MHz */
    I2C1->CCR   = 80u;      /* 100 kHz */
    I2C1->TRISE = 17u;      /* 1000 ns / (1/16MHz) + 1 */
    I2C1->CR1   = I2C_CR1_ACK | I2C_CR1_PE;
}

int I2C1_ReadReg(uint8_t dev7b, uint8_t reg, uint8_t *data)
{
    int r;

    /* Write phase: send register address */
    r = i2c_start((uint8_t)((dev7b << 1) | 0));
    if (r) { i2c_stop(); return r; }

    I2C_WAIT(I2C1->SR1 & I2C_SR1_TXE);
    I2C1->DR = reg;
    I2C_WAIT(I2C1->SR1 & I2C_SR1_TXE);

    /* Repeated start, read one byte */
    I2C1->CR1 |= I2C_CR1_START;
    I2C_WAIT(I2C1->SR1 & I2C_SR1_SB);
    (void)I2C1->SR1;
    I2C1->DR = (uint8_t)((dev7b << 1) | 1);

    I2C_WAIT(I2C1->SR1 & I2C_SR1_ADDR);
    I2C1->CR1 &= ~I2C_CR1_ACK;        /* NACK after this byte */
    (void)I2C1->SR1;
    (void)I2C1->SR2;
    I2C1->CR1 |= I2C_CR1_STOP;

    I2C_WAIT(I2C1->SR1 & I2C_SR1_RXNE);
    *data = (uint8_t)I2C1->DR;

    I2C1->CR1 |= I2C_CR1_ACK;
    return 0;
}

int I2C1_WriteReg(uint8_t dev7b, uint8_t reg, uint8_t data)
{
    int r;

    r = i2c_start((uint8_t)((dev7b << 1) | 0));
    if (r) { i2c_stop(); return r; }

    I2C_WAIT(I2C1->SR1 & I2C_SR1_TXE);
    I2C1->DR = reg;
    I2C_WAIT(I2C1->SR1 & I2C_SR1_TXE);
    I2C1->DR = data;
    I2C_WAIT(I2C1->SR1 & I2C_SR1_BTF);

    i2c_stop();
    return 0;
}
