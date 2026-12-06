#include "stm32f4xx.h"
#include <stdio.h>
#include "encoder.h"
#include "uart.h"
#include "delay.h"
#include "gpio.h"
#include "menu.h"


volatile int32_t encoder_counter = 0;



int main(void) {
	
		GPIO_Init();
		UART2_Init();

    

    
    Menu_Init();
		

    while(1) {
        Menu_Update();
    }
}







