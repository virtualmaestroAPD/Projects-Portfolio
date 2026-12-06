#include "stm32f4xx.h"
#include <stdio.h>
#include <stdlib.h>

// ===============================
// LCD
// ===============================
#include "RccConfig.h"
#include "ILI9341.h"
#include "font_ubuntu_mono_24.h"
#include "my_photos.h"
#include "spi.h"

// ===============================
// Rotatory Encoder
// ===============================
#include "encoder.h"
#include "uart.h"
#include "delay.h"
#include "gpio.h"
#include "menu.h"

// ===============================
// 7-segment
// ===============================
#include "Seven_Segment.h"

// Global encoder counter
volatile int32_t encoder_counter = 0;

int main(void)
{
    //SysClockConfig(); // This line enables the clock config function to max out SPI1 clock to 45 MHZ
// ===============================
// LCD
// ===============================		
    Display_Init(); // Initializes the LCD
		delayMS(10);
    Fill_Screen(BLACK);
	  Rotate_Display(0);                 // keep controller in portrait
		Fill_Screen(BLACK);
		//Draw_Bitmap_Fullscreen_Rot(&tristeimg, 1);  // 1 = 90° CW (landscape)
	
// ===============================
// Rotatory Encoder
// ===============================	
		GPIO_Init_RE();
		UART2_Init();
    Menu_Init();

// ===============================
// 7-segment
// ===============================	
		GPIO_Init_7S();       
    SPI1_Init_7S();       
    MAX7219_Init_7S();    
	
		uint8_t h, m, s;

		Menu_GetTime(&h, &m, &s);

		char msg[32];
		sprintf(msg, "Time set to %02d:%02d:%02d", h, m, s);
		Draw_String_BG(0, 200, msg, GREEN, BLACK, &font_ubuntu_mono_24);
	

    // ---- Main Loop ----
    while (1)
    {
           // Handle menu logic
        // You can also add encoder reading or display updates here if needed
    }
}
