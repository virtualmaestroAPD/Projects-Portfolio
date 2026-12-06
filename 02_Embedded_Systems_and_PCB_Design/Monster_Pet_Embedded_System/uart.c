
//#include <stdint.h>
//#include <stdio.h>
//#include <string.h>
//#include "stm32f446xx.h"

///* ====== clock ====== */
//static volatile uint32_t g_ms = 0;
//uint32_t SystemCoreClock = 84000000U; /* updated after clock_init */

//static void clock_init(void) {
//    /* PWR clock + scale 2 */
//    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
//    PWR->CR |= PWR_CR_VOS_1; /* Scale 2 */

//    /* Enable HSI (default) and PLL HSI/2 * N / P -> 84 MHz:
//       HSI=16 MHz, PLLM=16, PLLN=336, PLLP=4 -> 84 MHz, PLLQ=7 */
//    RCC->CR |= RCC_CR_HSION;
//    while(!(RCC->CR & RCC_CR_HSIRDY));

//    RCC->PLLCFGR = (16u                        /* PLLM */
//                   | (336u << RCC_PLLCFGR_PLLN_Pos)
//                   | (0u   << RCC_PLLCFGR_PLLP_Pos) /* 00->/2, but we need /4 -> set bits to 01 */
//                   | RCC_PLLCFGR_PLLSRC_HSI
//                   | (7u   << RCC_PLLCFGR_PLLQ_Pos));
//    /* PLLP bits encoding: 00:/2, 01:/4, 10:/6, 11:/8 */
//    RCC->PLLCFGR &= ~RCC_PLLCFGR_PLLP;
//    RCC->PLLCFGR |= (1u << RCC_PLLCFGR_PLLP_Pos); /* /4 -> 84 MHz */

//    /* Flash latency 2WS */
//    FLASH->ACR = FLASH_ACR_ICEN | FLASH_ACR_DCEN | FLASH_ACR_PRFTEN | FLASH_ACR_LATENCY_2WS;

//    /* Prescalers: AHB=/1, APB1=/2 (42 MHz), APB2=/1 */
//    RCC->CFGR = RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PPRE2_DIV1 | RCC_CFGR_HPRE_DIV1;

//    /* Enable PLL */
//    RCC->CR |= RCC_CR_PLLON;
//    while(!(RCC->CR & RCC_CR_PLLRDY));

//    /* Switch SYSCLK to PLL */
//    RCC->CFGR &= ~RCC_CFGR_SW;
//    RCC->CFGR |= RCC_CFGR_SW_PLL;
//    while(((RCC->CFGR >> RCC_CFGR_SWS_Pos) & 3u) != 2u);

//    SystemCoreClock = 84000000u;

//    /* SysTick 1ms */
//    SysTick->LOAD  = (SystemCoreClock/1000u) - 1u;
//    SysTick->VAL   = 0;
//    SysTick->CTRL  = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
//}
//void SysTick_Handler(void){ g_ms++; }
//static void delay_ms(uint32_t ms){ uint32_t t = g_ms; while((uint32_t)(g_ms - t) < ms); }

///* ====== USART2 (PA2 TX, PA3 RX) ====== */
//static void uart2_init_115200(void){
//    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
//    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;

//    /* PA2/PA3 AF7 */
//    GPIOA->MODER &= ~((3u<<(2*2)) | (3u<<(3*2)));
//    GPIOA->MODER |=  ((2u<<(2*2)) | (2u<<(3*2)));
//    GPIOA->AFR[0] &= ~((0xFu<<(4*2)) | (0xFu<<(4*3)));
//    GPIOA->AFR[0] |=  ((7u<<(4*2)) | (7u<<(4*3)));
//    GPIOA->OSPEEDR |= ((3u<<(2*2)) | (3u<<(3*2)));
//    GPIOA->PUPDR &= ~((3u<<(2*2)) | (3u<<(3*2)));
//    GPIOA->PUPDR |=  ((1u<<(2*2)) | (1u<<(3*2))); /* pull-up */

