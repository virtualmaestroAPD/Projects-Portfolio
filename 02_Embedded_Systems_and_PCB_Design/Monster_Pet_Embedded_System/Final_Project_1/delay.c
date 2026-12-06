#include "delay.h"

/* ---------------- DELAY ---------------- */
void delay_ms(uint32_t ms){
    for(uint32_t i=0;i<ms*4000;i++) __NOP();
}