//    /* APB1 = 42MHz, oversample 16 -> BRR = 42e6/115200 = 364.583 -> 0x16C9 */
//    USART2->BRR = 0x16C9;
//    USART2->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
//}
//static void uart2_putc(uint8_t c){
//    while(!(USART2->SR & USART_SR_TXE));
//    USART2->DR = c;
//}
//static void uart2_write(const char* s){
//    while(*s) uart2_putc((uint8_t)*s++);
//}
//int fputc(int ch, FILE *f){ (void)f; uart2_putc((uint8_t)ch); return ch; }

///* ====== Buttons: PA0 (LOG), PA1 (SHOW) on EXTI Falling ====== */
//static volatile uint32_t t_last_log=0, t_last_show=0;
//static void buttons_init(void){
//    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
//    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;

//    /* PA0/PA1 inputs with pull-up */
//    GPIOA->MODER &= ~((3u<<(0*2)) | (3u<<(1*2)));
//    GPIOA->PUPDR &= ~((3u<<(0*2)) | (3u<<(1*2)));
//    GPIOA->PUPDR |=  ((1u<<(0*2)) | (1u<<(1*2)));

//    /* EXTI0/1 map to Port A */
//    SYSCFG->EXTICR[0] &= ~((0xFu<<(0*4)) | (0xFu<<(1*4)));

//    EXTI->IMR  |= (1u<<0) | (1u<<1);
//    EXTI->RTSR &= ~((1u<<0)|(1u<<1));
//    EXTI->FTSR |=  (1u<<0) | (1u<<1);

//    NVIC_SetPriority(EXTI0_IRQn, 5);
//    NVIC_EnableIRQ(EXTI0_IRQn);
//    NVIC_SetPriority(EXTI1_IRQn, 5);
//    NVIC_EnableIRQ(EXTI1_IRQn);
//}

///* ====== I2C1 on PB8/PB9 (AF4, OD) ====== */
//#define I2C_TIMEOUT  20000u
//static void i2c1_init_100k(void){
//    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
//    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

//    /* PB8 SCL, PB9 SDA -> AF4, open-drain, very high speed, no pulls (external 5V pull-ups) */
//    GPIOB->MODER   &= ~((3u<<(8*2)) | (3u<<(9*2)));
//    GPIOB->MODER   |=  ((2u<<(8*2)) | (2u<<(9*2)));
//    GPIOB->OTYPER  |=  (1u<<8) | (1u<<9);
//    GPIOB->OSPEEDR |=  ((3u<<(8*2)) | (3u<<(9*2)));
//    GPIOB->PUPDR   &= ~((3u<<(8*2)) | (3u<<(9*2)));
//    GPIOB->AFR[1]  &= ~((0xFu<<((8-8)*4)) | (0xFu<<((9-8)*4)));
//    GPIOB->AFR[1]  |=  ((4u<<((8-8)*4)) | (4u<<((9-8)*4)));

//    /* Reset I2C1 */
//    RCC->APB1RSTR |=  RCC_APB1RSTR_I2C1RST;
//    RCC->APB1RSTR &= ~RCC_APB1RSTR_I2C1RST;

//    I2C1->CR1 = 0;
//    /* APB1 = 42 MHz -> CR2[5:0]=42 */
//    I2C1->CR2 = 42u;
//    /* Standard mode 100k: CCR = Fpclk/(2*Fscl) = 42e6/(2*100e3)=210 */
//    I2C1->CCR = 210u;
//    /* TRISE = Fpclk_MHz + 1 = 43 */
//    I2C1->TRISE = 43u;
//    I2C1->CR1 = I2C_CR1_ACK; /* ACK enabled */
//    I2C1->CR1 |= I2C_CR1_PE; /* PE on */
//}

///* --- low-level I2C helpers (blocking, with timeouts) --- */
//static int i2c1_start_and_addr(uint8_t addr_rw){
//    uint32_t to=I2C_TIMEOUT;
//    I2C1->CR1 |= I2C_CR1_START;
//    while(!(I2C1->SR1 & I2C_SR1_SB)){ if(--to==0) return -1; }
//    (void)I2C1->SR1; /* clear SB by read then write DR */
//    I2C1->DR = addr_rw;
//    to=I2C_TIMEOUT;
//    while(1){
//        if(I2C1->SR1 & I2C_SR1_ADDR){ (void)I2C1->SR1; (void)I2C1->SR2; return 0; }
//        if(I2C1->SR1 & I2C_SR1_AF){ I2C1->SR1 &= ~I2C_SR1_AF; return 1; } /* NACK */
//        if(--to==0) return -2;
//    }
//}
//static void i2c1_stop(void){ I2C1->CR1 |= I2C_CR1_STOP; }

///* Write one byte to device 'dev7b' at mem addr 'mem' */
//static int i2c_mem_write_byte(uint8_t dev7b, uint8_t mem, uint8_t data){
//    int r = i2c1_start_and_addr((uint8_t)((dev7b<<1) | 0u)); /* write */
//    if(r) { i2c1_stop(); return r; }
//    uint32_t to=I2C_TIMEOUT;
//    while(!(I2C1->SR1 & I2C_SR1_TXE)){ if(--to==0){ i2c1_stop(); return -3; } }
//    I2C1->DR = mem;
//    to=I2C_TIMEOUT;
//    while(!(I2C1->SR1 & I2C_SR1_TXE)){ if(--to==0){ i2c1_stop(); return -4; } }
//    I2C1->DR = data;
//    to=I2C_TIMEOUT;
//    while(!(I2C1->SR1 & I2C_SR1_BTF)){ if(--to==0){ i2c1_stop(); return -5; } }
//    i2c1_stop();
//    /* ACK polling */
//    for(int i=0;i<100;i++){
//        r = i2c1_start_and_addr((uint8_t)((dev7b<<1) | 0u));
//        if(r==0){ i2c1_stop(); return 0; }
//        i2c1_stop(); delay_ms(2);
//    }
//    return -6;
//}

///* Read one byte from device 'dev7b' at mem addr 'mem' */
//static int i2c_mem_read_byte(uint8_t dev7b, uint8_t mem, uint8_t *out){
//    int r = i2c1_start_and_addr((uint8_t)((dev7b<<1) | 0u)); /* write */
//    if(r){ i2c1_stop(); return r; }
//    uint32_t to=I2C_TIMEOUT;
//    while(!(I2C1->SR1 & I2C_SR1_TXE)){ if(--to==0){ i2c1_stop(); return -10; } }
//    I2C1->DR = mem;
//    to=I2C_TIMEOUT;
//    while(!(I2C1->SR1 & I2C_SR1_TXE)){ if(--to==0){ i2c1_stop(); return -11; } }

//    /* repeated start + read 1 byte (NACK) */
//    I2C1->CR1 |= I2C_CR1_START;
//    while(!(I2C1->SR1 & I2C_SR1_SB)){ if(--to==0){ i2c1_stop(); return -12; } }
//    (void)I2C1->SR1;
//    I2C1->DR = (uint8_t)((dev7b<<1) | 1u);
//    to=I2C_TIMEOUT;
//    while(!(I2C1->SR1 & I2C_SR1_ADDR)){ if(--to==0){ i2c1_stop(); return -13; } }
//    /* single byte: clear ACK, clear ADDR, STOP, then read */
//    I2C1->CR1 &= ~I2C_CR1_ACK;
//    (void)I2C1->SR1; (void)I2C1->SR2;
//    I2C1->CR1 |= I2C_CR1_STOP;
//    to=I2C_TIMEOUT;
//    while(!(I2C1->SR1 & I2C_SR1_RXNE)){ if(--to==0) return -14; }
//    *out = (uint8_t)I2C1->DR;
//    I2C1->CR1 |= I2C_CR1_ACK; /* restore ACK */
//    return 0;
//}

///* Read N bytes by repeated 1-byte reads (simpler, slower, OK for 16B) */
//static int i2c_mem_read(uint8_t dev7b, uint8_t start, uint8_t *buf, uint16_t len){
//    for(uint16_t i=0;i<len;i++){
//        int r=i2c_mem_read_byte(dev7b,(uint8_t)(start+i),&buf[i]);
//        if(r) return r;
//    }
//    return 0;
//}
//static int i2c_mem_write(uint8_t dev7b, uint8_t start, const uint8_t *buf, uint16_t len){
//    for(uint16_t i=0;i<len;i++){
//        int r=i2c_mem_write_byte(dev7b,(uint8_t)(start+i),buf[i]);
//        if(r) return r;
//    }
//    return 0;
//}

///* ====== Lab logic ====== */
//#define EE7B      0x50u
//#define RTC7B     0x68u
//#define EE_HEAD   0x00u
//#define EE_BASE   0x10u
//#define EE_STEP   0x10u
//#define EE_PAGESZ 16u

//static uint8_t head_read(void){ uint8_t v=0xFF; i2c_mem_read(EE7B, EE_HEAD, &v, 1); return v; }
//static void    head_write(uint8_t v){ i2c_mem_write(EE7B, EE_HEAD, &v, 1); }

//static uint8_t bcd2(uint8_t b){ return (uint8_t)(((b>>4)&0xF)*10 + (b&0xF)); }
//static int rtc_get(uint8_t *mm, uint8_t *ss, uint8_t *mon, uint8_t *day){
//    uint8_t r[7]={0};
//    int rc = i2c_mem_read(RTC7B, 0x00u, r, 7);
//    if(rc) return rc;
//    *ss  = bcd2(r[0] & 0x7F);
//    *mm  = bcd2(r[1] & 0x7F);
//    *day = bcd2(r[4] & 0x3F); /* date */
//    *mon = bcd2(r[5] & 0x1F);
//    return 0;
//}

//static void save_entry(void){
//    uint8_t mm, ss, mon, day;
//    if(rtc_get(&mm,&ss,&mon,&day)){ uart2_write("RTC read fail\r\n"); return; }

//    uint8_t head = head_read(); if(head>3) head=0;
//    char line[EE_PAGESZ]={0};
//    uint8_t entry = (uint8_t)(head+1);

//    if(head<3) snprintf(line,sizeof(line),"%u:%02u:%02u", entry, mm, ss);
//    else       snprintf(line,sizeof(line),"%u:%02u:%02u", entry, mon, day);

//    uint8_t base = (uint8_t)(EE_BASE + head*EE_STEP);
//    if(i2c_mem_write(EE7B, base, (const uint8_t*)line, (uint16_t)(strlen(line)+1))){
//        uart2_write("EE write error\r\n"); return;
//    }
//    head_write((uint8_t)((head+1)&3));
//    printf("Saved -> slot %u @0x%02X : %s\r\n", entry, base, line);
//}

//static uint8_t show_idx=0;
//static void show_next(void){
//    uint8_t base = (uint8_t)(EE_BASE + show_idx*EE_STEP);
//    uint8_t buf[EE_PAGESZ]; memset(buf,0,sizeof(buf));
//    if(i2c_mem_read(EE7B, base, buf, sizeof(buf))){
//        uart2_write("EE read error\r\n"); return;
//    }
//    if(buf[0]==0xFF || buf[0]==0x00) printf("Entry %u: (empty)\r\n",(unsigned)(show_idx+1));
//    else                              printf("Entry %u: %s\r\n",(unsigned)(show_idx+1),(char*)buf);
//    show_idx = (uint8_t)((show_idx+1)&3);
//}

///* ====== IRQs ====== */
//void EXTI0_IRQHandler(void){
//    if(EXTI->PR & (1u<<0)){ EXTI->PR = (1u<<0);
//        uint32_t now=g_ms; if(now - t_last_log > 120){ t_last_log=now; save_entry(); }
//    }
//}
//void EXTI1_IRQHandler(void){
//    if(EXTI->PR & (1u<<1)){ EXTI->PR = (1u<<1);
//        uint32_t now=g_ms; if(now - t_last_show > 120){ t_last_show=now; show_next(); }
//    }
//}

///* ====== main ====== */
//int main(void){
//    clock_init();
//    uart2_init_115200();
//    i2c1_init_100k();
//    buttons_init();

//    uart2_write("\r\n== Lab11 (no HAL) ==\r\n");
//    uart2_write("I2C1 PB8/PB9 100k, EEPROM 0x50, RTC 0x68\r\n");
//    uart2_write("PA0=LOG, PA1=SHOW, console @115200\r\n");

//    /* Initialize head if blank */
//    uint8_t h = head_read();
//    if(h>3){ head_write(0); uart2_write("HEAD init -> 0\r\n"); }

//    while(1){ __WFI(); } /* sleep until button IRQ */
//}
